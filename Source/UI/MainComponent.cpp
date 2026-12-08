// SPDX-License-Identifier: AGPL-3.0-or-later
#include "UI/MainComponent.h"

#include <algorithm>
#include <cmath>

#include <juce_gui_extra/juce_gui_extra.h>
#include <juce_audio_formats/juce_audio_formats.h>
#include <juce_audio_utils/juce_audio_utils.h>

#include "Core/AppLog.h"
#include "Persistence/ProjectSession.h"
#include "Session/MidiImporter.h"
#include "UI/AppRuntime.h"
#include "UI/ExportDialog.h"
#include "UI/CatalogDialog.h"
#include "UI/InputGainDialog.h"
#include "UI/InstrumentBrowserDialog.h"
#include "UI/InstrumentDialog.h"
#include "UI/MappingDialog.h"
#include "UI/PluginDialog.h"
#include "Plugins/ProgramChangePlugin.h"
#include "Plugins/PluginScanner.h"
#include "Plugins/PluginSettings.h"
#include "UI/PunchRangeDialog.h"
#include "Sound/FluidSynthSource.h"
#include "Sound/DrumKitMap.h"
#include "UI/Theme.h"
#include "UI/Localisation.h"
#include "UI/RecordArmDialog.h"
#include "UI/TakeManagerDialog.h"

namespace prw {

namespace {

juce::StringArray exampleSearchPaths()
{
    const auto executable = juce::File::getSpecialLocation (juce::File::currentExecutableFile)
                                .getParentDirectory();

    juce::StringArray paths;
    paths.add (executable.getChildFile ("examples").getFullPathName());
    paths.add (executable.getChildFile ("Assets").getChildFile ("examples").getFullPathName());
   #ifdef PRW_DEV_ASSETS_DIR
    paths.add (juce::File (PRW_DEV_ASSETS_DIR).getParentDirectory()
                   .getChildFile ("examples").getFullPathName());
   #endif
    return paths;
}

juce::File findExamplesDirectory()
{
    for (const auto& path : exampleSearchPaths())
    {
        const juce::File candidate (path);

        if (candidate.isDirectory())
            return candidate;
    }

    return {};
}

juce::StringArray documentationSearchPaths (const juce::String& fileName)
{
    const auto executable = juce::File::getSpecialLocation (juce::File::currentExecutableFile)
                                .getParentDirectory();

    juce::StringArray paths;
    paths.add (executable.getChildFile (fileName).getFullPathName());
    paths.add (executable.getParentDirectory().getChildFile ("docs")
                   .getChildFile (fileName).getFullPathName());
    paths.add (executable.getParentDirectory().getParentDirectory()
                   .getParentDirectory().getChildFile ("docs")
                   .getChildFile (fileName).getFullPathName());
    paths.add (juce::File::getCurrentWorkingDirectory().getChildFile ("docs")
                   .getChildFile (fileName).getFullPathName());
   #ifdef PRW_DEV_ASSETS_DIR
    paths.add (juce::File (PRW_DEV_ASSETS_DIR).getParentDirectory()
                   .getParentDirectory().getChildFile ("docs")
                   .getChildFile (fileName).getFullPathName());
   #endif
    return paths;
}

juce::File findDocumentationFile (const juce::String& fileName)
{
    for (const auto& path : documentationSearchPaths (fileName))
    {
        const juce::File candidate (path);

        if (candidate.existsAsFile())
            return candidate;
    }

    return {};
}

const std::vector<SoundFontPreset>& cachedSoundFontPresets (const juce::File& file)
{
    static juce::String cachedPath;
    static std::vector<SoundFontPreset> cachedPresets;

    if (cachedPath != file.getFullPathName())
    {
        cachedPath = file.getFullPathName();
        cachedPresets = FluidSynthSource::listPresets (file);
    }

    return cachedPresets;
}

class TrackColourPanel : public juce::Component
{
public:
    explicit TrackColourPanel (juce::Colour initial)
        : selector_ (juce::ColourSelector::showColourspace
                     | juce::ColourSelector::showSliders
                     | juce::ColourSelector::editableColour)
    {
        selector_.setCurrentColour (initial, juce::dontSendNotification);
        addAndMakeVisible (selector_);

        const juce::Colour presets[] = {
            juce::Colour (0xffe8802a), juce::Colour (0xffd94f4f), juce::Colour (0xffe0c341),
            juce::Colour (0xff72b84d), juce::Colour (0xff3fb6a8), juce::Colour (0xff4f9fe0),
            juce::Colour (0xff7f6bd6), juce::Colour (0xffcf5fb4), juce::Colour (0xffb0b0b0),
            juce::Colour (0xff8a5a3c), juce::Colour (0xffb5452f), juce::Colour (0xff9a9a2e),
            juce::Colour (0xff3d7a4a), juce::Colour (0xff2f6f8a), juce::Colour (0xff5a5a9a),
            juce::Colour (0xff8a3d6b)
        };

        for (const auto colour : presets)
        {
            auto* button = swatches_.add (new juce::TextButton());
            button->setColour (juce::TextButton::buttonColourId, colour);
            button->setColour (juce::TextButton::buttonOnColourId, colour.brighter (0.3f));
            button->onClick = [this, colour]
            {
                selector_.setCurrentColour (colour, juce::sendNotification);
            };
            addAndMakeVisible (button);
        }

        setSize (320, 360);
    }

    juce::Colour selectedColour() const
    {
        return selector_.getCurrentColour();
    }

    void resized() override
    {
        auto area = getLocalBounds().reduced (6);
        auto grid = area.removeFromTop (60);
        constexpr int columns = 8;
        const auto cellWidth = grid.getWidth() / columns;
        const auto cellHeight = grid.getHeight() / 2;

        for (int index = 0; index < swatches_.size(); ++index)
            swatches_[index]->setBounds (grid.getX() + (index % columns) * cellWidth,
                                         grid.getY() + (index / columns) * cellHeight,
                                         cellWidth - 2, cellHeight - 2);

        area.removeFromTop (6);
        selector_.setBounds (area);
    }

private:
    juce::ColourSelector selector_;
    juce::OwnedArray<juce::TextButton> swatches_;
};

struct SynthPreset {
    juce::String name;
    std::vector<std::pair<juce::String, float>> parameters;
};

const std::vector<SynthPreset>& synthPresets()
{
    static const std::vector<SynthPreset> presets = []
    {
        std::vector<SynthPreset> result = {
        { "Init", {} },
        { "Warm Pad",
          { { "ampAttack", 0.9f }, { "ampDecay", 1.8f }, { "ampSustain", 85.0f },
            { "ampRelease", 3.0f }, { "filterFreq", 80.0f }, { "filterResonance", 20.0f },
            { "filterAttack", 1.2f }, { "filterRelease", 3.0f }, { "filterAmount", 0.4f },
            { "level1", 78.0f }, { "level2", 55.0f }, { "detune2", 12.0f },
            { "spread2", 0.6f }, { "reverbMix", 0.35f }, { "masterLevel", -5.0f } } },
        { "Bright Lead",
          { { "ampAttack", 0.01f }, { "ampDecay", 0.4f }, { "ampSustain", 100.0f },
            { "ampRelease", 0.25f }, { "filterFreq", 118.0f }, { "filterResonance", 28.0f },
            { "filterAmount", 0.55f }, { "level1", 90.0f }, { "level2", 48.0f },
            { "detune2", 8.0f }, { "masterLevel", -6.0f } } },
        { "Sub Bass",
          { { "ampAttack", 0.005f }, { "ampDecay", 0.5f }, { "ampSustain", 100.0f },
            { "ampRelease", 0.2f }, { "filterFreq", 48.0f }, { "filterResonance", 12.0f },
            { "filterAmount", 0.3f }, { "level1", 100.0f }, { "level2", 0.0f },
            { "level3", 0.0f }, { "level4", 0.0f }, { "masterLevel", -3.0f } } },
        { "Pluck",
          { { "ampAttack", 0.001f }, { "ampDecay", 0.2f }, { "ampSustain", 0.0f },
            { "ampRelease", 0.2f }, { "filterFreq", 100.0f }, { "filterResonance", 20.0f },
            { "filterDecay", 0.2f }, { "filterSustain", 0.0f }, { "filterRelease", 0.2f },
            { "level1", 95.0f }, { "level2", 60.0f }, { "detune2", 7.0f },
            { "reverbMix", 0.25f }, { "masterLevel", -6.0f } } },
        { "Sweep Pad",
          { { "ampAttack", 1.5f }, { "ampDecay", 2.5f }, { "ampSustain", 75.0f },
            { "ampRelease", 4.0f }, { "filterFreq", 42.0f }, { "filterResonance", 30.0f },
            { "filterAttack", 2.0f }, { "filterRelease", 4.0f }, { "filterAmount", 0.6f },
            { "level1", 70.0f }, { "level2", 62.0f }, { "detune2", 18.0f },
            { "spread2", 0.8f }, { "reverbMix", 0.5f }, { "masterLevel", -7.0f } } },
        { "Soft Keys",
          { { "ampAttack", 0.02f }, { "ampDecay", 0.8f }, { "ampSustain", 70.0f },
            { "ampRelease", 0.8f }, { "filterFreq", 92.0f }, { "filterResonance", 10.0f },
            { "filterAmount", 0.25f }, { "level1", 85.0f }, { "level2", 35.0f },
            { "reverbMix", 0.2f }, { "masterLevel", -6.0f } } },
        { "Hollow Lead",
          { { "ampAttack", 0.02f }, { "ampDecay", 0.6f }, { "ampSustain", 95.0f },
            { "ampRelease", 0.4f }, { "filterFreq", 105.0f }, { "filterResonance", 45.0f },
            { "filterAmount", 0.5f }, { "level1", 70.0f }, { "level2", 70.0f },
            { "detune2", 24.0f }, { "spread2", 0.4f }, { "masterLevel", -6.0f } } },
        { "Noise Sweep",
          { { "ampAttack", 0.4f }, { "ampDecay", 1.2f }, { "ampSustain", 40.0f },
            { "ampRelease", 1.5f }, { "filterFreq", 110.0f }, { "filterResonance", 55.0f },
            { "filterAttack", 1.8f }, { "filterRelease", 2.0f }, { "filterAmount", 0.8f },
            { "level1", 60.0f }, { "level2", 50.0f }, { "detune2", 36.0f },
            { "spread2", 1.0f }, { "reverbMix", 0.55f }, { "masterLevel", -8.0f } } }
        };

        const char* extraNames[] = {
            "Analog Bass", "Deep Bass", "FM Bass", "Pluck Bass", "Saw Lead",
            "Square Lead", "Soft Lead", "Sync Lead", "Bright Keys", "Bell Keys",
            "Glass Keys", "Wide Pad", "Choir Pad", "Dark Pad", "Air Pad",
            "Riser FX", "Noise FX", "Sweep FX", "Percussive Pluck", "Sub Pluck",
            "Detuned Stab"
        };

        for (int index = 0; index < 21; ++index)
        {
            const auto t = static_cast<float> (index) / 20.0f;
            SynthPreset preset;
            preset.name = extraNames[index];
            preset.parameters = {
                { "ampAttack", 0.005f + t * 1.2f },
                { "ampDecay", 0.2f + t * 1.8f },
                { "ampSustain", 25.0f + t * 70.0f },
                { "ampRelease", 0.1f + t * 3.0f },
                { "filterFreq", 45.0f + t * 80.0f },
                { "filterResonance", 10.0f + t * 45.0f },
                { "filterAmount", 0.2f + t * 0.6f },
                { "level1", 90.0f },
                { "level2", 35.0f + t * 50.0f },
                { "detune2", 5.0f + t * 30.0f },
                { "spread2", t },
                { "reverbMix", t * 0.5f },
                { "masterLevel", -5.0f }
            };
            result.push_back (std::move (preset));
        }

        return result;
    }();

    return presets;
}

class SynthParamRow : public juce::PropertyComponent
{
public:
    SynthParamRow (const SynthParameterInfo& parameter, std::function<void (float)> setter)
        : PropertyComponent (parameter.name),
          setter_ (std::move (setter))
    {
        slider_.setSliderStyle (juce::Slider::LinearBar);
        slider_.setTextBoxStyle (juce::Slider::TextBoxRight, false, 64, 18);
        slider_.setRange (parameter.minValue, parameter.maxValue, 0.0);
        slider_.setValue (parameter.currentValue, juce::dontSendNotification);
        slider_.onValueChange = [this]
        {
            if (setter_)
                setter_ (static_cast<float> (slider_.getValue()));
        };
        addAndMakeVisible (slider_);
    }

    void refresh() override {}

    void resized() override
    {
        slider_.setBounds (getLocalBounds().reduced (0, 1));
    }

private:
    juce::Slider slider_;
    std::function<void (float)> setter_;
};

class AutomationLaneEditor : public juce::Component
{
public:
    AutomationLaneEditor (AutomationModel& model, juce::String laneId,
                          std::function<void()> onChanged)
        : model_ (model),
          laneId_ (std::move (laneId)),
          onChanged_ (std::move (onChanged))
    {
        setSize (560, 280);
    }

    void paint (juce::Graphics& g) override
    {
        g.fillAll (Theme::background());
        g.setColour (Theme::text());
        g.setFont (13.0f);
        g.drawText (laneId_, getLocalBounds().removeFromTop (20).reduced (8, 0),
                    juce::Justification::centredLeft);

        const auto* lane = model_.findLane (laneId_);

        if (lane == nullptr)
            return;

        const auto plot = plotArea();
        g.setColour (Theme::panel().withAlpha (0.25f));
        g.fillRect (plot);
        g.setColour (Theme::textDim().withAlpha (0.18f));

        for (int i = 0; i <= 4; ++i)
        {
            const auto x = plot.getX() + plot.getWidth() * static_cast<float> (i) / 4.0f;
            g.drawVerticalLine (juce::roundToInt (x), plot.getY(), plot.getBottom());
            const auto y = plot.getY() + plot.getHeight() * static_cast<float> (i) / 4.0f;
            g.drawHorizontalLine (juce::roundToInt (y), plot.getX(), plot.getRight());
        }

        g.setColour (Theme::textDim());
        g.setFont (9.0f);
        g.drawText (juce::String (lane->maxValue, 1), plot.getX(), plot.getY() - 12,
                    plot.getWidth(), 12, juce::Justification::centredLeft);
        g.drawText (juce::String (lane->minValue, 1), plot.getX(), plot.getBottom(),
                    plot.getWidth(), 12, juce::Justification::centredLeft);

        if (lane->points.empty())
        {
            g.setColour (Theme::textDim());
            g.setFont (11.0f);
            g.drawText ("Click to add a point", plot, juce::Justification::centred);
            return;
        }

        juce::Path path;
        bool first = true;

        for (const auto& point : lane->points)
        {
            const auto x = xForBeat (point.beat);
            const auto y = yForValue (point.value);

            if (first)
            {
                path.startNewSubPath (x, y);
                first = false;
            }
            else
            {
                path.lineTo (x, y);
            }
        }

        g.setColour (Theme::accent());
        g.strokePath (path, juce::PathStrokeType (2.0f));

        for (const auto& point : lane->points)
        {
            g.setColour (Theme::accent().brighter (0.3f));
            g.fillEllipse (xForBeat (point.beat) - 4.0f, yForValue (point.value) - 4.0f,
                           8.0f, 8.0f);
        }
    }

    void mouseDown (const juce::MouseEvent& event) override
    {
        auto* lane = const_cast<AutomationLane*> (model_.findLane (laneId_));

        if (lane == nullptr)
            return;

        const auto position = event.position;
        const auto nearest = nearestPoint (position);

        if (event.mods.isRightButtonDown())
        {
            if (nearest >= 0)
            {
                model_.removePoint (laneId_, nearest);
                notifyChanged();
            }

            return;
        }

        if (nearest >= 0)
        {
            dragPoint_ = nearest;
        }
        else
        {
            const auto beat = beatForX (position.x);
            const auto value = valueForY (position.y);

            if (model_.addPoint (laneId_, beat, value))
            {
                dragPoint_ = nearestPoint (position);
                notifyChanged();
            }
        }
    }

    void mouseDrag (const juce::MouseEvent& event) override
    {
        if (dragPoint_ < 0)
            return;

        const auto* lane = model_.findLane (laneId_);

        if (lane == nullptr || dragPoint_ >= static_cast<int> (lane->points.size()))
            return;

        if (model_.setPointValue (laneId_, dragPoint_, valueForY (event.position.y)))
            notifyChanged();
    }

    void mouseUp (const juce::MouseEvent&) override
    {
        dragPoint_ = -1;
    }

private:
    juce::Rectangle<float> plotArea() const
    {
        auto area = getLocalBounds().reduced (12);
        area.removeFromTop (20);
        area.removeFromBottom (14);
        return area.toFloat();
    }

    double maxBeat() const
    {
        const auto* lane = model_.findLane (laneId_);
        double maxB = 16.0;

        if (lane != nullptr)
            for (const auto& point : lane->points)
                maxB = juce::jmax (maxB, point.beat + 4.0);

        return maxB;
    }

    float xForBeat (double beat) const
    {
        const auto plot = plotArea();
        return plot.getX()
             + static_cast<float> (juce::jlimit (0.0, 1.0, beat / maxBeat()))
                   * plot.getWidth();
    }

    double beatForX (float x) const
    {
        const auto plot = plotArea();
        return juce::jlimit (0.0f, 1.0f, (x - plot.getX()) / juce::jmax (1.0f, plot.getWidth()))
             * maxBeat();
    }

    float yForValue (float value) const
    {
        const auto* lane = model_.findLane (laneId_);
        const auto minValue = lane != nullptr ? lane->minValue : 0.0f;
        const auto maxValue = lane != nullptr ? lane->maxValue : 1.0f;
        const auto span = juce::jmax (1.0e-6f, maxValue - minValue);
        const auto normalised = juce::jlimit (0.0f, 1.0f, (value - minValue) / span);
        const auto plot = plotArea();
        return plot.getBottom() - normalised * plot.getHeight();
    }

    float valueForY (float y) const
    {
        const auto* lane = model_.findLane (laneId_);
        const auto minValue = lane != nullptr ? lane->minValue : 0.0f;
        const auto maxValue = lane != nullptr ? lane->maxValue : 1.0f;
        const auto plot = plotArea();
        const auto normalised = juce::jlimit (0.0f, 1.0f,
                                              (plot.getBottom() - y)
                                                  / juce::jmax (1.0f, plot.getHeight()));
        return minValue + normalised * (maxValue - minValue);
    }

    int nearestPoint (juce::Point<float> position) const
    {
        const auto* lane = model_.findLane (laneId_);

        if (lane == nullptr)
            return -1;

        int best = -1;
        auto bestDistance = 12.0f;

        for (int i = 0; i < static_cast<int> (lane->points.size()); ++i)
        {
            const auto& point = lane->points[static_cast<std::size_t> (i)];
            const juce::Point<float> p (xForBeat (point.beat), yForValue (point.value));
            const auto distance = p.getDistanceFrom (position);

            if (distance < bestDistance)
            {
                bestDistance = distance;
                best = i;
            }
        }

        return best;
    }

    void notifyChanged()
    {
        repaint();

        if (onChanged_)
            onChanged_();
    }

    AutomationModel& model_;
    juce::String laneId_;
    std::function<void()> onChanged_;
    int dragPoint_ = -1;
};

} // namespace

MainComponent::MainComponent (AppRuntime* runtime)
    : runtime_ (runtime)
{
    setLookAndFeel (&lookAndFeel_);

    ProgramChangePlugin::onProgramChange = [this] (int trackIndex, int program)
    {
        applySynthProgram (trackIndex, program);
    };

    createDefaultContent();

    trackPianoRolls_.resize (4);
    trackPianoRolls_[0] = pianoRoll_;

    arrangementView_ = std::make_unique<ArrangementView> (arrangement_);
    sessionView_ = std::make_unique<SessionView> (session_);
    mixerView_ = std::make_unique<MixerView> (mixer_);
    stepView_ = std::make_unique<StepSequencerView> (steps_);
    pianoView_ = std::make_unique<PianoRollView> (pianoRoll_);
    effectPanel_ = std::make_unique<EffectPanel> (mixer_);

    arrangementView_->setTitle ("Arrangement timeline");
    arrangementView_->setDescription ("Track headers, clips, ruler and playhead");
    sessionView_->setTitle ("Session clip launcher");
    sessionView_->setDescription ("Scene and track clip grid");
    mixerView_->setTitle ("Mixer");
    mixerView_->setDescription ("Channel strips, sends and master");
    stepView_->setTitle ("Step sequencer");
    stepView_->setDescription ("Drum pattern step grid");
    pianoView_->setTitle ("Piano roll");
    pianoView_->setDescription ("Note editor for the selected track");

    mixerView_->onChanged = [this]
    {
        if (runtime_ != nullptr)
            runtime_->applyMixer (mixer_);

        markProjectDirty();
        mixerView_->repaint();
    };

    mixerView_->isGroupCollapsed = [this] (const juce::String& group)
    {
        return arrangementView_->collapsedGroups().contains (group);
    };

    mixerView_->onToggleGroup = [this] (const juce::String& group)
    {
        toggleGroupCollapse (group);
    };

    mixerView_->onAddEffect = [this] (int index, const juce::String& id)
    {
        static const char* kinds[] = { "eq", "filter", "compressor", "delay",
                                       "reverb", "saturation", "tremolo" };
        const auto* channel = mixer_.findChannel (id);
        const auto count = channel != nullptr ? static_cast<int> (channel->effects.size()) : 0;
        const auto* kind = kinds[count % 7];

        if (runtime_ != nullptr)
        {
            juce::String error;
            runtime_->addEffect (index, kind, error);
        }

        mixer_.addEffect (id, kind);
        mixerView_->repaint();
    };

    mixerView_->onToggleEffects = [this] (int, const juce::String& id)
    {
        auto* channel = mixer_.findChannel (id);

        if (channel == nullptr)
            return;

        mixer_.setEffectsBypassed (id, ! channel->effectsBypassed);

        if (runtime_ != nullptr)
            runtime_->applyMixer (mixer_);

        mixerView_->repaint();
    };

    mixerView_->onCycleSend = [this] (int, const juce::String& id, int sendIndex)
    {
        auto* channel = mixer_.findChannel (id);

        if (channel == nullptr)
            return;

        const auto current = channel->sends[static_cast<std::size_t> (sendIndex)];
        const auto next = current >= 0.99f ? 0.0f : juce::jmin (1.0f, current + 0.25f);

        if (channel->group.isNotEmpty())
            mixer_.setGroupSend (channel->group, sendIndex, next);
        else
            mixer_.setSend (id, sendIndex, next);

        if (runtime_ != nullptr)
            runtime_->applyMixer (mixer_);

        mixerView_->repaint();
    };

    mixerView_->onAddAuxEffect = [this] (int auxIndex)
    {
        static const char* kinds[] = { "reverb", "delay", "eq", "filter",
                                       "compressor", "saturation", "tremolo" };
        const auto count = static_cast<int> (mixer_.auxReturn (auxIndex).effects.size());
        const auto* kind = kinds[count % 7];

        if (runtime_ != nullptr)
        {
            juce::String error;
            runtime_->addAuxReturnEffect (auxIndex, kind, error);
        }

        mixer_.addAuxReturnEffect (auxIndex, kind);
        mixerView_->repaint();
    };

    mixerView_->onToggleAuxEffects = [this] (int auxIndex)
    {
        const auto bypassed = mixer_.auxReturn (auxIndex).effectsBypassed;
        mixer_.setAuxReturnEffectsBypassed (auxIndex, ! bypassed);

        if (runtime_ != nullptr)
            runtime_->applyMixer (mixer_);

        mixerView_->repaint();
    };

    mixerView_->onSelectEffects = [this] (int, const juce::String& id)
    {
        effectPanel_->showChannel (id);
        resized();
        effectPanel_->repaint();
    };

    mixerView_->onSelectAuxEffects = [this] (int auxIndex)
    {
        effectPanel_->showAuxReturn (auxIndex);
        resized();
        effectPanel_->repaint();
    };

    effectPanel_->onChanged = [this]
    {
        if (runtime_ != nullptr)
            runtime_->applyMixer (mixer_);

        markProjectDirty();
        mixerView_->repaint();
        effectPanel_->repaint();
    };

    effectPanel_->onParameterChanged = [this] (int effectIndex, const juce::String& paramId,
                                               float value, float minValue, float maxValue)
    {
        if (! automationWrite_)
            return;

        if (effectPanel_->isShowingMaster())
        {
            writeAutomationPoint (AutomationTarget::MasterEffectParameter, -1, effectIndex,
                                  paramId, value, minValue, maxValue);
            return;
        }

        if (effectPanel_->isShowingAux())
        {
            writeAutomationPoint (AutomationTarget::AuxEffectParameter,
                                  effectPanel_->currentAuxIndex(), effectIndex, paramId,
                                  value, minValue, maxValue);
            return;
        }

        const auto channelId = effectPanel_->currentChannelId();

        for (int track = 0; track < static_cast<int> (arrangement_.tracks().size()); ++track)
            if (arrangement_.tracks()[static_cast<std::size_t> (track)].id == channelId)
            {
                writeAutomationPoint (AutomationTarget::EffectParameter, track, effectIndex,
                                      paramId, value, minValue, maxValue);
                break;
            }
    };

    effectPanel_->onClosed = [this] { resized(); };
    effectPanel_->setVisible (false);
    refreshVelocityLayers();

    projectLabel_.setFont (juce::Font (juce::FontOptions (13.0f)));
    projectLabel_.setColour (juce::Label::textColourId, Theme::text());
    projectLabel_.setJustificationType (juce::Justification::centredLeft);

    statusLabel_.setFont (juce::Font (juce::FontOptions (12.0f)));
    statusLabel_.setColour (juce::Label::textColourId, Theme::textDim());
    statusLabel_.setJustificationType (juce::Justification::centredLeft);

    if (runtime_ != nullptr)
    {
        projectSession_ = std::make_unique<ProjectSession> (
            ProjectSession::defaultSettingsFile(),
            ProjectSession::defaultAutosaveDirectory());

        crashedSession_ = projectSession_->hasCrashMarker();
        projectSession_->beginSession();
    }

    newButton_.onClick = [this] { newProject(); };
    openButton_.onClick = [this]
    {
        juce::FileChooser chooser ("Open PRW project",
                                   juce::File::getSpecialLocation (
                                       juce::File::userDocumentsDirectory),
                                   "*.prw.json;*.json");

        if (! chooser.browseForFileToOpen())
            return;

        juce::String error;

        if (! openProjectFile (chooser.getResult(), error) && error.isNotEmpty())
            showProjectError (error);
    };
    saveButton_.onClick = [this]
    {
        juce::String error;

        if (! saveProject (error))
            showProjectError (error);
    };
    saveAsButton_.onClick = [this] { saveProjectAs(); };
    recoverButton_.onClick = [this]
    {
        if (projectSession_ == nullptr)
            return;

        ProjectData project;
        juce::String error;

        if (! projectSession_->loadLatestSnapshot (project, error))
        {
            showProjectError (error.isNotEmpty() ? error : "No autosave snapshot found.");
            return;
        }

        applyProject (project);
        projectSession_->setProjectName ("Recovered");
        resetProjectHistory();
        projectSession_->markDirty();
        crashedSession_ = false;
        updateProjectLabel();
        AppLog::write ("Project recovered from autosave snapshot");
    };
    recentBox_.onChange = [this]
    {
        const auto index = recentBox_.getSelectedItemIndex();

        if (index < 0 || index >= recentPaths_.size())
            return;

        juce::String error;

        if (! openProjectFile (recentPaths_[index], error) && error.isNotEmpty())
            showProjectError (error);
    };

    const auto hasSession = projectSession_ != nullptr;
    newButton_.setEnabled (hasSession);
    openButton_.setEnabled (hasSession);
    saveButton_.setEnabled (hasSession);
    saveAsButton_.setEnabled (hasSession);
    recoverButton_.setEnabled (hasSession && projectSession_->hasRecoverableSnapshot());
    recentBox_.setEnabled (hasSession);

    refreshRecentProjects();
    updateProjectLabel();
    resetProjectHistory();

    pianoTrackBox_.onChange = [this]
    {
        switchPianoTrack (pianoTrackBox_.getSelectedItemIndex());
    };
    refreshPianoTrackBox();
    applyPianoRollToEngine();

    sessionView_->onLauncherChanged = [this]
    {
        bool anyPlaying = false;

        for (int track = 0; track < session_.numTracks(); ++track)
            if (session_.isPlaying (track))
                anyPlaying = true;

        if (runtime_ != nullptr)
        {
            runtime_->syncLauncher (session_);

            if (anyPlaying)
                runtime_->play();
            else
                runtime_->stop();
        }

        playButton_.setButtonText (anyPlaying ? tr ("Stop") : tr ("Play"));
        markProjectDirty();
        sessionView_->repaint();
    };

    sessionView_->onBackToArrangement = [this]
    {
        setView (MainView::Arrangement);
    };

    sessionView_->onCreateClip = [this] (int scene, int track)
    {
        Pattern pattern (1, 480, 4);
        pattern.addNote (0, LogicalDrum::Kick, 0.9f);
        pattern.addNote (4, LogicalDrum::Snare, 0.8f);

        session_.setClip (scene, track, "Clip " + juce::String (scene + 1) + "-"
                                           + juce::String (track + 1));
        session_.setClipPattern (scene, track, pattern);

        if (runtime_ != nullptr)
            runtime_->syncLauncher (session_);

        markProjectDirty();
        sessionView_->repaint();
    };

    sessionView_->onClearClip = [this] (int scene, int track)
    {
        session_.clearClip (scene, track);

        if (runtime_ != nullptr)
            runtime_->syncLauncher (session_);

        markProjectDirty();
        sessionView_->repaint();
    };

    sessionView_->onMoveClip = [this] (int fromScene, int fromTrack, int toScene, int toTrack)
    {
        const auto id = session_.clipId (fromScene, fromTrack);

        if (id.isEmpty())
            return;

        juce::var patternJson;

        if (const auto* pattern = session_.patternFor (fromScene, fromTrack))
            patternJson = pattern->toJson();

        session_.clearClip (fromScene, fromTrack);
        session_.setClip (toScene, toTrack, id);

        if (! patternJson.isVoid())
            session_.setClipPattern (toScene, toTrack, Pattern::fromJson (patternJson));

        if (runtime_ != nullptr)
            runtime_->syncLauncher (session_);

        markProjectDirty();
        sessionView_->repaint();
    };

    sessionView_->transportBeat = [this]
    {
        return runtime_ != nullptr ? runtime_->positionBeats() : 0.0;
    };

    sessionView_->trackLabel = [this] (int trackIndex)
    {
        juce::String name;

        if (trackIndex >= 0 && trackIndex < static_cast<int> (arrangement_.tracks().size()))
            name = arrangement_.tracks()[static_cast<std::size_t> (trackIndex)].name;

        if (name.isEmpty() && trackIndex >= 0
            && trackIndex < static_cast<int> (mixer_.channels().size()))
            name = mixer_.channels()[static_cast<std::size_t> (trackIndex)].name;

        if (name.isEmpty() && runtime_ != nullptr)
        {
            const auto names = runtime_->trackNames();

            if (trackIndex >= 0 && trackIndex < static_cast<int> (names.size()))
                name = names[static_cast<std::size_t> (trackIndex)];
        }

        if (name.isEmpty())
            name = "Track " + juce::String (trackIndex + 1);

        const auto instrument = trackInstrumentLabel (trackIndex);
        return instrument.isNotEmpty() ? name + " - " + instrument : name;
    };

    sessionView_->trackColour = [this] (int trackIndex)
    {
        if (trackIndex >= 0 && trackIndex < static_cast<int> (arrangement_.tracks().size()))
        {
            const auto& track = arrangement_.tracks()[static_cast<std::size_t> (trackIndex)];
            return Theme::trackColour (track.colour, track.group);
        }

        if (trackIndex >= 0 && trackIndex < static_cast<int> (mixer_.channels().size()))
        {
            const auto& channel = mixer_.channels()[static_cast<std::size_t> (trackIndex)];
            return Theme::trackColour (channel.colour, channel.group);
        }

        return Theme::accent();
    };

    sessionView_->trackGroup = [this] (int trackIndex)
    {
        if (trackIndex >= 0 && trackIndex < static_cast<int> (arrangement_.tracks().size()))
            return arrangement_.tracks()[static_cast<std::size_t> (trackIndex)].group;

        return juce::String();
    };

    sessionView_->isGroupCollapsed = [this] (const juce::String& group)
    {
        return arrangementView_->collapsedGroups().contains (group);
    };

    sessionView_->onToggleGroup = [this] (const juce::String& group)
    {
        toggleGroupCollapse (group);
    };

    arrangementView_->pitchData = [this] (int trackIndex) -> const PianoRollModel*
    {
        if (trackIndex >= 0 && trackIndex < static_cast<int> (trackPianoRolls_.size()))
            return &trackPianoRolls_[static_cast<std::size_t> (trackIndex)];

        return nullptr;
    };

    stepView_->onChanged = [this]
    {
        if (runtime_ != nullptr)
            runtime_->setPattern (steps_.pattern());

        markProjectDirty();
        stepView_->repaint();
    };

    pianoView_->onChanged = [this]
    {
        if (pianoTrack_ >= 0 && pianoTrack_ < static_cast<int> (trackPianoRolls_.size()))
            trackPianoRolls_[static_cast<std::size_t> (pianoTrack_)] = pianoRoll_;

        applyPianoRollToEngine();
        markProjectDirty();
        pianoView_->repaint();
    };

    arrangementView_->onChanged = [this]
    {
        const auto selected = arrangement_.selectedClip();

        if (selected.isNotEmpty())
            if (const auto* clip = arrangement_.findClip (selected))
                for (int track = 0; track < static_cast<int> (arrangement_.tracks().size());
                     ++track)
                {
                    if (arrangement_.tracks()[static_cast<std::size_t> (track)].id
                        == clip->trackId)
                    {
                        switchPianoTrack (track);
                        break;
                    }
                }

        materializeArrangementPlayback();
        markProjectDirty();
    };

    arrangementView_->onTrackRenameRequested = [this] (const juce::String& trackId)
    {
        showTrackManager (trackId);
    };

    arrangementView_->isTrackMuted = [this] (const juce::String& trackId)
    {
        const auto* channel = mixer_.findChannel (trackId);
        return channel != nullptr && channel->mute;
    };

    arrangementView_->isTrackSoloed = [this] (const juce::String& trackId)
    {
        const auto* channel = mixer_.findChannel (trackId);
        return channel != nullptr && channel->solo;
    };

    arrangementView_->isTrackArmed = [this] (int trackIndex)
    {
        return runtime_ != nullptr && runtime_->isTrackArmed (trackIndex);
    };

    arrangementView_->onToggleMute = [this] (const juce::String& trackId)
    {
        const auto* channel = mixer_.findChannel (trackId);

        if (channel == nullptr)
            return;

        const auto newState = ! channel->mute;
        const auto selected = arrangementView_->selectedTrackIndices();
        int clickedIndex = -1;

        for (int i = 0; i < static_cast<int> (arrangement_.tracks().size()); ++i)
            if (arrangement_.tracks()[static_cast<std::size_t> (i)].id == trackId)
            {
                clickedIndex = i;
                break;
            }

        const auto batch = selected.size() > 1 && clickedIndex >= 0
                        && std::find (selected.begin(), selected.end(), clickedIndex)
                               != selected.end();

        if (batch)
        {
            for (const auto index : selected)
                if (index >= 0 && index < static_cast<int> (arrangement_.tracks().size()))
                    mixer_.setMute (
                        arrangement_.tracks()[static_cast<std::size_t> (index)].id, newState);
        }
        else
        {
            mixer_.setMute (trackId, newState);
        }

        if (runtime_ != nullptr)
            runtime_->applyMixer (mixer_);

        markProjectDirty();
        mixerView_->repaint();
        arrangementView_->repaint();
    };

    arrangementView_->onToggleSolo = [this] (const juce::String& trackId)
    {
        const auto* channel = mixer_.findChannel (trackId);

        if (channel == nullptr)
            return;

        const auto newState = ! channel->solo;
        const auto selected = arrangementView_->selectedTrackIndices();
        int clickedIndex = -1;

        for (int i = 0; i < static_cast<int> (arrangement_.tracks().size()); ++i)
            if (arrangement_.tracks()[static_cast<std::size_t> (i)].id == trackId)
            {
                clickedIndex = i;
                break;
            }

        const auto batch = selected.size() > 1 && clickedIndex >= 0
                        && std::find (selected.begin(), selected.end(), clickedIndex)
                               != selected.end();

        if (batch)
        {
            for (const auto index : selected)
                if (index >= 0 && index < static_cast<int> (arrangement_.tracks().size()))
                    mixer_.setSolo (
                        arrangement_.tracks()[static_cast<std::size_t> (index)].id, newState);
        }
        else
        {
            mixer_.setSolo (trackId, newState);
        }

        if (runtime_ != nullptr)
            runtime_->applyMixer (mixer_);

        markProjectDirty();
        mixerView_->repaint();
        arrangementView_->repaint();
    };

    arrangementView_->onToggleArm = [this] (int trackIndex)
    {
        if (runtime_ == nullptr)
            return;

        const auto count = static_cast<int> (arrangement_.tracks().size());
        auto armed = runtime_->armedTracks();

        if (armed.empty())
            for (int index = 0; index < count; ++index)
                armed.push_back (index);

        const auto newState = ! runtime_->isTrackArmed (trackIndex);
        const auto selected = arrangementView_->selectedTrackIndices();
        const auto batch = selected.size() > 1
                        && std::find (selected.begin(), selected.end(), trackIndex)
                               != selected.end();
        auto targets = batch ? selected : std::vector<int> { trackIndex };

        for (const auto target : targets)
        {
            armed.erase (std::remove (armed.begin(), armed.end(), target), armed.end());

            if (newState && target >= 0 && target < count)
                armed.push_back (target);
        }

        std::sort (armed.begin(), armed.end());
        armed.erase (std::unique (armed.begin(), armed.end()), armed.end());

        runtime_->setArmedTracks (armed);
        arrangementView_->repaint();
    };

    arrangementView_->onOpenInstrument = [this] (int trackIndex)
    {
        if (runtime_ != nullptr)
            showInstrumentDialog (this, *runtime_, trackIndex);
    };

    arrangementView_->onMoveTrack = [this] (int from, int to)
    {
        moveTrack (from, to);
    };

    if (runtime_ != nullptr)
    {
        runtime_->setPattern (steps_.pattern());
        runtime_->applyMixer (mixer_);
    }

    playButton_.onClick = [this]
    {
        if (runtime_ != nullptr)
        {
            if (runtime_->isPlaying())
            {
                runtime_->stop();
                playButton_.setButtonText (tr ("Play"));
                recordButton_.setButtonText (tr ("Record"));
            }
            else
            {
                runtime_->play();
                playButton_.setButtonText (tr ("Stop"));
            }
        }
    };

    recordButton_.onClick = [this]
    {
        if (runtime_ == nullptr)
            return;

        if (runtime_->isRecording())
        {
            runtime_->stop();
            recordButton_.setButtonText (tr ("Record"));
            playButton_.setButtonText (tr ("Play"));

            if (currentView() == MainView::Session)
                captureSessionRecordings();
        }
        else
        {
            auto rangeStart = runtime_->positionBeats();
            auto rangeEnd = rangeStart + 4.0;

            if (runtime_->isPunchEnabled()
                && runtime_->punchEndBeats() > runtime_->punchStartBeats())
            {
                rangeStart = juce::jmax (0.0, runtime_->punchStartBeats());
                rangeEnd = runtime_->punchEndBeats();
            }

            const auto armed = runtime_->armedTracks();
            std::vector<AppRuntime::TakeInfo> overlapping;

            for (const auto& take : runtime_->takes())
            {
                if (! armed.empty()
                    && std::find (armed.begin(), armed.end(), take.track) == armed.end())
                    continue;

                if (take.startBeats < rangeEnd
                    && take.startBeats + take.lengthBeats > rangeStart)
                    overlapping.push_back (take);
            }

            if (! overlapping.empty())
            {
                juce::AlertWindow dialog (
                    tr ("Replace take?"),
                    juce::String (overlapping.size())
                        + tr (" existing take(s) overlap the record range.\n"
                              "Replace them, overdub on top, or cancel?"),
                    juce::MessageBoxIconType::QuestionIcon);
                dialog.addButton (tr ("Replace"), 1, juce::KeyPress (juce::KeyPress::returnKey));
                dialog.addButton (tr ("Overdub"), 2);
                dialog.addButton (tr ("Cancel"), 0, juce::KeyPress (juce::KeyPress::escapeKey));

                const auto choice = dialog.runModalLoop();

                if (choice == 0)
                    return;

                if (choice == 1)
                    for (const auto& take : overlapping)
                        runtime_->deleteTake (take.id);
            }

            runtime_->record();
            recordButton_.setButtonText (tr ("Stop Rec"));
            playButton_.setButtonText (tr ("Stop"));
        }
    };

    punchButton_.setClickingTogglesState (true);
    punchButton_.setTooltip (tr ("Record only inside the current loop range"));
    punchButton_.onClick = [this]
    {
        if (runtime_ != nullptr)
            runtime_->setPunchEnabled (punchButton_.getToggleState());
    };
    punchButton_.setEnabled (runtime_ != nullptr);

    punchRangeButton_.onClick = [this]
    {
        if (runtime_ != nullptr)
            showPunchRangeDialog (this, *runtime_);
    };
    punchRangeButton_.setEnabled (runtime_ != nullptr);

    countInBox_.addItemList ({ "Count-in: Off", "Count-in: 1 Beat", "Count-in: 2 Beats",
                               "Count-in: 1 Bar", "Count-in: 2 Bars" }, 1);
    countInBox_.setSelectedId (1, juce::dontSendNotification);
    countInBox_.onChange = [this]
    {
        if (runtime_ != nullptr)
            runtime_->setCountInMode (static_cast<CountInMode> (countInBox_.getSelectedId() - 1));
    };

    inputBox_.addItemList ({ "Input: MIDI", "Input: Audio", "Input: MIDI+Audio" }, 1);
    inputBox_.setSelectedId (1, juce::dontSendNotification);
    inputBox_.onChange = [this]
    {
        if (runtime_ != nullptr)
            runtime_->setInputSource (static_cast<InputSource> (inputBox_.getSelectedId() - 1));
    };
    inputBox_.setEnabled (runtime_ != nullptr);

    monitorButton_.setClickingTogglesState (true);
    monitorButton_.onClick = [this]
    {
        if (runtime_ != nullptr)
            runtime_->setInputMonitoring (monitorButton_.getToggleState());
    };
    monitorButton_.setEnabled (runtime_ != nullptr);

    gainButton_.onClick = [this]
    {
        if (runtime_ != nullptr)
            showInputGainDialog (this, *runtime_);
    };
    gainButton_.setEnabled (runtime_ != nullptr);

    takesButton_.onClick = [this]
    {
        if (runtime_ != nullptr)
            showTakeManagerDialog (this, *runtime_);
    };
    takesButton_.setEnabled (runtime_ != nullptr);

    armButton_.onClick = [this]
    {
        if (runtime_ != nullptr)
            showRecordArmDialog (this, *runtime_);
    };
    armButton_.setEnabled (runtime_ != nullptr);

    instrumentButton_.onClick = [this]
    {
        if (runtime_ != nullptr)
        {
            showInstrumentDialog (this, *runtime_);
            refreshVelocityLayers();
            markProjectDirty();
        }
    };
    instrumentButton_.setEnabled (runtime_ != nullptr);

    browseButton_.onClick = [this]
    {
        if (runtime_ != nullptr)
        {
            showInstrumentBrowserDialog (this, *runtime_);
            refreshVelocityLayers();
            markProjectDirty();
        }
    };
    browseButton_.setTooltip (tr ("Search bundled SF2 and Windows GM presets"));
    browseButton_.setEnabled (runtime_ != nullptr);

    mappingButton_.onClick = [this]
    {
        if (runtime_ != nullptr)
        {
            showMappingDialog (this, *runtime_);
            refreshVelocityLayers();
        }
    };
    mappingButton_.setEnabled (runtime_ != nullptr);

    catalogButton_.onClick = [this]
    {
        if (runtime_ != nullptr)
            showCatalogDialog (this, *runtime_);
    };
    catalogButton_.setTooltip (tr ("Browse installed catalog instruments"));
    catalogButton_.setEnabled (runtime_ != nullptr);

    vst3Button_.onClick = [this]
    {
        if (runtime_ != nullptr)
            showPluginLoadDialog (this, *runtime_, [this] { markProjectDirty(); });
    };
    vst3Button_.setTooltip (tr ("Load a VST3 plugin onto a track"));
    vst3Button_.setEnabled (runtime_ != nullptr);

    pluginsButton_.onClick = [this]
    {
        if (runtime_ != nullptr)
            showPluginManagerDialog (this, *runtime_, [this] { markProjectDirty(); });
    };
    pluginsButton_.setTooltip (tr ("Edit, bypass or remove track plugins"));
    pluginsButton_.setEnabled (runtime_ != nullptr);

    midiButton_.onClick = [this]
    {
        juce::FileChooser chooser ("Import MIDI", 
                                   juce::File::getSpecialLocation (
                                       juce::File::userDocumentsDirectory),
                                   "*.mid;*.midi");

        if (! chooser.browseForFileToOpen())
            return;

        juce::String error;

        if (! importMidiFile (chooser.getResult(),
                              chooser.getResult().getFileNameWithoutExtension(), error))
            showProjectError (error);
    };
    midiButton_.setTooltip (tr ("Import a Standard MIDI File into per-track piano rolls"));
    midiButton_.setEnabled (runtime_ != nullptr);

    examplesButton_.onClick = [this] { showExamplesDialog(); };
    examplesButton_.setTooltip (tr ("Load a bundled example arrangement"));
    examplesButton_.setEnabled (runtime_ != nullptr);

    addTrackButton_.onClick = [this]
    {
        const auto index = static_cast<int> (arrangement_.tracks().size()) + 1;
        const auto id = "track-" + juce::String (index);
        const auto name = "Track " + juce::String (index);

        arrangement_.addTrack (id, name);
        mixer_.addChannel (id, name);

        if (runtime_ != nullptr)
            runtime_->applyMixer (mixer_);

        const auto sessionTrack = session_.numTracks();
        session_.resize (session_.numScenes(), sessionTrack + 1);

        Pattern sessionPattern (1, 480, 4);
        sessionPattern.addNote (0, LogicalDrum::Kick, 0.9f);
        sessionPattern.addNote (4, LogicalDrum::Snare, 0.8f);
        session_.setClip (0, sessionTrack, "Track " + juce::String (sessionTrack + 1));
        session_.setClipPattern (0, sessionTrack, sessionPattern);

        if (runtime_ != nullptr)
            runtime_->syncLauncher (session_);

        refreshPianoTrackBox();
        materializeArrangementPlayback();
        markProjectDirty();
        arrangementView_->repaint();
        mixerView_->repaint();
        sessionView_->repaint();
    };

    removeTrackButton_.onClick = [this]
    {
        if (arrangement_.tracks().empty())
            return;

        const auto id = arrangement_.tracks().back().id;
        arrangement_.removeTrack (id);
        mixer_.removeChannel (id);

        if (runtime_ != nullptr)
            runtime_->applyMixer (mixer_);

        if (session_.numTracks() > 1)
        {
            session_.resize (session_.numScenes(), session_.numTracks() - 1);

            if (runtime_ != nullptr)
                runtime_->syncLauncher (session_);
        }

        refreshPianoTrackBox();
        materializeArrangementPlayback();
        markProjectDirty();
        arrangementView_->repaint();
        mixerView_->repaint();
        sessionView_->repaint();
    };

    addSceneButton_.onClick = [this]
    {
        session_.resize (session_.numScenes() + 1, session_.numTracks());
        markProjectDirty();
        sessionView_->repaint();
    };

    removeSceneButton_.onClick = [this]
    {
        if (session_.numScenes() > 1)
        {
            session_.resize (session_.numScenes() - 1, session_.numTracks());

            if (runtime_ != nullptr)
                runtime_->syncLauncher (session_);

            markProjectDirty();
            sessionView_->repaint();
        }
    };

    tempoSlider_.setSliderStyle (juce::Slider::IncDecButtons);
    tempoSlider_.setTextBoxStyle (juce::Slider::TextBoxLeft, false, 54, 20);
    tempoSlider_.setRange (20.0, 300.0, 1.0);
    tempoSlider_.setValue (runtime_ != nullptr ? runtime_->tempoBpm() : 120.0,
                           juce::dontSendNotification);
    tempoSlider_.setTextValueSuffix (" BPM");
    tempoSlider_.onValueChange = [this]
    {
        if (runtime_ != nullptr)
        {
            runtime_->setTempoBpm (tempoSlider_.getValue());
            markProjectDirty();
        }
    };

    metronomeButton_.setClickingTogglesState (true);
    metronomeButton_.setTooltip (tr ("Enable the metronome click"));
    metronomeButton_.onClick = [this]
    {
        if (runtime_ != nullptr)
            runtime_->setMetronomeEnabled (metronomeButton_.getToggleState());
    };
    metronomeButton_.setEnabled (runtime_ != nullptr);

    const int timeSignatures[][2] = { { 2, 4 }, { 3, 4 }, { 4, 4 }, { 5, 4 }, { 6, 4 }, { 7, 4 },
                                      { 3, 8 }, { 5, 8 }, { 6, 8 }, { 7, 8 }, { 9, 8 }, { 12, 8 } };

    for (const auto& signature : timeSignatures)
        timeSigBox_.addItem (juce::String (signature[0]) + "/" + juce::String (signature[1]),
                             signature[0] * 100 + signature[1]);

    timeSigBox_.onChange = [this]
    {
        const auto id = timeSigBox_.getSelectedId();

        if (id <= 0 || runtime_ == nullptr)
            return;

        if (runtime_->setTimeSignature (id / 100, id % 100))
            markProjectDirty();
    };
    timeSigBox_.setEnabled (runtime_ != nullptr);
    timeSigBox_.setTooltip (tr ("Time signature"));
    syncTimeSignatureControl (runtime_ != nullptr ? runtime_->timeSignatureNumerator() : 4,
                              runtime_ != nullptr ? runtime_->timeSignatureDenominator() : 4);

    metronomeVolumeSlider_.setSliderStyle (juce::Slider::LinearHorizontal);
    metronomeVolumeSlider_.setTextBoxStyle (juce::Slider::TextBoxRight, false, 40, 18);
    metronomeVolumeSlider_.setRange (0.2, 1.0, 0.01);
    metronomeVolumeSlider_.setValue (runtime_ != nullptr
                                         ? static_cast<double> (runtime_->metronomeVolume())
                                         : 0.6,
                                     juce::dontSendNotification);
    metronomeVolumeSlider_.setTooltip (tr ("Metronome level"));
    metronomeVolumeSlider_.onValueChange = [this]
    {
        if (runtime_ != nullptr)
        {
            runtime_->setMetronomeVolume (static_cast<float> (metronomeVolumeSlider_.getValue()));
            markProjectDirty();
        }
    };
    metronomeVolumeSlider_.setEnabled (runtime_ != nullptr);

    metronomeEmphasisButton_.setClickingTogglesState (true);
    metronomeEmphasisButton_.setTooltip (tr ("Accent the first beat of each bar"));
    metronomeEmphasisButton_.setToggleState (runtime_ != nullptr && runtime_->metronomeEmphasis(),
                                             juce::dontSendNotification);
    metronomeEmphasisButton_.onClick = [this]
    {
        if (runtime_ != nullptr)
        {
            runtime_->setMetronomeEmphasis (metronomeEmphasisButton_.getToggleState());
            markProjectDirty();
        }
    };
    metronomeEmphasisButton_.setEnabled (runtime_ != nullptr);

    transportLabel_.setFont (juce::Font (juce::FontOptions (12.0f)));
    transportLabel_.setColour (juce::Label::textColourId, Theme::textDim());
    transportLabel_.setJustificationType (juce::Justification::centredRight);

    addAndMakeVisible (tempoSlider_);
    addAndMakeVisible (timeSigBox_);
    addAndMakeVisible (metronomeButton_);
    addAndMakeVisible (metronomeVolumeSlider_);
    addAndMakeVisible (metronomeEmphasisButton_);
    addAndMakeVisible (transportLabel_);

    addAndMakeVisible (newButton_);
    addAndMakeVisible (openButton_);
    addAndMakeVisible (saveButton_);
    addAndMakeVisible (saveAsButton_);
    addAndMakeVisible (recoverButton_);
    addAndMakeVisible (recentBox_);
    addAndMakeVisible (projectLabel_);
    addAndMakeVisible (statusLabel_);
    addAndMakeVisible (playButton_);
    addAndMakeVisible (recordButton_);
    addAndMakeVisible (punchButton_);
    addAndMakeVisible (punchRangeButton_);
    addAndMakeVisible (countInBox_);
    addAndMakeVisible (inputBox_);
    addAndMakeVisible (monitorButton_);
    addAndMakeVisible (gainButton_);
    addAndMakeVisible (takesButton_);
    addAndMakeVisible (armButton_);
    addAndMakeVisible (instrumentButton_);
    addAndMakeVisible (browseButton_);
    addAndMakeVisible (mappingButton_);
    addAndMakeVisible (catalogButton_);
    addAndMakeVisible (vst3Button_);
    addAndMakeVisible (pluginsButton_);
    addAndMakeVisible (midiButton_);
    addAndMakeVisible (examplesButton_);
    addAndMakeVisible (addTrackButton_);
    addAndMakeVisible (removeTrackButton_);
    addAndMakeVisible (addSceneButton_);
    addAndMakeVisible (removeSceneButton_);
    addAndMakeVisible (*arrangementView_);
    addAndMakeVisible (*sessionView_);
    addAndMakeVisible (*mixerView_);
    addAndMakeVisible (*stepView_);
    addAndMakeVisible (*pianoView_);
    addAndMakeVisible (pianoTrackBox_);
    addAndMakeVisible (*effectPanel_);
    pianoTrackBox_.setVisible (false);

    addAndMakeVisible (arrangementButton_);
    addAndMakeVisible (sessionButton_);
    addAndMakeVisible (mixerButton_);
    addAndMakeVisible (stepsButton_);
    addAndMakeVisible (pianoButton_);
    addAndMakeVisible (exportButton_);

    arrangementButton_.onClick = [this] { setView (MainView::Arrangement); };
    sessionButton_.onClick = [this] { setView (MainView::Session); };
    mixerButton_.onClick = [this] { setEditorView (EditorView::Mixer); };
    stepsButton_.onClick = [this] { setEditorView (EditorView::Steps); };
    pianoButton_.onClick = [this] { setEditorView (EditorView::Piano); };
    exportButton_.onClick = [this]
    {
        if (runtime_ != nullptr)
            showExportDialog (this, *runtime_);
    };
    exportButton_.setEnabled (runtime_ != nullptr);

    fileMenuButton_.onClick = [this] { showFileMenu(); };
    viewMenuButton_.onClick = [this] { showViewMenu(); };
    recordMenuButton_.onClick = [this] { showRecordMenu(); };
    instrumentMenuButton_.onClick = [this] { showInstrumentMenu(); };
    trackMenuButton_.onClick = [this] { showTrackMenu(); };
    helpMenuButton_.onClick = [this] { showHelpMenu(); };

    addAndMakeVisible (fileMenuButton_);
    addAndMakeVisible (viewMenuButton_);
    addAndMakeVisible (recordMenuButton_);
    addAndMakeVisible (instrumentMenuButton_);
    addAndMakeVisible (trackMenuButton_);
    addAndMakeVisible (helpMenuButton_);

    juce::Component* groupedControls[] = {
        &newButton_, &openButton_, &saveButton_, &saveAsButton_, &recoverButton_,
        &vst3Button_, &pluginsButton_, &midiButton_, &examplesButton_,
        &arrangementButton_, &sessionButton_, &mixerButton_, &stepsButton_, &pianoButton_,
        &exportButton_, &punchButton_, &punchRangeButton_, &monitorButton_, &gainButton_,
        &takesButton_, &armButton_, &instrumentButton_, &browseButton_, &mappingButton_,
        &catalogButton_, &addTrackButton_, &removeTrackButton_, &addSceneButton_,
        &removeSceneButton_
    };

    for (auto* component : groupedControls)
        component->setVisible (false);

    setView (MainView::Arrangement);
    setEditorView (EditorView::Steps);

    if (projectSession_ != nullptr && projectSession_->language().equalsIgnoreCase ("zh"))
        setLanguage (Language::Chinese);

    applyLanguage();

    if (projectSession_ != nullptr)
        juce::Desktop::getInstance().setGlobalScaleFactor (projectSession_->uiScale());

    setWantsKeyboardFocus (true);
    setTitle ("PRW - Private Rhythm Workstation");
    setDescription ("Arrangement, Session, Mixer, Step and Piano editors");

    fileMenuButton_.setExplicitFocusOrder (1);
    viewMenuButton_.setExplicitFocusOrder (2);
    instrumentMenuButton_.setExplicitFocusOrder (3);
    recordMenuButton_.setExplicitFocusOrder (4);
    trackMenuButton_.setExplicitFocusOrder (5);
    helpMenuButton_.setExplicitFocusOrder (6);
    playButton_.setExplicitFocusOrder (10);
    recordButton_.setExplicitFocusOrder (11);
    tempoSlider_.setExplicitFocusOrder (12);
    timeSigBox_.setExplicitFocusOrder (13);
    metronomeButton_.setExplicitFocusOrder (14);
    arrangementButton_.setExplicitFocusOrder (20);
    sessionButton_.setExplicitFocusOrder (21);
    mixerButton_.setExplicitFocusOrder (22);
    stepsButton_.setExplicitFocusOrder (23);
    pianoButton_.setExplicitFocusOrder (24);
    exportButton_.setExplicitFocusOrder (25);

    fileMenuButton_.setDescription ("File menu: new, open, save, export");
    viewMenuButton_.setDescription ("View menu: zoom, editors, automation, preferences");
    instrumentMenuButton_.setDescription ("Instrument menu: SF2/SFZ, presets, catalog, VST3");
    recordMenuButton_.setDescription ("Recording menu: punch, monitoring, count-in");
    trackMenuButton_.setDescription ("Track menu: add or remove tracks and scenes");
    helpMenuButton_.setDescription ("Help menu: guides, docs, log and about");
    playButton_.setDescription ("Play or stop the transport (Space)");
    recordButton_.setDescription ("Start or stop recording");
    tempoSlider_.setDescription ("Project tempo in BPM");
    timeSigBox_.setDescription ("Time signature");
    metronomeButton_.setDescription ("Enable the metronome click");
    punchButton_.setDescription ("Record only inside the loop or punch range");
    monitorButton_.setDescription ("Monitor the audio input");
    instrumentButton_.setDescription ("Choose the instrument for the selected track");
    browseButton_.setDescription ("Browse soundfont presets");
    catalogButton_.setDescription ("Browse the instrument catalog");
    addTrackButton_.setDescription ("Add a track");
    removeTrackButton_.setDescription ("Remove the last track");
    addSceneButton_.setDescription ("Add a scene");
    removeSceneButton_.setDescription ("Remove the last scene");
    arrangementButton_.setDescription ("Show the Arrangement view");
    sessionButton_.setDescription ("Show the Session clip launcher");
    mixerButton_.setDescription ("Show the mixer editor");
    stepsButton_.setDescription ("Show the step sequencer editor");
    pianoButton_.setDescription ("Show the piano roll editor");
    exportButton_.setDescription ("Export audio or MIDI");

    setSize (2040, 820);

    if (runtime_ != nullptr)
        startTimerHz (20);
}

MainComponent::~MainComponent()
{
    setLookAndFeel (nullptr);
    ProgramChangePlugin::onProgramChange = nullptr;

    if (projectSession_ != nullptr)
        projectSession_->endSession();
}

void MainComponent::refreshVelocityLayers()
{
    if (runtime_ == nullptr)
        return;

    const auto boundaries = runtime_->velocityLayerBoundariesForTrack (0);

    stepView_->setVelocityBoundaries (boundaries);
    pianoView_->setVelocityBoundaries (boundaries);
    stepView_->repaint();
    pianoView_->repaint();
}

juce::String MainComponent::trackInstrumentLabel (int trackIndex) const
{
    if (trackIndex >= 0 && trackIndex < static_cast<int> (trackInstrumentLabels_.size()))
        return trackInstrumentLabels_[static_cast<std::size_t> (trackIndex)];

    if (runtime_ == nullptr)
        return {};

    const auto instruments = runtime_->trackInstruments();

    if (trackIndex < 0 || trackIndex >= static_cast<int> (instruments.size()))
        return {};

    const auto& info = instruments[static_cast<std::size_t> (trackIndex)];

    if (info.sourceType.equalsIgnoreCase ("4osc"))
        return "4OSC";

    if (info.sourceType.equalsIgnoreCase ("sfz") || info.sourceType.equalsIgnoreCase ("sfizz"))
        return juce::File (info.path).getFileNameWithoutExtension();

    return "SF2 " + juce::String (info.bank) + ":" + juce::String (info.preset);
}

void MainComponent::refreshPianoTrackBox()
{
    const auto runtimeNames = runtime_ != nullptr ? runtime_->trackNames()
                                                  : std::vector<juce::String>();
    const auto count = juce::jmax (
        static_cast<int> (runtimeNames.size()),
        juce::jmax (static_cast<int> (arrangement_.tracks().size()),
                    static_cast<int> (trackPianoRolls_.size())));

    if (count <= 0)
        return;

    trackPianoRolls_.resize (static_cast<std::size_t> (count));

    trackInstrumentLabels_.assign (static_cast<std::size_t> (count), {});

    if (runtime_ != nullptr)
    {
        const auto instruments = runtime_->trackInstruments();
        const auto& presets = cachedSoundFontPresets (juce::File (runtime_->soundFontPath()));

        for (int index = 0; index < count
                              && index < static_cast<int> (instruments.size()); ++index)
        {
            const auto& info = instruments[static_cast<std::size_t> (index)];

            if (info.sourceType.equalsIgnoreCase ("4osc"))
            {
                trackInstrumentLabels_[static_cast<std::size_t> (index)] = "4OSC";
                continue;
            }

            if (info.sourceType.equalsIgnoreCase ("sfz")
                || info.sourceType.equalsIgnoreCase ("sfizz"))
            {
                trackInstrumentLabels_[static_cast<std::size_t> (index)] =
                    juce::File (info.path).getFileNameWithoutExtension();
                continue;
            }

            for (const auto& preset : presets)
            {
                if (preset.bank == info.bank && preset.preset == info.preset)
                {
                    trackInstrumentLabels_[static_cast<std::size_t> (index)] = preset.name;
                    break;
                }
            }

            if (trackInstrumentLabels_[static_cast<std::size_t> (index)].isEmpty())
                trackInstrumentLabels_[static_cast<std::size_t> (index)] =
                    "SF2 " + juce::String (info.bank) + ":" + juce::String (info.preset);
        }
    }

    pianoTrackBox_.clear (juce::dontSendNotification);

    for (int index = 0; index < count; ++index)
    {
        juce::String name = index < static_cast<int> (arrangement_.tracks().size())
                                ? arrangement_.tracks()[static_cast<std::size_t> (index)].name
                                : juce::String();

        if (name.isEmpty() && index < static_cast<int> (mixer_.channels().size()))
            name = mixer_.channels()[static_cast<std::size_t> (index)].name;

        if (name.isEmpty() && ! runtimeNames.empty()
            && index < static_cast<int> (runtimeNames.size()))
            name = runtimeNames[static_cast<std::size_t> (index)];

        if (name.isEmpty())
            name = "Track " + juce::String (index + 1);

        const auto instrument = trackInstrumentLabel (index);
        const auto label = "Editor track: " + name
                         + (instrument.isNotEmpty() ? " - " + instrument : juce::String());

        pianoTrackBox_.addItem (label, index + 1);
    }

    pianoTrack_ = juce::jlimit (0, count - 1, pianoTrack_);
    pianoTrackBox_.setSelectedId (pianoTrack_ + 1, juce::dontSendNotification);
}

void MainComponent::switchPianoTrack (int trackIndex)
{
    if (trackIndex < 0 || trackIndex >= static_cast<int> (trackPianoRolls_.size()))
        return;

    if (pianoTrack_ >= 0 && pianoTrack_ < static_cast<int> (trackPianoRolls_.size()))
        trackPianoRolls_[static_cast<std::size_t> (pianoTrack_)] = pianoRoll_;

    pianoTrack_ = trackIndex;
    pianoRoll_ = trackPianoRolls_[static_cast<std::size_t> (pianoTrack_)];
    pianoView_->repaint();
}

void MainComponent::applyPianoRollToEngine()
{
    if (runtime_ == nullptr)
        return;

    if (pianoTrack_ >= 0 && pianoTrack_ < static_cast<int> (trackPianoRolls_.size()))
        trackPianoRolls_[static_cast<std::size_t> (pianoTrack_)] = pianoRoll_;

    materializeArrangementPlayback();
}

void MainComponent::materializeArrangementPlayback()
{
    if (runtime_ == nullptr)
        return;

    const auto& tracks = arrangement_.tracks();
    double loopLength = 4.0;

    for (int trackIndex = 0; trackIndex < static_cast<int> (tracks.size()); ++trackIndex)
    {
        const auto& track = tracks[static_cast<std::size_t> (trackIndex)];
        const PianoRollModel* roll =
            trackIndex < static_cast<int> (trackPianoRolls_.size())
                ? &trackPianoRolls_[static_cast<std::size_t> (trackIndex)] : nullptr;
        double rollLength = 0.0;

        if (roll != nullptr)
            for (const auto& note : roll->notes())
                rollLength = juce::jmax (rollLength, note.startBeat + note.lengthBeats);

        std::vector<AppRuntime::ArrangementClipNotes> specs;

        for (const auto& clip : arrangement_.clipsOnTrack (track.id))
        {
            if (clip.audioFile.isNotEmpty())
            {
                specs.push_back ({ clip.id, clip.startBeat, clip.lengthBeats, {},
                                   clip.audioFile, clip.fadeInBeats, clip.fadeOutBeats });
                loopLength = juce::jmax (loopLength, clip.startBeat + clip.lengthBeats);
                continue;
            }

            std::vector<AppRuntime::PianoNote> notes;
            const auto fadedVelocity = [&clip] (int velocity, double startBeat)
            {
                auto scale = 1.0;

                if (clip.fadeInBeats > 0.0 && startBeat < clip.fadeInBeats)
                    scale *= startBeat / clip.fadeInBeats;

                const auto fadeOutStart = clip.lengthBeats - clip.fadeOutBeats;

                if (clip.fadeOutBeats > 0.0 && startBeat > fadeOutStart)
                    scale *= (clip.lengthBeats - startBeat) / clip.fadeOutBeats;

                return juce::jlimit (1, 127,
                                     juce::roundToInt (velocity * juce::jlimit (0.0, 1.0, scale)));
            };

            if (roll != nullptr && rollLength > 0.0)
            {
                if (clip.loop)
                {
                    for (double offset = 0.0; offset < clip.lengthBeats - 1.0e-6;
                         offset += rollLength)
                    {
                        for (const auto& note : roll->notes())
                        {
                            const auto start = offset + note.startBeat;

                            if (start >= clip.lengthBeats)
                                continue;

                            const auto length = juce::jmin (
                                note.lengthBeats, clip.lengthBeats - start);

                            if (length > 0.0)
                                notes.push_back ({ note.pitch, start, length,
                                                   fadedVelocity (note.velocity, start) });
                        }
                    }
                }
                else
                {
                    for (const auto& note : roll->notes())
                    {
                        if (note.startBeat >= clip.lengthBeats)
                            continue;

                        const auto length = juce::jmin (
                            note.lengthBeats, clip.lengthBeats - note.startBeat);

                        if (length > 0.0)
                            notes.push_back ({ note.pitch, note.startBeat, length,
                                               fadedVelocity (note.velocity, note.startBeat) });
                    }
                }
            }

            if (! notes.empty())
                specs.push_back ({ clip.id, clip.startBeat, clip.lengthBeats,
                                   std::move (notes) });

            loopLength = juce::jmax (loopLength, clip.startBeat + clip.lengthBeats);
        }

        if (specs.empty() && roll != nullptr && rollLength > 0.0)
        {
            std::vector<AppRuntime::PianoNote> notes;

            for (const auto& note : roll->notes())
                notes.push_back ({ note.pitch, note.startBeat, note.lengthBeats,
                                   note.velocity });

            const auto length = juce::jmax (4.0, std::ceil (rollLength));
            specs.push_back ({ "fallback", 0.0, length, std::move (notes) });
            loopLength = juce::jmax (loopLength, length);
        }

        runtime_->setTrackArrangementClips (trackIndex, specs);
    }

    runtime_->setLoopLengthBeats (juce::jmax (4.0, std::ceil (loopLength)));
}

void MainComponent::createDefaultContent()
{
    juce::String error;

    arrangement_.addTrack ("drums", "Drums", "Rhythm");
    arrangement_.addTrack ("bass", "Bass", "Rhythm");
    arrangement_.addTrack ("keys", "Keys", "Harmony");
    arrangement_.addTrack ("strings", "Strings", "Harmony");

    ArrangementClip drumClip;
    drumClip.id = "clip-1";
    drumClip.trackId = "drums";
    drumClip.startBeat = 0.0;
    drumClip.lengthBeats = 4.0;
    arrangement_.addClip (drumClip, error);

    ArrangementClip bassClip;
    bassClip.id = "clip-2";
    bassClip.trackId = "bass";
    bassClip.startBeat = 4.0;
    bassClip.lengthBeats = 4.0;
    arrangement_.addClip (bassClip, error);

    mixer_.addChannel ("drums", "Drums", "Rhythm");
    mixer_.addChannel ("bass", "Bass", "Rhythm");
    mixer_.addChannel ("keys", "Keys", "Harmony");
    mixer_.addChannel ("strings", "Strings", "Harmony");
    mixer_.setVolumeDb ("drums", -3.0f);
    mixer_.setVolumeDb ("bass", -6.0f);
    mixer_.setPeak ("drums", 0.5f, 0.4f);

    const auto makeBeat = [] (bool snare, bool hats, bool extraKick)
    {
        Pattern pattern (1, 480, 4);

        for (int step = 0; step < 16; step += 4)
            pattern.addNote (step, LogicalDrum::Kick, 0.9f);

        if (extraKick)
            pattern.addNote (10, LogicalDrum::Kick, 0.7f);

        if (snare)
        {
            pattern.addNote (4, LogicalDrum::Snare, 0.8f);
            pattern.addNote (12, LogicalDrum::Snare, 0.8f);
        }

        if (hats)
            for (int step = 0; step < 16; step += 2)
                pattern.addNote (step, LogicalDrum::ClosedHat, 0.4f);

        return pattern;
    };

    session_.setClip (0, 0, "Beat A");
    session_.setClipPattern (0, 0, makeBeat (true, true, false));
    session_.setClip (1, 0, "Beat B");
    session_.setClipPattern (1, 0, makeBeat (true, false, true));
    session_.setClip (0, 1, "Bass A");
    session_.setClipPattern (0, 1, makeBeat (false, true, false));
    session_.setClip (0, 2, "Keys A");
    session_.setClipPattern (0, 2, makeBeat (true, true, true));

    auto& steps = steps_.pattern();

    for (int step = 0; step < 16; step += 4)
        steps.addNote (step, LogicalDrum::Kick, 0.9f);

    for (const int step : { 4, 12 })
        steps.addNote (step, LogicalDrum::Snare, 0.8f);

    for (int step = 0; step < 16; step += 2)
        steps.addNote (step, LogicalDrum::ClosedHat, 0.4f);

    pianoRoll_.addNote (60, 0.0, 1.0, 100);
    pianoRoll_.addNote (64, 1.0, 1.0, 90);
    pianoRoll_.addNote (67, 2.0, 1.0, 80);
    pianoRoll_.addNote (72, 3.0, 1.0, 90);
}

void MainComponent::moveTrack (int from, int to)
{
    const auto count = static_cast<int> (arrangement_.tracks().size());

    if (from < 0 || from >= count || to < 0 || to >= count || from == to)
        return;

    const auto id = arrangement_.tracks()[static_cast<std::size_t> (from)].id;
    arrangement_.moveTrack (id, to);
    mixer_.moveChannel (id, to);
    session_.moveTrack (from, to);

    if (from < static_cast<int> (trackPianoRolls_.size())
        && to < static_cast<int> (trackPianoRolls_.size()))
    {
        auto roll = trackPianoRolls_[static_cast<std::size_t> (from)];
        trackPianoRolls_.erase (trackPianoRolls_.begin() + from);
        trackPianoRolls_.insert (trackPianoRolls_.begin() + to, std::move (roll));
    }

    if (runtime_ != nullptr)
    {
        runtime_->moveTrack (from, to);
        runtime_->applyMixer (mixer_);
        runtime_->syncLauncher (session_);
        materializeArrangementPlayback();
    }

    pianoTrack_ = juce::jlimit (0, juce::jmax (0, static_cast<int> (trackPianoRolls_.size()) - 1),
                                to);
    refreshPianoTrackBox();
    markProjectDirty();
    arrangementView_->repaint();
    mixerView_->repaint();
    sessionView_->repaint();
}

void MainComponent::deleteTrackAt (int index)
{
    const auto count = static_cast<int> (arrangement_.tracks().size());

    if (count <= 1 || index < 0 || index >= count)
        return;

    if (index != count - 1)
        moveTrack (index, count - 1);

    const auto id = arrangement_.tracks().back().id;
    arrangement_.removeTrack (id);
    mixer_.removeChannel (id);

    if (runtime_ != nullptr)
        runtime_->applyMixer (mixer_);

    if (session_.numTracks() > 1)
    {
        session_.resize (session_.numScenes(), session_.numTracks() - 1);

        if (runtime_ != nullptr)
            runtime_->syncLauncher (session_);
    }

    if (! trackPianoRolls_.empty())
        trackPianoRolls_.pop_back();

    if (runtime_ != nullptr)
        runtime_->removeLastTrack();

    pianoTrack_ = juce::jlimit (0, juce::jmax (0, static_cast<int> (trackPianoRolls_.size()) - 1),
                                pianoTrack_);
    refreshPianoTrackBox();
    markProjectDirty();
    arrangementView_->repaint();
    mixerView_->repaint();
    sessionView_->repaint();
}

void MainComponent::showTrackManager (const juce::String& trackId)
{
    int index = -1;
    const auto& tracks = arrangement_.tracks();

    for (int i = 0; i < static_cast<int> (tracks.size()); ++i)
        if (tracks[static_cast<std::size_t> (i)].id == trackId)
        {
            index = i;
            break;
        }

    if (index < 0)
        return;

    const auto name = tracks[static_cast<std::size_t> (index)].name;

    juce::AlertWindow dialog (tr ("Track"), tr ("Rename, reorder, group or delete this track"),
                              juce::MessageBoxIconType::NoIcon);
    dialog.addTextEditor ("name", name, tr ("Name"));
    dialog.addButton (tr ("Rename"), 1, juce::KeyPress (juce::KeyPress::returnKey));
    dialog.addButton (tr ("Move Up"), 2);
    dialog.addButton (tr ("Move Down"), 3);
    dialog.addButton (tr ("Group..."), 5);
    dialog.addButton (tr ("Colour..."), 9);
    dialog.addButton (tr ("Mute Group"), 6);
    dialog.addButton (tr ("Solo Group"), 7);
    dialog.addButton (tr ("Select Clips"), 8);
    dialog.addButton (tr ("Delete"), 4);
    dialog.addButton (tr ("Close"), 0, juce::KeyPress (juce::KeyPress::escapeKey));

    const auto result = dialog.runModalLoop();

    if (result == 1)
    {
        const auto newName = dialog.getTextEditorContents ("name").trim();

        if (newName.isEmpty())
            return;

        arrangement_.renameTrack (trackId, newName);
        mixer_.setChannelName (trackId, newName);
        markProjectDirty();
        arrangementView_->repaint();
        mixerView_->repaint();
        return;
    }

    if (result == 5)
    {
        const auto* arrangementTrack = arrangement_.findTrack (trackId);
        const auto currentGroup = arrangementTrack != nullptr ? arrangementTrack->group
                                                              : juce::String();

        juce::AlertWindow groupDialog (tr ("Track Group"),
                                       tr ("Group name (leave empty to remove)"),
                                       juce::MessageBoxIconType::NoIcon);
        groupDialog.addTextEditor ("group", currentGroup, tr ("Group"));
        groupDialog.addButton (tr ("Apply"), 1, juce::KeyPress (juce::KeyPress::returnKey));
        groupDialog.addButton (tr ("Cancel"), 0, juce::KeyPress (juce::KeyPress::escapeKey));

        if (groupDialog.runModalLoop() != 1)
            return;

        const auto group = groupDialog.getTextEditorContents ("group").trim();
        arrangement_.setTrackGroup (trackId, group);
        mixer_.setChannelGroup (trackId, group);
        markProjectDirty();
        arrangementView_->repaint();
        mixerView_->repaint();
        return;
    }

    if (result == 9)
    {
        const auto* arrangementTrack = arrangement_.findTrack (trackId);
        const auto currentColour = arrangementTrack != nullptr ? arrangementTrack->colour
                                                               : juce::String();
        const auto group = arrangementTrack != nullptr ? arrangementTrack->group : juce::String();

        TrackColourPanel panel (Theme::trackColour (currentColour, group));

        juce::AlertWindow colourDialog (tr ("Track Colour"),
                                        tr ("Pick a preset or a custom colour"),
                                        juce::MessageBoxIconType::NoIcon);
        colourDialog.addCustomComponent (&panel);
        colourDialog.addButton (tr ("Apply"), 1, juce::KeyPress (juce::KeyPress::returnKey));
        colourDialog.addButton (tr ("Reset to Auto/Group"), 2);
        colourDialog.addButton (tr ("Cancel"), 0, juce::KeyPress (juce::KeyPress::escapeKey));

        const auto choice = colourDialog.runModalLoop();

        if (choice == 1)
        {
            const auto colour = panel.selectedColour().toDisplayString (false);
            arrangement_.setTrackColour (trackId, colour);
            mixer_.setChannelColour (trackId, colour);
        }
        else if (choice == 2)
        {
            arrangement_.setTrackColour (trackId, {});
            mixer_.setChannelColour (trackId, {});
        }
        else
        {
            return;
        }

        markProjectDirty();
        arrangementView_->repaint();
        mixerView_->repaint();
        sessionView_->repaint();
        return;
    }

    if (result == 8)
    {
        const auto* arrangementTrack = arrangement_.findTrack (trackId);
        const auto group = arrangementTrack != nullptr ? arrangementTrack->group
                                                       : juce::String();

        if (group.isEmpty())
        {
            juce::AlertWindow::showMessageBoxAsync (
                juce::MessageBoxIconType::InfoIcon, "Track Group",
                "This track has no group. Use Group... first.");
            return;
        }

        arrangement_.selectClipsInGroup (group);
        arrangementView_->repaint();
        return;
    }

    if (result == 6 || result == 7)
    {
        const auto* arrangementTrack = arrangement_.findTrack (trackId);
        const auto group = arrangementTrack != nullptr ? arrangementTrack->group
                                                       : juce::String();

        if (group.isEmpty())
        {
            juce::AlertWindow::showMessageBoxAsync (
                juce::MessageBoxIconType::InfoIcon, "Track Group",
                "This track has no group. Use Group... first.");
            return;
        }

        const auto* channel = mixer_.findChannel (trackId);
        const auto newState = channel != nullptr
                                  ? ! (result == 6 ? channel->mute : channel->solo)
                                  : true;

        if (result == 6)
            mixer_.setGroupMute (group, newState);
        else
            mixer_.setGroupSolo (group, newState);

        if (runtime_ != nullptr)
            runtime_->applyMixer (mixer_);

        markProjectDirty();
        arrangementView_->repaint();
        mixerView_->repaint();
        return;
    }

    if (result == 2 || result == 3)
    {
        moveTrack (index, result == 2 ? index - 1 : index + 1);
        return;
    }

    if (result == 4)
    {
        if (tracks.size() <= 1)
        {
            juce::AlertWindow::showMessageBoxAsync (
                juce::MessageBoxIconType::InfoIcon, "Track",
                "At least one track is required.");
            return;
        }

        const auto confirmed = juce::AlertWindow::showOkCancelBox (
            juce::MessageBoxIconType::QuestionIcon, "Delete track",
            "Delete \"" + name + "\"?", "Delete", "Cancel");

        if (confirmed)
            deleteTrackAt (index);
    }
}

void MainComponent::showFileMenu()
{
    juce::PopupMenu menu;
    menu.addItem (1, tr ("New"));
    menu.addItem (2, tr ("Open..."));
    menu.addItem (3, tr ("Save"));
    menu.addItem (4, tr ("Save As..."));
    menu.addItem (5, tr ("Recover Autosave"), recoverButton_.isEnabled());
    menu.addSeparator();
    menu.addItem (6, tr ("Import MIDI..."));
    menu.addItem (9, tr ("Import Audio Clip..."));
    menu.addItem (10, tr ("Locate Missing Assets..."));

    juce::PopupMenu examples;
    examples.addItem (200, tr ("Winter - Vivaldi (Mvt. I, complete)"));
    examples.addItem (201, tr ("Ruslan and Lyudmila - Glinka (Overture, complete)"));
    examples.addSeparator();
    examples.addItem (202, tr ("Open Examples Folder..."));
    menu.addSubMenu (tr ("Examples"), examples);

    menu.addSeparator();
    menu.addItem (8, tr ("Export..."));

    juce::PopupMenu recent;

    for (int i = 0; i < recentPaths_.size(); ++i)
        recent.addItem (100 + i, juce::File (recentPaths_[i]).getFileName());

    menu.addSubMenu (tr ("Recent Projects"), recent, ! recentPaths_.isEmpty());

    menu.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (&fileMenuButton_),
                        [this] (int result)
                        {
                            if (result == 1) newButton_.triggerClick();
                            else if (result == 2) openButton_.triggerClick();
                            else if (result == 3) saveButton_.triggerClick();
                            else if (result == 4) saveAsButton_.triggerClick();
                            else if (result == 5) recoverButton_.triggerClick();
                            else if (result == 6) midiButton_.triggerClick();
                            else if (result == 9) importAudioClip();
                            else if (result == 10) relinkMissingAudioAssets();
                            else if (result == 200)
                                loadExampleFile ("winter.mid", "Winter (Vivaldi, Mvt. I)");
                            else if (result == 201)
                                loadExampleFile ("ruslan.mid", "Ruslan and Lyudmila (Overture)");
                            else if (result == 202)
                            {
                                const auto directory = findExamplesDirectory();

                                if (directory.isDirectory())
                                    directory.revealToUser();
                                else
                                    showProjectError ("Examples folder not found. Searched:\n"
                                                      + exampleSearchPaths().joinIntoString ("\n"));
                            }
                            else if (result == 8) exportButton_.triggerClick();
                            else if (result >= 100 && result - 100 < recentPaths_.size())
                            {
                                juce::String error;

                                if (! openProjectFile (juce::File (recentPaths_[result - 100]),
                                                       error))
                                    showProjectError (error);
                            }
                        });
}

void MainComponent::showViewMenu()
{
    juce::PopupMenu menu;
    menu.addItem (1, tr ("Arrangement"), true, currentView() == MainView::Arrangement);
    menu.addItem (2, tr ("Session"), true, currentView() == MainView::Session);
    menu.addSeparator();
    menu.addItem (3, tr ("Mixer"), true, editor_ == EditorView::Mixer);
    menu.addItem (4, tr ("Steps"), true, editor_ == EditorView::Steps);
    menu.addItem (5, tr ("Piano"), true, editor_ == EditorView::Piano);
    menu.addSeparator();
    menu.addItem (6, tr ("Zoom Timeline In"));
    menu.addItem (7, tr ("Zoom Timeline Out"));
    menu.addItem (8, tr ("Reset Timeline Zoom"));
    menu.addItem (9, tr ("Follow Playhead"), true,
                  arrangementView_ != nullptr && arrangementView_->followPlayhead());
    menu.addItem (10, tr ("Note Preview in Clips"), true,
                  arrangementView_ == nullptr || arrangementView_->notePreviewInClips());
    menu.addItem (11, tr ("Track Pitch Ruler"), true,
                  arrangementView_ == nullptr || arrangementView_->trackPitchRuler());
    menu.addItem (12, tr ("Master Effects..."));
    menu.addItem (13, tr ("Automation..."));
    menu.addItem (14, tr ("Automation Write"), true, automationWrite_);
    menu.addItem (15, tr ("Automation Lanes..."));
    menu.addItem (16, currentLanguage() == Language::Chinese ? "Language: 中文"
                                                             : "Language: English");
    menu.addSeparator();
    menu.addItem (17, tr ("Preferences..."));

    juce::PopupMenu scaleMenu;
    const float scaleValues[] = { 1.0f, 1.25f, 1.5f, 2.0f };
    const auto currentScale = juce::Desktop::getInstance().getGlobalScaleFactor();

    for (int index = 0; index < 4; ++index)
        scaleMenu.addItem (100 + index,
                           juce::String (juce::roundToInt (scaleValues[index] * 100.0f)) + "%",
                           true, std::abs (currentScale - scaleValues[index]) < 0.01f);

    menu.addSubMenu (tr ("UI Scale"), scaleMenu);

    menu.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (&viewMenuButton_),
                        [this] (int result)
                        {
                            if (result == 1) arrangementButton_.triggerClick();
                            else if (result == 2) sessionButton_.triggerClick();
                            else if (result == 3) mixerButton_.triggerClick();
                            else if (result == 4) stepsButton_.triggerClick();
                            else if (result == 5) pianoButton_.triggerClick();
                            else if (result == 6 && arrangementView_ != nullptr) arrangementView_->zoomIn();
                            else if (result == 7 && arrangementView_ != nullptr) arrangementView_->zoomOut();
                            else if (result == 8 && arrangementView_ != nullptr) arrangementView_->resetZoom();
                            else if (result == 9 && arrangementView_ != nullptr) arrangementView_->setFollowPlayhead (! arrangementView_->followPlayhead());
                            else if (result == 10 && arrangementView_ != nullptr) arrangementView_->setNotePreviewInClips (! arrangementView_->notePreviewInClips());
                            else if (result == 11 && arrangementView_ != nullptr) arrangementView_->setTrackPitchRuler (! arrangementView_->trackPitchRuler());
                            else if (result == 12 && effectPanel_ != nullptr) effectPanel_->showMaster();
                            else if (result == 13) showAutomationDialog();
                            else if (result == 14) automationWrite_ = ! automationWrite_;
                            else if (result == 15) showAutomationLaneEditor();
                            else if (result == 16)
                            {
                                setLanguage (currentLanguage() == Language::Chinese
                                                 ? Language::English
                                                 : Language::Chinese);

                                if (projectSession_ != nullptr)
                                    projectSession_->setLanguage (
                                        currentLanguage() == Language::Chinese ? "zh" : "en");

                                applyLanguage();
                            }
                            else if (result == 17) showPreferencesDialog();
                            else if (result >= 100 && result <= 103)
                            {
                                const float scale = result == 100 ? 1.0f
                                                  : result == 101 ? 1.25f
                                                  : result == 102 ? 1.5f : 2.0f;
                                juce::Desktop::getInstance().setGlobalScaleFactor (scale);

                                if (projectSession_ != nullptr)
                                    projectSession_->setUiScale (scale);
                            }
                        });
}

void MainComponent::showRecordMenu()
{
    const auto recording = runtime_ != nullptr && runtime_->isRecording();
    const auto punching = runtime_ != nullptr && runtime_->isPunchEnabled();
    const auto monitoring = runtime_ != nullptr && runtime_->isInputMonitoring();

    juce::PopupMenu menu;
    menu.addItem (1, recording ? "Stop Recording" : "Start Recording", true, recording);
    menu.addItem (2, tr ("Punch In/Out"), true, punching);
    menu.addItem (3, tr ("Punch Range..."));
    menu.addSeparator();
    menu.addItem (4, tr ("Input Monitor"), true, monitoring);
    menu.addItem (5, tr ("Input Gain..."));
    menu.addItem (6, tr ("Record Arm..."));
    menu.addItem (7, tr ("Takes..."));
    menu.addSeparator();
    menu.addItem (8, tr ("Click Only While Recording"), true,
                  runtime_ != nullptr && runtime_->metronomeRecordingOnly());

    juce::PopupMenu outputs;
    outputs.addItem (100, "Default Output", true,
                     runtime_ != nullptr && runtime_->isMetronomeOutputDefault());

    const auto devices = runtime_ != nullptr ? runtime_->metronomeOutputDevices()
                                             : std::vector<juce::String>();

    for (int index = 0; index < static_cast<int> (devices.size()); ++index)
        outputs.addItem (101 + index, devices[static_cast<std::size_t> (index)], true,
                         runtime_ != nullptr && ! runtime_->isMetronomeOutputDefault()
                             && runtime_->metronomeOutputDevice().equalsIgnoreCase (
                                    devices[static_cast<std::size_t> (index)]));

    menu.addSubMenu (tr ("Metronome Output"), outputs);

    menu.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (&recordMenuButton_),
                        [this, devices] (int result)
                        {
                            if (result == 1) recordButton_.triggerClick();
                            else if (result == 2) punchButton_.triggerClick();
                            else if (result == 3) punchRangeButton_.triggerClick();
                            else if (result == 4) monitorButton_.triggerClick();
                            else if (result == 5) gainButton_.triggerClick();
                            else if (result == 6) armButton_.triggerClick();
                            else if (result == 7) takesButton_.triggerClick();
                            else if (result == 8 && runtime_ != nullptr)
                            {
                                runtime_->setMetronomeRecordingOnly (! runtime_->metronomeRecordingOnly());
                                markProjectDirty();
                            }
                            else if (result == 100 && runtime_ != nullptr)
                            {
                                runtime_->setMetronomeOutputDevice ({});
                                markProjectDirty();
                            }
                            else if (result >= 101 && runtime_ != nullptr
                                     && result - 101 < static_cast<int> (devices.size()))
                            {
                                runtime_->setMetronomeOutputDevice (
                                    devices[static_cast<std::size_t> (result - 101)]);
                                markProjectDirty();
                            }
                        });
}

void MainComponent::showInstrumentMenu()
{
    juce::PopupMenu menu;
    menu.addItem (1, tr ("Instrument (SF2/SFZ)..."));
    menu.addItem (2, tr ("Browse Presets..."));
    menu.addItem (3, tr ("Catalog..."));
    menu.addItem (4, tr ("Articulation Map..."));
    menu.addItem (7, tr ("Synth (4OSC)..."));
    menu.addSeparator();
    menu.addItem (5, tr ("Load VST3..."));
    menu.addItem (6, tr ("Plugins / Effects..."));

    menu.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (&instrumentMenuButton_),
                        [this] (int result)
                        {
                            if (result == 1) instrumentButton_.triggerClick();
                            else if (result == 2) browseButton_.triggerClick();
                            else if (result == 3) catalogButton_.triggerClick();
                            else if (result == 4) mappingButton_.triggerClick();
                            else if (result == 7) showSynthDialog();
                            else if (result == 5) vst3Button_.triggerClick();
                            else if (result == 6) pluginsButton_.triggerClick();
                        });
}

void MainComponent::applySynthProgram (int trackIndex, int program)
{
    if (runtime_ == nullptr)
        return;

    const auto& presets = synthPresets();

    if (presets.empty())
        return;

    const auto& preset = presets[static_cast<std::size_t> (
        program % static_cast<int> (presets.size()))];

    for (const auto& [paramId, value] : preset.parameters)
        runtime_->setTrackSynthParameter (trackIndex, paramId, value);

    markProjectDirty();
}

void MainComponent::showSynthDialog()
{
    if (runtime_ == nullptr)
        return;

    const auto trackNames = runtime_->trackNames();

    if (trackNames.empty())
    {
        juce::AlertWindow::showMessageBoxAsync (juce::MessageBoxIconType::InfoIcon,
                                                tr ("4OSC Synth"), tr ("No tracks available."));
        return;
    }

    juce::StringArray trackItems;

    for (int index = 0; index < static_cast<int> (trackNames.size()); ++index)
        trackItems.add (trackNames[static_cast<std::size_t> (index)]);

    juce::StringArray emptyPresets;
    std::vector<int> filteredPresets;

    juce::AlertWindow dialog (tr ("4OSC Synth"),
                              tr ("Choose a track and a preset. Parameters can be edited after applying."),
                              juce::MessageBoxIconType::NoIcon);
    dialog.addComboBox ("track", trackItems, tr ("Track"));
    dialog.addTextEditor ("search", "", tr ("Search"));
    dialog.addComboBox ("preset", emptyPresets, tr ("Preset"));
    dialog.addButton (tr ("Apply"), 1, juce::KeyPress (juce::KeyPress::returnKey));
    dialog.addButton (tr ("Apply & Edit"), 2);
    dialog.addButton (tr ("Reset to Init"), 3);
    dialog.addButton (tr ("Cancel"), 0, juce::KeyPress (juce::KeyPress::escapeKey));

    const auto rebuildPresets = [&dialog, &filteredPresets] (const juce::String& filter)
    {
        auto* presetBox = dialog.getComboBoxComponent ("preset");

        if (presetBox == nullptr)
            return;

        presetBox->clear (juce::dontSendNotification);
        filteredPresets.clear();

        const auto& presets = synthPresets();

        for (int index = 0; index < static_cast<int> (presets.size()); ++index)
        {
            if (filter.isNotEmpty()
                && ! presets[static_cast<std::size_t> (index)].name.containsIgnoreCase (filter))
                continue;

            filteredPresets.push_back (index);
            presetBox->addItem (presets[static_cast<std::size_t> (index)].name,
                                static_cast<int> (filteredPresets.size()));
        }

        if (presetBox->getNumItems() > 0)
            presetBox->setSelectedItemIndex (0, juce::dontSendNotification);
    };

    rebuildPresets ({});

    if (auto* search = dialog.getTextEditor ("search"))
        search->onTextChange = [&dialog, &rebuildPresets]
        {
            rebuildPresets (dialog.getTextEditorContents ("search"));
        };

    if (auto* trackBox = dialog.getComboBoxComponent ("track"))
        trackBox->setSelectedItemIndex (juce::jlimit (0, trackItems.size() - 1, pianoTrack_),
                                        juce::dontSendNotification);

    const auto result = dialog.runModalLoop();

    auto* trackBox = dialog.getComboBoxComponent ("track");
    auto* presetBox = dialog.getComboBoxComponent ("preset");
    const auto trackIndex = trackBox != nullptr ? trackBox->getSelectedItemIndex() : 0;
    const auto presetListIndex = presetBox != nullptr ? presetBox->getSelectedItemIndex() : -1;

    if (trackIndex < 0 || trackIndex >= static_cast<int> (trackNames.size()))
        return;

    if (result == 3)
    {
        juce::String error;

        if (runtime_->setTrackSynth (trackIndex, {}, error))
        {
            markProjectDirty();
            refreshPianoTrackBox();
            arrangementView_->repaint();
            sessionView_->repaint();
        }

        return;
    }

    if (result != 1 && result != 2)
        return;

    if (presetListIndex < 0
        || presetListIndex >= static_cast<int> (filteredPresets.size()))
        return;

    const auto& presets = synthPresets();
    const auto& preset = presets[static_cast<std::size_t> (
        filteredPresets[static_cast<std::size_t> (presetListIndex)])];

    juce::String error;

    if (! runtime_->setTrackSynth (trackIndex, {}, error))
    {
        showProjectError (error);
        return;
    }

    for (const auto& [paramId, value] : preset.parameters)
        runtime_->setTrackSynthParameter (trackIndex, paramId, value);

    markProjectDirty();
    refreshPianoTrackBox();
    arrangementView_->repaint();
    sessionView_->repaint();

    if (result == 2)
    {
        juce::PropertyPanel parameterPanel;
        juce::Array<juce::PropertyComponent*> rows;

        for (const auto& parameter : runtime_->trackSynthParameters (trackIndex))
        {
            rows.add (new SynthParamRow (parameter, [this, trackIndex,
                                                    paramId = parameter.id,
                                                    minValue = parameter.minValue,
                                                    maxValue = parameter.maxValue] (float value)
            {
                if (runtime_ != nullptr)
                {
                    runtime_->setTrackSynthParameter (trackIndex, paramId, value);
                    writeAutomationPoint (AutomationTarget::SynthParameter, trackIndex,
                                          -1, paramId, value, minValue, maxValue);
                    markProjectDirty();
                }
            }));
        }

        parameterPanel.addProperties (rows);
        parameterPanel.setSize (420, 520);

        juce::AlertWindow parameterDialog (tr ("4OSC Parameters"),
                                           tr ("Adjust the synthesizer parameters."),
                                           juce::MessageBoxIconType::NoIcon);
        parameterDialog.addCustomComponent (&parameterPanel);
        parameterDialog.addButton (tr ("Close"), 0,
                                   juce::KeyPress (juce::KeyPress::escapeKey));
        parameterDialog.runModalLoop();
    }
}

void MainComponent::toggleGroupCollapse (const juce::String& group)
{
    if (group.isEmpty())
        return;

    auto groups = arrangementView_->collapsedGroups();

    if (groups.contains (group))
        groups.removeString (group);
    else
        groups.addIfNotAlreadyThere (group);

    arrangementView_->setCollapsedGroups (groups);
    markProjectDirty();
    arrangementView_->repaint();
    sessionView_->repaint();
    mixerView_->repaint();
}

void MainComponent::showBatchTrackDialog()
{
    const auto selected = arrangementView_->selectedTrackIndices();

    if (selected.empty())
    {
        juce::AlertWindow::showMessageBoxAsync (juce::MessageBoxIconType::InfoIcon,
                                                tr ("Batch Tracks"),
                                                tr ("Select tracks first with Ctrl/Shift + click."));
        return;
    }

    juce::AlertWindow dialog (
        tr ("Batch Tracks"),
        juce::String (static_cast<int> (selected.size())) + tr (" track(s) selected"),
        juce::MessageBoxIconType::NoIcon);
    dialog.addTextEditor ("group", "", tr ("Group name (empty = clear)"));
    dialog.addTextEditor ("colour", "", tr ("Colour (#RRGGBB or #AARRGGBB)"));
    dialog.addButton (tr ("Set Group"), 1, juce::KeyPress (juce::KeyPress::returnKey));
    dialog.addButton (tr ("Set Colour"), 2);
    dialog.addButton (tr ("Delete Selected"), 3);
    dialog.addButton (tr ("Close"), 0, juce::KeyPress (juce::KeyPress::escapeKey));

    const auto result = dialog.runModalLoop();

    if (result == 3)
    {
        auto indices = selected;
        std::sort (indices.begin(), indices.end(), [] (int a, int b) { return a > b; });

        for (const auto index : indices)
        {
            if (index < 0 || index >= static_cast<int> (arrangement_.tracks().size()))
                continue;

            const auto id = arrangement_.tracks()[static_cast<std::size_t> (index)].id;
            arrangement_.removeTrack (id);
            mixer_.removeChannel (id);

            if (runtime_ != nullptr)
                runtime_->removeTrack (index);

            if (index < session_.numTracks())
                session_.removeTrack (index);

            if (index < static_cast<int> (trackPianoRolls_.size()))
                trackPianoRolls_.erase (trackPianoRolls_.begin() + index);

            automation_.removeTrack (index);
        }

        refreshPianoTrackBox();
        materializeArrangementPlayback();
        markProjectDirty();
        arrangementView_->repaint();
        mixerView_->repaint();
        sessionView_->repaint();
        return;
    }

    if (result != 1 && result != 2)
        return;

    const auto group = dialog.getTextEditorContents ("group").trim();
    const auto colour = dialog.getTextEditorContents ("colour").trim();
    bool changed = false;

    for (const auto index : selected)
    {
        if (index < 0 || index >= static_cast<int> (arrangement_.tracks().size()))
            continue;

        const auto id = arrangement_.tracks()[static_cast<std::size_t> (index)].id;

        if (result == 1)
        {
            arrangement_.setTrackGroup (id, group);
            mixer_.setChannelGroup (id, group);
            changed = true;
        }
        else if (result == 2)
        {
            if (arrangement_.setTrackColour (id, colour))
            {
                mixer_.setChannelColour (id, colour);
                changed = true;
            }
        }
    }

    if (! changed)
    {
        if (result == 2)
            showProjectError (tr ("Invalid colour. Use #RRGGBB or #AARRGGBB."));

        return;
    }

    markProjectDirty();
    arrangementView_->repaint();
    mixerView_->repaint();
    sessionView_->repaint();
}

void MainComponent::showTrackMenu()
{
    juce::PopupMenu menu;
    menu.addItem (1, tr ("Add Track"));
    menu.addItem (2, tr ("Remove Last Track"));
    menu.addSeparator();
    menu.addItem (3, tr ("Add Scene"));
    menu.addItem (4, tr ("Remove Scene"));
    menu.addSeparator();
    menu.addItem (5, tr ("Rename / Reorder / Group / Delete: double-click a track name"),
                  false, false);
    menu.addItem (6, tr ("Batch Edit Selected Tracks..."));

    menu.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (&trackMenuButton_),
                        [this] (int result)
                        {
                            if (result == 1) addTrackButton_.triggerClick();
                            else if (result == 2) removeTrackButton_.triggerClick();
                            else if (result == 3) addSceneButton_.triggerClick();
                            else if (result == 4) removeSceneButton_.triggerClick();
                            else if (result == 6) showBatchTrackDialog();
                        });
}

void MainComponent::openDocumentationFile (const juce::String& fileName)
{
    const auto file = findDocumentationFile (fileName);

    if (! file.existsAsFile())
    {
        showProjectError (tr ("Help file not found:\n") + fileName
                          + tr ("\n\nSearched:\n")
                          + documentationSearchPaths (fileName).joinIntoString ("\n"));
        return;
    }

    if (! file.startAsProcess())
        showProjectError (tr ("Could not open help file:\n") + file.getFullPathName());
}

void MainComponent::showPreferencesDialog()
{
    PluginSettings settings;

    const juce::StringArray languageOptions { "English", "中文" };
    const juce::StringArray scaleOptions { "100%", "125%", "150%", "200%" };
    const float scaleValues[] = { 1.0f, 1.25f, 1.5f, 2.0f };
    const juce::StringArray autosaveOptions { "15 s", "30 s", "60 s", "2 min", tr ("Off") };
    const int autosaveValues[] = { 15, 30, 60, 120, 0 };
    const auto currentScale = juce::Desktop::getInstance().getGlobalScaleFactor();

    juce::String info = runtime_ != nullptr ? runtime_->audioDeviceSummary()
                                            : tr ("No audio engine");

    if (runtime_ != nullptr && runtime_->soundFontPath().isNotEmpty())
        info += "\n" + tr ("Soundfonts: ")
                + juce::File (runtime_->soundFontPath()).getParentDirectory().getFullPathName();

    juce::String folderText;

    for (const auto& directory : settings.directories())
        folderText += (folderText.isEmpty() ? juce::String() : juce::String ("; "))
                      + directory.getFullPathName();

    juce::AlertWindow dialog (tr ("Preferences"), info, juce::MessageBoxIconType::NoIcon);
    dialog.addComboBox ("language", languageOptions, tr ("Language"));
    dialog.addComboBox ("scale", scaleOptions, tr ("UI Scale"));
    dialog.addComboBox ("autoScan", { tr ("On"), tr ("Off") }, tr ("Scan VST3 on startup"));
    dialog.addComboBox ("autosave", autosaveOptions, tr ("Autosave interval"));
    dialog.addTextEditor ("folders", folderText, tr ("VST3 search folders (separated by ;)"));
    dialog.addButton (tr ("Apply"), 1, juce::KeyPress (juce::KeyPress::returnKey));
    dialog.addButton (tr ("Add VST3 Folder..."), 2);
    dialog.addButton (tr ("Open Soundfont Folder"), 3);
    dialog.addButton (tr ("Audio Device..."), 4);
    dialog.addButton (tr ("Cancel"), 0, juce::KeyPress (juce::KeyPress::escapeKey));

    if (auto* languageBox = dialog.getComboBoxComponent ("language"))
        languageBox->setSelectedItemIndex (currentLanguage() == Language::Chinese ? 1 : 0,
                                           juce::dontSendNotification);

    if (auto* scaleBox = dialog.getComboBoxComponent ("scale"))
    {
        int selected = 0;

        for (int index = 0; index < 4; ++index)
            if (std::abs (currentScale - scaleValues[index]) < 0.01f)
                selected = index;

        scaleBox->setSelectedItemIndex (selected, juce::dontSendNotification);
    }

    if (auto* autoScanBox = dialog.getComboBoxComponent ("autoScan"))
        autoScanBox->setSelectedItemIndex (settings.autoScanOnStartup() ? 0 : 1,
                                           juce::dontSendNotification);

    if (auto* autosaveBox = dialog.getComboBoxComponent ("autosave"))
    {
        const auto current = projectSession_ != nullptr ? projectSession_->autosaveSeconds() : 30;
        int selected = 1;

        for (int index = 0; index < 5; ++index)
            if (autosaveValues[index] == current)
                selected = index;

        autosaveBox->setSelectedItemIndex (selected, juce::dontSendNotification);
    }

    const auto result = dialog.runModalLoop();

    if (result == 0)
        return;

    if (result == 4)
    {
        if (auto* deviceManager = runtime_ != nullptr ? runtime_->audioDeviceManager() : nullptr)
        {
            juce::DialogWindow::LaunchOptions options;
            options.content.setOwned (new juce::AudioDeviceSelectorComponent (
                *deviceManager, 0, 2, 0, 2, true, false, true, false));
            options.content->setSize (520, 360);
            options.dialogTitle = tr ("Audio Device");
            options.dialogBackgroundColour = Theme::background();
            options.escapeKeyTriggersCloseButton = true;
            options.useNativeTitleBar = true;
            options.resizable = true;
            options.componentToCentreAround = this;
            options.launchAsync();
        }

        return;
    }

    if (result == 2)
    {
        juce::FileChooser chooser (tr ("Add a VST3 search folder"),
                                   juce::File::getSpecialLocation (juce::File::userDocumentsDirectory),
                                   {}, true, true);

        if (chooser.browseForDirectory())
        {
            settings.addDirectory (chooser.getResult());
            juce::String error;

            if (! settings.save (error))
                showProjectError (error);

            PluginScanner::clearCache();
        }

        showPreferencesDialog();
        return;
    }

    if (result == 3)
    {
        if (runtime_ != nullptr && runtime_->soundFontPath().isNotEmpty())
        {
            const auto directory = juce::File (runtime_->soundFontPath()).getParentDirectory();

            if (directory.isDirectory())
                directory.revealToUser();
        }

        showPreferencesDialog();
        return;
    }

    auto* languageBox = dialog.getComboBoxComponent ("language");
    const auto chinese = languageBox != nullptr && languageBox->getSelectedItemIndex() == 1;

    if (chinese != (currentLanguage() == Language::Chinese))
    {
        setLanguage (chinese ? Language::Chinese : Language::English);

        if (projectSession_ != nullptr)
            projectSession_->setLanguage (chinese ? "zh" : "en");

        applyLanguage();
    }

    auto* scaleBox = dialog.getComboBoxComponent ("scale");
    const auto scaleIndex = scaleBox != nullptr ? scaleBox->getSelectedItemIndex() : -1;

    if (scaleIndex >= 0 && scaleIndex < 4)
    {
        const auto scale = scaleValues[scaleIndex];
        juce::Desktop::getInstance().setGlobalScaleFactor (scale);

        if (projectSession_ != nullptr)
            projectSession_->setUiScale (scale);
    }

    if (auto* autosaveBox = dialog.getComboBoxComponent ("autosave"))
    {
        const auto index = juce::jlimit (0, 4, autosaveBox->getSelectedItemIndex());

        if (projectSession_ != nullptr)
            projectSession_->setAutosaveSeconds (autosaveValues[index]);
    }

    std::vector<juce::File> directories;

    for (const auto& token : juce::StringArray::fromTokens (
             dialog.getTextEditorContents ("folders"), ";", ""))
        if (token.trim().isNotEmpty())
            directories.push_back (juce::File (token.trim()));

    settings.setDirectories (std::move (directories));

    if (auto* autoScanBox = dialog.getComboBoxComponent ("autoScan"))
        settings.setAutoScanOnStartup (autoScanBox->getSelectedItemIndex() == 0);

    juce::String error;

    if (! settings.save (error))
        showProjectError (error);
    else
        setStatusMessage (tr ("Preferences saved"));

    PluginScanner::clearCache();
}

void MainComponent::importAudioClip()
{
    if (runtime_ == nullptr)
        return;

    if (arrangement_.tracks().empty())
    {
        showProjectError (tr ("Add a track before importing an audio clip."));
        return;
    }

    juce::FileChooser chooser ("Import audio clip", juce::File(),
                               "*.wav;*.aif;*.aiff;*.flac");
    if (! chooser.browseForFileToOpen())
        return;

    const auto file = chooser.getResult();
    juce::AudioFormatManager formats;
    formats.registerBasicFormats();
    std::unique_ptr<juce::AudioFormatReader> reader (formats.createReaderFor (file));

    if (reader == nullptr)
    {
        showProjectError ("Could not read the selected audio file.");
        return;
    }

    const auto seconds = static_cast<double> (reader->lengthInSamples)
                       / juce::jmax (1.0, reader->sampleRate);
    const auto beats = seconds * runtime_->tempoBpm() / 60.0;
    const auto trackIndex = juce::jlimit (
        0, static_cast<int> (arrangement_.tracks().size()) - 1, pianoTrack_);

    ArrangementClip clip;
    clip.id = "audio-" + juce::Uuid().toString();
    clip.trackId = arrangement_.tracks()[static_cast<std::size_t> (trackIndex)].id;
    clip.startBeat = juce::jmax (0.0, runtime_->positionBeats());
    clip.lengthBeats = juce::jmax (0.25, beats);
    juce::String audioPath = file.getFullPathName();

    if (projectSession_ != nullptr && projectSession_->currentFile().existsAsFile())
    {
        const auto audioDir = projectSession_->currentFile().getParentDirectory()
                                  .getChildFile ("Assets").getChildFile ("Audio");

        if (audioDir.createDirectory())
        {
            auto destination = audioDir.getChildFile (file.getFileName());

            if (destination.existsAsFile())
                destination = audioDir.getChildFile (
                    file.getFileNameWithoutExtension() + "-"
                    + juce::Uuid().toString().substring (0, 8) + file.getFileExtension());

            if (file.copyFileTo (destination))
                audioPath = destination.getFullPathName();
        }
    }

    clip.audioFile = audioPath;

    juce::String error;

    if (! arrangement_.addClip (clip, error))
    {
        showProjectError (error);
        return;
    }

    materializeArrangementPlayback();
    markProjectDirty();
    arrangementView_->repaint();
    sessionView_->repaint();
}

void MainComponent::relinkMissingAudioAssets()
{
    std::vector<const ArrangementClip*> missing;

    for (const auto& clip : arrangement_.clips())
        if (clip.audioFile.isNotEmpty() && ! juce::File (clip.audioFile).existsAsFile())
            missing.push_back (&clip);

    if (missing.empty())
    {
        juce::AlertWindow::showMessageBoxAsync (juce::MessageBoxIconType::InfoIcon,
                                                "Project Assets",
                                                "No missing audio assets.");
        return;
    }

    const auto startDirectory = projectSession_ != nullptr
                                    && projectSession_->currentFile().existsAsFile()
                                    ? projectSession_->currentFile().getParentDirectory()
                                    : juce::File();
    int relinked = 0;

    for (const auto* clip : missing)
    {
        const auto expected = juce::File (clip->audioFile);
        const auto extension = expected.getFileExtension();
        juce::FileChooser chooser ("Locate " + expected.getFileName(), startDirectory,
                                   extension.isNotEmpty() ? "*" + extension
                                                          : juce::String ("*.*"));

        if (! chooser.browseForFileToOpen())
            continue;

        if (arrangement_.setClipAudioFile (clip->id, chooser.getResult().getFullPathName()))
            ++relinked;
    }

    if (relinked > 0)
    {
        materializeArrangementPlayback();
        markProjectDirty();
        arrangementView_->repaint();
        sessionView_->repaint();
    }

    juce::AlertWindow::showMessageBoxAsync (
        juce::MessageBoxIconType::InfoIcon, "Project Assets",
        juce::String (relinked) + " of " + juce::String (static_cast<int> (missing.size()))
            + " missing audio file(s) relinked.");
}

void MainComponent::captureSessionRecordings()
{
    if (runtime_ == nullptr)
        return;

    auto tracks = runtime_->armedTracks();

    if (tracks.empty())
        for (int track = 0; track < static_cast<int> (arrangement_.tracks().size()); ++track)
            tracks.push_back (track);

    const auto requiredTracks = static_cast<int> (arrangement_.tracks().size());

    if (session_.numTracks() < requiredTracks)
        session_.resize (session_.numScenes(), requiredTracks);

    bool changed = false;

    for (const auto track : tracks)
    {
        double lengthBeats = 0.0;
        const auto notes = runtime_->lastRecordedMidiNotes (track, lengthBeats);

        if (notes.empty())
            continue;

        std::vector<ClipLauncher::MidiNote> sessionNotes;
        sessionNotes.reserve (notes.size());

        for (const auto& note : notes)
            sessionNotes.push_back ({ note.pitch, note.startBeat, note.lengthBeats,
                                      note.velocity });

        if (sessionNotes.empty())
            continue;

        int scene = -1;

        for (int candidate = 0; candidate < session_.numScenes(); ++candidate)
            if (! session_.hasClip (candidate, track))
            {
                scene = candidate;
                break;
            }

        if (scene < 0)
        {
            session_.resize (session_.numScenes() + 1, session_.numTracks());
            scene = session_.numScenes() - 1;
        }

        session_.setClip (scene, track,
                          "Rec " + juce::String (scene + 1) + "-"
                              + juce::String (track + 1));
        session_.setClipNotes (scene, track, sessionNotes);
        changed = true;
    }

    if (changed)
    {
        runtime_->syncLauncher (session_);
        markProjectDirty();
        sessionView_->repaint();
    }
}

void MainComponent::showAutomationDialog()
{
    if (runtime_ == nullptr)
        return;

    juce::StringArray targets { tr ("Track Volume"), tr ("Track Pan"), tr ("Effect Parameter"),
                                tr ("Synth Parameter") };
    juce::AlertWindow dialog (tr ("Automation"),
                              tr ("Add an automation point or remove a lane. Reopen to add more points."),
                              juce::MessageBoxIconType::NoIcon);
    dialog.addComboBox ("target", targets, tr ("Target"));
    dialog.addTextEditor ("track", juce::String (juce::jmax (0, pianoTrack_)), tr ("Track index"));
    dialog.addTextEditor ("effect", "0", tr ("Effect index"));
    dialog.addTextEditor ("param", "", tr ("Param id"));
    dialog.addTextEditor ("beat", juce::String (runtime_->positionBeats(), 3), tr ("Beat"));
    dialog.addTextEditor ("value", "0", tr ("Value"));
    dialog.addButton (tr ("Add Point"), 1, juce::KeyPress (juce::KeyPress::returnKey));
    dialog.addButton (tr ("Remove Lane"), 2);
    dialog.addButton ("Close", 0, juce::KeyPress (juce::KeyPress::escapeKey));

    const auto result = dialog.runModalLoop();

    if (result != 1 && result != 2)
        return;

    const auto* targetBox = dialog.getComboBoxComponent ("target");
    const auto targetIndex = targetBox != nullptr ? targetBox->getSelectedItemIndex() : 0;
    const auto target = static_cast<AutomationTarget> (juce::jlimit (0, 3, targetIndex));
    const auto track = dialog.getTextEditorContents ("track").getIntValue();
    const auto effect = dialog.getTextEditorContents ("effect").getIntValue();
    const auto param = dialog.getTextEditorContents ("param").trim();
    const auto beat = dialog.getTextEditorContents ("beat").getDoubleValue();
    const auto value = static_cast<float> (dialog.getTextEditorContents ("value").getDoubleValue());

    juce::String laneId;

    switch (target)
    {
        case AutomationTarget::TrackVolume: laneId = "trackVolume:" + juce::String (track); break;
        case AutomationTarget::TrackPan: laneId = "trackPan:" + juce::String (track); break;
        case AutomationTarget::EffectParameter:
            laneId = "effect:" + juce::String (track) + ":" + juce::String (effect) + ":"
                   + param;
            break;
        case AutomationTarget::SynthParameter:
            laneId = "synth:" + juce::String (track) + ":" + param;
            break;
    }

    if (result == 2)
    {
        automation_.removeLane (laneId);
        markProjectDirty();
        return;
    }

    if (track < 0 || track >= static_cast<int> (arrangement_.tracks().size()))
    {
        showProjectError (tr ("Invalid track index."));
        return;
    }

    if ((target == AutomationTarget::EffectParameter
         || target == AutomationTarget::SynthParameter) && param.isEmpty())
    {
        showProjectError (tr ("Param id is required for effect/synth automation."));
        return;
    }

    if (automation_.findLane (laneId) == nullptr)
    {
        AutomationLane lane;
        lane.id = laneId;
        lane.target = target;
        lane.trackIndex = track;
        lane.effectIndex = effect;
        lane.paramId = param;
        automation_.addLane (lane);
    }

    if (! automation_.addPoint (laneId, beat, value))
    {
        showProjectError (tr ("Could not add the automation point."));
        return;
    }

    markProjectDirty();
    applyAutomationAtBeat (runtime_->positionBeats());
    arrangementView_->repaint();
    mixerView_->repaint();
}

void MainComponent::showAutomationLaneEditor()
{
    if (automation_.lanes().empty())
    {
        juce::AlertWindow::showMessageBoxAsync (juce::MessageBoxIconType::InfoIcon,
                                                tr ("Automation"),
                                                "No automation lanes yet. Use View -> Automation... first.");
        return;
    }

    juce::StringArray items;

    for (const auto& lane : automation_.lanes())
        items.add (lane.id + "  (" + automationTargetName (lane.target) + ")");

    juce::AlertWindow dialog (tr ("Automation Lanes"), tr ("Edit or delete an automation lane"),
                              juce::MessageBoxIconType::NoIcon);
    dialog.addComboBox ("lane", items, tr ("Lane"));
    dialog.addButton (tr ("Edit"), 1, juce::KeyPress (juce::KeyPress::returnKey));
    dialog.addButton (tr ("Delete"), 2);
    dialog.addButton (tr ("Close"), 0, juce::KeyPress (juce::KeyPress::escapeKey));

    const auto result = dialog.runModalLoop();

    if (result == 0)
        return;

    const auto* laneBox = dialog.getComboBoxComponent ("lane");
    const auto index = laneBox != nullptr ? laneBox->getSelectedItemIndex() : -1;

    if (index < 0 || index >= static_cast<int> (automation_.lanes().size()))
        return;

    const auto laneId = automation_.lanes()[static_cast<std::size_t> (index)].id;

    if (result == 2)
    {
        automation_.removeLane (laneId);
        markProjectDirty();
        return;
    }

    AutomationLaneEditor editor (automation_, laneId, [this]
    {
        markProjectDirty();
        applyAutomationAtBeat (runtime_ != nullptr ? runtime_->positionBeats() : 0.0);
        arrangementView_->repaint();
        mixerView_->repaint();
    });
    editor.setSize (560, 280);

    juce::AlertWindow editorDialog (
        tr ("Edit Automation"),
        tr ("Click to add a point, drag vertically to change value, right-click to delete."),
        juce::MessageBoxIconType::NoIcon);
    editorDialog.addCustomComponent (&editor);
    editorDialog.addButton (tr ("Close"), 0, juce::KeyPress (juce::KeyPress::escapeKey));
    editorDialog.runModalLoop();

    markProjectDirty();
    applyAutomationAtBeat (runtime_ != nullptr ? runtime_->positionBeats() : 0.0);
    arrangementView_->repaint();
    mixerView_->repaint();
}

void MainComponent::showHelpMenu()
{
    juce::PopupMenu menu;
    menu.addItem (1, tr ("Quick Start (Beginner Guide)  -  F1"));
    menu.addItem (2, tr ("User Guide (Chinese / English)"));
    menu.addItem (6, tr ("Available Sounds..."));
    menu.addItem (7, tr ("Installed Sounds..."));
    menu.addItem (3, tr ("Open Docs Folder..."));
    menu.addSeparator();
    menu.addItem (4, tr ("Open Log Folder..."));
    menu.addItem (5, tr ("About PRW..."));

    menu.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (&helpMenuButton_),
                        [this] (int result)
                        {
                            if (result == 1)
                                openDocumentationFile ("USER_GUIDE_BEGINNER.md");
                            else if (result == 2)
                                openDocumentationFile ("USER_GUIDE.md");
                            else if (result == 6)
                                openDocumentationFile ("AVAILABLE_SOUNDS.md");
                            else if (result == 7)
                                openDocumentationFile ("INSTALLED_SOUNDS.md");
                            else if (result == 3)
                            {
                                const auto guide = findDocumentationFile ("USER_GUIDE.md");
                                const auto docs = guide.existsAsFile()
                                                      ? guide.getParentDirectory()
                                                      : findDocumentationFile ("USER_GUIDE_BEGINNER.md")
                                                            .getParentDirectory();

                                if (docs.isDirectory())
                                    docs.revealToUser();
                                else
                                    showProjectError ("Docs folder not found.");
                            }
                            else if (result == 4)
                            {
                                const auto logFolder = juce::File::getSpecialLocation (
                                                           juce::File::userApplicationDataDirectory)
                                                           .getChildFile ("PRW");

                                if (! logFolder.isDirectory())
                                    logFolder.createDirectory();

                                if (logFolder.isDirectory())
                                    logFolder.revealToUser();
                                else
                                    showProjectError (tr ("Could not open log folder."));
                            }
                            else if (result == 5)
                            {
                                juce::AlertWindow::showMessageBoxAsync (
                                    juce::MessageBoxIconType::InfoIcon, tr ("About PRW"),
                                    tr ("PRW 0.5.1 - Private Rhythm Workstation\n"
                                        "AGPL-3.0-or-later\n"
                                        "JUCE 8 + Tracktion Engine 3.2.0\n\n"
                                        "F1 opens the beginner guide.\n"
                                        "Help menu: guides, docs/log folders and About."));
                            }
                        });
}

ProjectData MainComponent::makeDefaultProject() const
{
    ProjectData project;
    project.name = "Untitled";

    const char* ids[] = { "drums", "bass", "keys", "strings" };
    const char* names[] = { "Drums", "Bass", "Keys", "Strings" };
    const char* groups[] = { "Rhythm", "Rhythm", "Harmony", "Harmony" };

    for (int index = 0; index < 4; ++index)
    {
        project.arrangement.addTrack (ids[index], names[index], groups[index]);
        project.mixer.addChannel (ids[index], names[index], groups[index]);
    }

    const auto soundFont = runtime_ != nullptr ? runtime_->soundFontPath() : juce::String();
    const int defaultBanks[] = { 128, 0, 0, 0 };
    const int defaultPresets[] = { 0, 33, 4, 48 };

    for (int index = 0; index < 4; ++index)
    {
        ProjectTrackState state;
        state.path = soundFont;
        state.bank = defaultBanks[index];
        state.preset = defaultPresets[index];
        project.trackStates.push_back (state);
    }

    return project;
}

ProjectData MainComponent::captureProject() const
{
    ProjectData project;
    project.name = projectSession_ != nullptr ? projectSession_->projectName()
                                              : juce::String ("Untitled");
    project.sampleRate = 48000.0;
    project.tempoBpm = runtime_ != nullptr ? runtime_->tempoBpm() : 120.0;

    if (runtime_ != nullptr)
    {
        project.timeSigNumerator = runtime_->timeSignatureNumerator();
        project.timeSigDenominator = runtime_->timeSignatureDenominator();
        project.metronomeVolume = runtime_->metronomeVolume();
        project.metronomeEmphasis = runtime_->metronomeEmphasis();
        project.metronomeRecordingOnly = runtime_->metronomeRecordingOnly();
        project.metronomeOutputDevice = runtime_->isMetronomeOutputDefault()
                                            ? juce::String()
                                            : runtime_->metronomeOutputDevice();
    }

    project.arrangement = arrangement_;
    project.collapsedGroups = arrangementView_->collapsedGroups();
    project.sections = sections_;
    project.mixer = mixer_;
    project.automation = automation_;
    project.session = session_;
    project.steps = steps_.pattern();

    auto pianoRolls = trackPianoRolls_;

    if (pianoTrack_ >= 0 && pianoTrack_ < static_cast<int> (pianoRolls.size()))
        pianoRolls[static_cast<std::size_t> (pianoTrack_)] = pianoRoll_;

    project.pianoRoll = pianoRoll_;
    project.trackPianoRolls = std::move (pianoRolls);

    if (runtime_ != nullptr)
    {
        const auto instruments = runtime_->trackInstruments();

        for (int track = 0; track < static_cast<int> (instruments.size()); ++track)
        {
            ProjectTrackState state;
            state.sourceType = instruments[static_cast<std::size_t> (track)].sourceType;
            state.path = instruments[static_cast<std::size_t> (track)].path;
            state.bank = instruments[static_cast<std::size_t> (track)].bank;
            state.preset = instruments[static_cast<std::size_t> (track)].preset;
            state.stateXml = instruments[static_cast<std::size_t> (track)].stateXml;

            if (state.sourceType.equalsIgnoreCase ("4osc"))
                state.stateXml = runtime_->trackSynthState (track);
            state.articulation = runtime_->trackArticulation (track);
            state.velocityLayerStrength = runtime_->velocityLayerStrengthForTrack (track);

            for (const auto articulation : { Articulation::Sustain, Articulation::Legato,
                                             Articulation::Staccato, Articulation::Pizzicato,
                                             Articulation::Tremolo })
            {
                const auto key = runtime_->keySwitchForTrack (track, articulation);

                if (key >= 0)
                    state.mapper.keySwitches().set (articulation, key);
            }

            state.mapper.velocityLayers().setBoundaries (
                runtime_->velocityLayerBoundariesForTrack (track));
            project.trackStates.push_back (state);

            for (const auto& plugin : runtime_->externalPlugins (track))
            {
                if (plugin.descriptionXml.isEmpty())
                    continue;

                ProjectPluginState pluginState;
                pluginState.track = track;
                pluginState.descriptionXml = plugin.descriptionXml;
                pluginState.stateXml = plugin.stateXml;
                pluginState.bypassed = plugin.bypassed;
                project.externalPlugins.push_back (pluginState);
            }
        }
    }

    return project;
}

void MainComponent::applyProject (const ProjectData& project)
{
    arrangement_ = project.arrangement;
    arrangementView_->setCollapsedGroups (project.collapsedGroups);
    sections_ = project.sections;
    mixer_ = project.mixer;
    automation_ = project.automation;
    session_ = project.session;
    steps_.setPattern (project.steps);

    if (! project.trackPianoRolls.empty())
    {
        trackPianoRolls_ = project.trackPianoRolls;
    }
    else
    {
        trackPianoRolls_.clear();
        trackPianoRolls_.push_back (project.pianoRoll);
    }

    if (trackPianoRolls_.empty())
        trackPianoRolls_.push_back (PianoRollModel{});

    pianoTrack_ = juce::jlimit (0, static_cast<int> (trackPianoRolls_.size()) - 1, pianoTrack_);
    pianoRoll_ = trackPianoRolls_[static_cast<std::size_t> (pianoTrack_)];
    refreshPianoTrackBox();

    if (runtime_ != nullptr)
    {
        runtime_->stop();
        runtime_->setTempoBpm (project.tempoBpm);
        tempoSlider_.setValue (project.tempoBpm, juce::dontSendNotification);
        runtime_->setTimeSignature (project.timeSigNumerator, project.timeSigDenominator);
        syncTimeSignatureControl (runtime_->timeSignatureNumerator(),
                                  runtime_->timeSignatureDenominator());
        runtime_->setMetronomeVolume (project.metronomeVolume);
        metronomeVolumeSlider_.setValue (runtime_->metronomeVolume(),
                                         juce::dontSendNotification);
        runtime_->setMetronomeEmphasis (project.metronomeEmphasis);
        metronomeEmphasisButton_.setToggleState (runtime_->metronomeEmphasis(),
                                                 juce::dontSendNotification);
        runtime_->setMetronomeRecordingOnly (project.metronomeRecordingOnly);
        runtime_->setMetronomeOutputDevice (project.metronomeOutputDevice);
        runtime_->syncLauncher (session_);
        refreshPianoTrackBox();

        for (int track = 0; track < static_cast<int> (project.trackStates.size()); ++track)
        {
            const auto& state = project.trackStates[static_cast<std::size_t> (track)];

            if (state.sourceType.equalsIgnoreCase ("4osc"))
            {
                juce::String error;
                runtime_->setTrackSynth (track, state.stateXml, error);
            }
            else if (state.path.isNotEmpty())
            {
                juce::String error;
                runtime_->setTrackInstrument (track, state.sourceType, state.path,
                                              state.bank, state.preset, error);
            }

            for (const auto articulation : { Articulation::Sustain, Articulation::Legato,
                                             Articulation::Staccato, Articulation::Pizzicato,
                                             Articulation::Tremolo })
            {
                if (const auto key = state.mapper.keySwitchFor (articulation))
                    runtime_->setKeySwitchForTrack (track, articulation, *key);
            }

            runtime_->setVelocityLayerBoundariesForTrack (
                track, state.mapper.velocityLayers().boundaries());
            runtime_->setVelocityLayerStrengthForTrack (track, state.velocityLayerStrength);
            runtime_->setTrackArticulation (track, state.articulation);
        }

        const auto trackCount = static_cast<int> (runtime_->trackInstruments().size());

        for (int track = 0; track < trackCount; ++track)
            while (runtime_->externalPluginCount (track) > 0)
                runtime_->removeExternalPlugin (track, 0);

        for (const auto& plugin : project.externalPlugins)
        {
            const auto xml = juce::XmlDocument::parse (plugin.descriptionXml);

            if (xml == nullptr)
                continue;

            juce::PluginDescription description;

            if (! description.loadFromXml (*xml))
                continue;

            juce::String error;

            if (! runtime_->addExternalPlugin (plugin.track, description, error))
                continue;

            const auto pluginIndex =
                static_cast<int> (runtime_->externalPlugins (plugin.track).size()) - 1;

            if (pluginIndex < 0)
                continue;

            if (plugin.stateXml.isNotEmpty())
            {
                juce::String stateError;
                runtime_->setExternalPluginState (plugin.track, pluginIndex,
                                                 plugin.stateXml, stateError);
            }

            if (plugin.bypassed)
                runtime_->setExternalPluginBypass (plugin.track, pluginIndex, true);
        }

        runtime_->applyMixer (mixer_);
        runtime_->setPattern (steps_.pattern());
        materializeArrangementPlayback();
    }

    if (arrangementView_ != nullptr)
        arrangementView_->repaint();

    if (sessionView_ != nullptr)
        sessionView_->repaint();

    if (mixerView_ != nullptr)
        mixerView_->repaint();

    if (stepView_ != nullptr)
        stepView_->repaint();

    if (pianoView_ != nullptr)
        pianoView_->repaint();

    refreshVelocityLayers();
    updateProjectLabel();
}

void MainComponent::markProjectDirty()
{
    if (projectSession_ != nullptr)
    {
        projectSession_->markDirty();
        updateProjectLabel();
    }

    if (! restoringHistory_)
        history_.commit (captureProject());
}

bool MainComponent::undoProject()
{
    ProjectData snapshot;

    if (! history_.undo (snapshot))
        return false;

    restoringHistory_ = true;
    applyProject (snapshot);
    restoringHistory_ = false;

    if (projectSession_ != nullptr)
        projectSession_->markDirty();

    updateProjectLabel();
    return true;
}

bool MainComponent::redoProject()
{
    ProjectData snapshot;

    if (! history_.redo (snapshot))
        return false;

    restoringHistory_ = true;
    applyProject (snapshot);
    restoringHistory_ = false;

    if (projectSession_ != nullptr)
        projectSession_->markDirty();

    updateProjectLabel();
    return true;
}

void MainComponent::resetProjectHistory()
{
    history_.reset();
    history_.commit (captureProject());
}

void MainComponent::applyLanguage()
{
    newButton_.setButtonText (tr ("New"));
    openButton_.setButtonText (tr ("Open"));
    saveButton_.setButtonText (tr ("Save"));
    saveAsButton_.setButtonText (tr ("Save As"));
    recoverButton_.setButtonText (tr ("Recover"));
    fileMenuButton_.setButtonText (tr ("File"));
    viewMenuButton_.setButtonText (tr ("View"));
    recordMenuButton_.setButtonText (tr ("Recording"));
    instrumentMenuButton_.setButtonText (tr ("Instruments"));
    trackMenuButton_.setButtonText (tr ("Tracks"));
    helpMenuButton_.setButtonText (tr ("Help"));
    playButton_.setButtonText (tr ("Play"));
    recordButton_.setButtonText (tr ("Record"));
    metronomeButton_.setButtonText (tr ("Click"));
    metronomeEmphasisButton_.setButtonText (tr ("Emph"));
    punchButton_.setButtonText (tr ("Punch"));
    punchRangeButton_.setButtonText (tr ("Punch Range"));
    monitorButton_.setButtonText (tr ("Monitor"));
    gainButton_.setButtonText (tr ("Gain"));
    takesButton_.setButtonText (tr ("Takes"));
    armButton_.setButtonText (tr ("Arm"));
    instrumentButton_.setButtonText (tr ("Inst"));
    browseButton_.setButtonText (tr ("Browse"));
    mappingButton_.setButtonText (tr ("Map"));
    catalogButton_.setButtonText (tr ("Catalog"));
    pluginsButton_.setButtonText (tr ("FX"));
    midiButton_.setButtonText (tr ("MIDI"));
    examplesButton_.setButtonText (tr ("Examples"));
    addTrackButton_.setButtonText (tr ("+ Track"));
    removeTrackButton_.setButtonText (tr ("- Track"));
    addSceneButton_.setButtonText (tr ("+ Scene"));
    removeSceneButton_.setButtonText (tr ("- Scene"));
    arrangementButton_.setButtonText (tr ("Arrangement"));
    sessionButton_.setButtonText (tr ("Session"));
    mixerButton_.setButtonText (tr ("Mixer"));
    stepsButton_.setButtonText (tr ("Steps"));
    pianoButton_.setButtonText (tr ("Piano"));
    exportButton_.setButtonText (tr ("Export"));
    updateProjectLabel();

    if (runtime_ != nullptr)
        setStatusMessage (tr (runtime_->status()));
    else
        setStatusMessage (tr ("No audio engine"));

    repaint();
}

void MainComponent::updateProjectLabel()
{
    const auto name = projectSession_ != nullptr ? projectSession_->projectName()
                                                 : juce::String (tr ("Untitled"));
    const auto dirty = projectSession_ != nullptr && projectSession_->isDirty();
    auto text = tr ("Project: ") + name + (dirty ? " *" : "");

    if (crashedSession_)
        text += tr ("  [recovery available]");

    projectLabel_.setText (text, juce::dontSendNotification);
}

void MainComponent::setStatusMessage (const juce::String& message)
{
    statusLabel_.setText (message, juce::dontSendNotification);
}

void MainComponent::refreshRecentProjects()
{
    recentBox_.clear (juce::dontSendNotification);
    recentPaths_.clear();

    if (projectSession_ == nullptr)
        return;

    const auto recent = projectSession_->recentFiles();

    if (recent.isEmpty())
    {
        recentBox_.addItem ("Recent: none", 1);
        recentBox_.setSelectedId (1, juce::dontSendNotification);
        return;
    }

    for (int index = 0; index < recent.size(); ++index)
    {
        const juce::File file (recent[index]);
        recentPaths_.add (recent[index]);
        recentBox_.addItem (file.getFileName(), index + 1);
    }

    recentBox_.setSelectedId (1, juce::dontSendNotification);
}

bool MainComponent::confirmDiscardChanges()
{
    if (projectSession_ == nullptr || ! projectSession_->isDirty())
        return true;

    juce::AlertWindow window (tr ("Unsaved project"),
                              tr ("This project has unsaved changes."),
                              juce::MessageBoxIconType::QuestionIcon);
    window.addButton (tr ("Save"), 1);
    window.addButton (tr ("Discard"), 2);
    window.addButton (tr ("Cancel"), 0);

    const auto result = window.runModalLoop();

    if (result == 0)
        return false;

    if (result == 1)
    {
        juce::String error;

        if (! saveProject (error))
        {
            showProjectError (error);
            return false;
        }
    }

    return true;
}

void MainComponent::showProjectError (const juce::String& message)
{
    if (message.isEmpty())
        return;

    AppLog::write ("Error: " + message);
    setStatusMessage (tr ("Error: ") + message);

    juce::AlertWindow::showMessageBoxAsync (juce::MessageBoxIconType::WarningIcon,
                                            tr ("Project"), message);
}

void MainComponent::newProject()
{
    if (! confirmDiscardChanges())
        return;

    applyProject (makeDefaultProject());

    if (projectSession_ != nullptr)
        projectSession_->reset();

    crashedSession_ = false;
    resetProjectHistory();
    updateProjectLabel();
}

bool MainComponent::openProjectFile (const juce::File& file, juce::String& error)
{
    if (projectSession_ == nullptr)
    {
        error = "Project session is unavailable.";
        return false;
    }

    if (! confirmDiscardChanges())
        return false;

    ProjectData project;

    if (! projectSession_->open (file, project, error))
        return false;

    applyProject (project);
    crashedSession_ = false;
    resetProjectHistory();
    refreshRecentProjects();
    updateProjectLabel();
    AppLog::write ("Project opened: " + file.getFullPathName());
    return true;
}

bool MainComponent::saveProjectFile (const juce::File& file, juce::String& error)
{
    if (projectSession_ == nullptr)
    {
        error = "Project session is unavailable.";
        return false;
    }

    if (! projectSession_->save (captureProject(), file, error))
        return false;

    crashedSession_ = false;
    refreshRecentProjects();
    updateProjectLabel();
    AppLog::write ("Project saved: " + file.getFullPathName());
    return true;
}

bool MainComponent::saveProject (juce::String& error)
{
    if (projectSession_ == nullptr)
    {
        error = "Project session is unavailable.";
        return false;
    }

    if (! projectSession_->currentFile().existsAsFile())
        return saveProjectAs();

    return saveProjectFile (projectSession_->currentFile(), error);
}

bool MainComponent::canClose()
{
    return confirmDiscardChanges();
}

bool MainComponent::saveProjectAs()
{
    if (projectSession_ == nullptr)
        return false;

    const auto defaultFile = juce::File::getSpecialLocation (juce::File::userDocumentsDirectory)
                                 .getChildFile (projectSession_->projectName() + ".prw.json");
    juce::FileChooser chooser ("Save PRW project", defaultFile, "*.prw.json");

    if (! chooser.browseForFileToSave (true))
        return false;

    juce::String error;

    if (! saveProjectFile (chooser.getResult(), error))
    {
        showProjectError (error);
        return false;
    }

    return true;
}

bool MainComponent::importMidiFile (const juce::File& file, const juce::String& name,
                                    juce::String& error)
{
    const auto imported = MidiImporter::parse (file, error);

    if (! imported.has_value())
        return false;

    ProjectData project;
    project.name = name.isNotEmpty() ? name : file.getFileNameWithoutExtension();
    project.tempoBpm = imported->tempoBpm;
    const auto soundFont = runtime_ != nullptr ? runtime_->soundFontPath() : juce::String();
    const auto trackCount = static_cast<int> (imported->tracks.size());
    project.session.resize (8, juce::jmax (4, trackCount));

    for (int index = 0; index < trackCount; ++index)
    {
        const auto& midiTrack = imported->tracks[static_cast<std::size_t> (index)];
        const auto id = "midi-" + juce::String (index);
        const auto trackName = midiTrack.name.isNotEmpty()
                                   ? midiTrack.name
                                   : "MIDI " + juce::String (index + 1);

        project.arrangement.addTrack (id, trackName);
        project.mixer.addChannel (id, trackName);

        ProjectTrackState state;
        state.sourceType = "fluidsynth";
        state.path = soundFont;
        state.bank = midiTrack.isDrum ? 128 : 0;
        state.preset = midiTrack.isDrum ? 0 : juce::jlimit (0, 127, midiTrack.program);
        project.trackStates.push_back (state);

        PianoRollModel piano;
        double lastBeat = 0.0;

        for (const auto& note : midiTrack.notes)
        {
            piano.addNote (note.pitch, note.startBeat, note.lengthBeats, note.velocity);
            lastBeat = juce::jmax (lastBeat, note.startBeat + note.lengthBeats);
        }

        project.trackPianoRolls.push_back (piano);

        ArrangementClip clip;
        clip.id = "midi-clip-" + juce::String (index);
        clip.trackId = id;
        clip.startBeat = 0.0;
        clip.lengthBeats = juce::jmax (4.0, std::ceil (lastBeat));
        project.arrangement.addClip (clip, error);
    }

    applyProject (project);
    pianoTrackBox_.setSelectedId (1, juce::dontSendNotification);
    switchPianoTrack (0);

    if (projectSession_ != nullptr)
    {
        projectSession_->setProjectName (project.name);
        projectSession_->markDirty();
    }

    resetProjectHistory();
    updateProjectLabel();
    AppLog::write ("MIDI imported: " + file.getFullPathName());
    return true;
}

void MainComponent::loadExampleFile (const juce::String& fileName, const juce::String& title)
{
    const auto directory = findExamplesDirectory();

    if (! directory.isDirectory())
    {
        showProjectError ("Examples folder not found. Searched:\n"
                          + exampleSearchPaths().joinIntoString ("\n")
                          + "\n\nRebuild/reinstall PRW or copy the examples folder next to PRW.exe.");
        return;
    }

    const auto file = directory.getChildFile (fileName);

    if (! file.existsAsFile())
    {
        showProjectError ("Example MIDI missing:\n" + file.getFullPathName()
                          + "\n\nSearched in:\n" + directory.getFullPathName());
        return;
    }

    juce::String error;

    if (! importMidiFile (file, title, error))
        showProjectError (error);
}

void MainComponent::showExamplesDialog()
{
    const auto directory = findExamplesDirectory();

    if (! directory.isDirectory())
    {
        showProjectError ("Examples folder not found. Reinstall PRW or copy the examples folder "
                          "next to PRW.exe.");
        return;
    }

    const juce::StringArray names { "Winter - Vivaldi (Mvt. I, complete)",
                                    "Ruslan and Lyudmila - Glinka (Overture, complete)" };
    const juce::StringArray files { "winter.mid", "ruslan.mid" };

    juce::AlertWindow dialog (tr ("Examples"), tr ("Load a bundled arrangement"),
                              juce::MessageBoxIconType::NoIcon);
    dialog.addComboBox ("example", names, tr ("Example"));
    dialog.addButton (tr ("Load"), 1, juce::KeyPress (juce::KeyPress::returnKey));
    dialog.addButton (tr ("Cancel"), 0, juce::KeyPress (juce::KeyPress::escapeKey));

    if (dialog.runModalLoop() != 1)
        return;

    auto* combo = dialog.getComboBoxComponent ("example");
    const auto index = combo != nullptr ? combo->getSelectedItemIndex() : -1;

    if (index < 0 || index >= files.size())
        return;

    loadExampleFile (files[index], names[index]);
}

void MainComponent::setView (MainView view)
{
    view_.setView (view);
    arrangementView_->setVisible (view == MainView::Arrangement);
    sessionView_->setVisible (view == MainView::Session);

    if (runtime_ == nullptr)
        return;

    if (view == MainView::Arrangement)
    {
        materializeArrangementPlayback();
    }
    else
    {
        for (int track = 0; track < static_cast<int> (arrangement_.tracks().size()); ++track)
            runtime_->setTrackArrangementClips (track, {});
    }
}

MainView MainComponent::currentView() const
{
    return view_.current();
}

void MainComponent::setEditorView (EditorView view)
{
    editor_ = view;
    mixerView_->setVisible (view == EditorView::Mixer);
    stepView_->setVisible (view == EditorView::Steps);
    pianoView_->setVisible (view == EditorView::Piano);
    pianoTrackBox_.setVisible (view == EditorView::Piano);
    effectPanel_->setVisible (view == EditorView::Mixer && effectPanel_->isOpen());
    resized();
}

EditorView MainComponent::currentEditorView() const
{
    return editor_;
}

ArrangementModel& MainComponent::arrangement()
{
    return arrangement_;
}

ClipLauncher& MainComponent::session()
{
    return session_;
}

MixerModel& MainComponent::mixer()
{
    return mixer_;
}

void MainComponent::writeAutomationPoint (AutomationTarget target, int trackIndex,
                                          int effectIndex, const juce::String& paramId,
                                          float value, float minValue, float maxValue)
{
    if (! automationWrite_ || runtime_ == nullptr)
        return;

    juce::String laneId;

    switch (target)
    {
        case AutomationTarget::TrackVolume:
            laneId = "trackVolume:" + juce::String (trackIndex);
            break;
        case AutomationTarget::TrackPan:
            laneId = "trackPan:" + juce::String (trackIndex);
            break;
        case AutomationTarget::EffectParameter:
            laneId = "effect:" + juce::String (trackIndex) + ":" + juce::String (effectIndex)
                   + ":" + paramId;
            break;
        case AutomationTarget::SynthParameter:
            laneId = "synth:" + juce::String (trackIndex) + ":" + paramId;
            break;
        case AutomationTarget::AuxEffectParameter:
            laneId = "auxEffect:" + juce::String (trackIndex) + ":" + juce::String (effectIndex)
                   + ":" + paramId;
            break;
        case AutomationTarget::MasterEffectParameter:
            laneId = "masterEffect:" + juce::String (effectIndex) + ":" + paramId;
            break;
    }

    if (automation_.findLane (laneId) == nullptr)
    {
        AutomationLane lane;
        lane.id = laneId;
        lane.target = target;
        lane.trackIndex = trackIndex;
        lane.effectIndex = effectIndex;
        lane.paramId = paramId;
        lane.minValue = minValue;
        lane.maxValue = maxValue;
        automation_.addLane (lane);
    }

    automation_.addPoint (laneId, runtime_->positionBeats(), value);
    markProjectDirty();
}

void MainComponent::applyAutomationAtBeat (double beat)
{
    if (automation_.lanes().empty() || runtime_ == nullptr)
        return;

    bool mixerChanged = false;

    for (const auto& lane : automation_.lanes())
    {
        if (lane.target == AutomationTarget::MasterEffectParameter)
        {
            const auto fallback = mixer_.getMasterEffectParameter (lane.effectIndex,
                                                                    lane.paramId);
            const auto value = automation_.valueAt (lane.id, beat, fallback);

            if (mixer_.setMasterEffectParameter (lane.effectIndex, lane.paramId, value))
                mixerChanged = true;

            continue;
        }

        if (lane.target == AutomationTarget::AuxEffectParameter)
        {
            const auto fallback = mixer_.getAuxReturnEffectParameter (
                lane.trackIndex, lane.effectIndex, lane.paramId);
            const auto value = automation_.valueAt (lane.id, beat, fallback);

            if (mixer_.setAuxReturnEffectParameter (lane.trackIndex, lane.effectIndex,
                                                    lane.paramId, value))
                mixerChanged = true;

            continue;
        }

        if (lane.trackIndex < 0
            || lane.trackIndex >= static_cast<int> (arrangement_.tracks().size()))
            continue;

        const auto& track = arrangement_.tracks()[static_cast<std::size_t> (lane.trackIndex)];
        const auto* channel = mixer_.findChannel (track.id);
        float fallback = 0.0f;

        switch (lane.target)
        {
            case AutomationTarget::TrackVolume:
                fallback = channel != nullptr ? channel->volumeDb : 0.0f;
                break;
            case AutomationTarget::TrackPan:
                fallback = channel != nullptr ? channel->pan : 0.0f;
                break;
            case AutomationTarget::EffectParameter:
                fallback = mixer_.getEffectParameter (track.id, lane.effectIndex, lane.paramId);
                break;
            case AutomationTarget::SynthParameter:
                fallback = 0.0f;
                break;
            case AutomationTarget::AuxEffectParameter:
            case AutomationTarget::MasterEffectParameter:
                break;
        }

        const auto value = automation_.valueAt (lane.id, beat, fallback);

        switch (lane.target)
        {
            case AutomationTarget::TrackVolume:
                if (channel != nullptr)
                {
                    mixer_.setVolumeDb (track.id, value);
                    mixerChanged = true;
                }
                break;
            case AutomationTarget::TrackPan:
                if (channel != nullptr)
                {
                    mixer_.setPan (track.id, value);
                    mixerChanged = true;
                }
                break;
            case AutomationTarget::EffectParameter:
                if (mixer_.setEffectParameter (track.id, lane.effectIndex, lane.paramId, value))
                    mixerChanged = true;
                break;
            case AutomationTarget::SynthParameter:
                runtime_->setTrackSynthParameter (lane.trackIndex, lane.paramId, value);
                break;
            case AutomationTarget::AuxEffectParameter:
            case AutomationTarget::MasterEffectParameter:
                break;
        }
    }

    if (mixerChanged)
        runtime_->applyMixer (mixer_);
}

void MainComponent::timerCallback()
{
    if (runtime_ == nullptr)
        return;

    std::vector<float> levels;
    runtime_->readLevels (levels);
    const auto& channels = mixer_.channels();

    for (std::size_t i = 0; i < levels.size() && i < channels.size(); ++i)
        mixer_.setPeak (channels[i].id, levels[i], levels[i]);

    mixerView_->repaint();

    const auto playing = runtime_->isPlaying();

    if (lastTransportPlaying_ && ! playing)
        runtime_->allNotesOff();

    lastTransportPlaying_ = playing;

    const auto beat = runtime_->positionBeats();
    const auto seconds = runtime_->positionSeconds();
    const auto numerator = runtime_->timeSignatureNumerator();
    const auto denominator = runtime_->timeSignatureDenominator();
    const auto beatsPerBar = static_cast<double> (numerator) * 4.0 / static_cast<double> (denominator);
    const auto bar = static_cast<int> (std::floor (beat / beatsPerBar)) + 1;
    const auto beatInBar = (beat - std::floor (beat / beatsPerBar) * beatsPerBar)
                               * static_cast<double> (denominator) / 4.0 + 1.0;
    transportLabel_.setText (
        juce::String::formatted (tr ("Bar %d | Beat %.2f | %02d:%05.2f | %.0f BPM").toRawUTF8(),
                                 bar, beatInBar,
                                 static_cast<int> (seconds) / 60,
                                 std::fmod (seconds, 60.0),
                                 runtime_->tempoBpm()),
        juce::dontSendNotification);
    arrangementView_->setPlayheadBeat (beat);

    if (runtime_->isPlaying())
        applyAutomationAtBeat (beat);

    if (runtime_->isPlaying() && arrangementView_->followPlayhead())
        arrangementView_->ensurePlayheadVisible (beat);

    if (projectSession_ != nullptr && projectSession_->isDirty())
    {
        const auto intervalTicks = projectSession_->autosaveSeconds() * 20;

        if (intervalTicks > 0 && ++autosaveTicks_ >= intervalTicks)
        {
            autosaveTicks_ = 0;
            juce::String error;

            if (projectSession_->autosave (captureProject(), error))
            {
                AppLog::write ("Autosave completed");
                recoverButton_.setEnabled (projectSession_->hasRecoverableSnapshot());
            }
        }
    }
    else
    {
        autosaveTicks_ = 0;
    }
}

bool MainComponent::keyPressed (const juce::KeyPress& key)
{
    if (key.getKeyCode() == juce::KeyPress::F1Key)
    {
        openDocumentationFile ("USER_GUIDE_BEGINNER.md");
        return true;
    }

    if (key == juce::KeyPress::escapeKey && currentView() == MainView::Session)
    {
        setView (MainView::Arrangement);
        return true;
    }

    if (key.getKeyCode() == juce::KeyPress::spaceKey)
    {
        if (runtime_ != nullptr)
        {
            if (runtime_->isPlaying())
            {
                runtime_->stop();
                playButton_.setButtonText (tr ("Play"));
                recordButton_.setButtonText (tr ("Record"));
            }
            else
            {
                runtime_->play();
                playButton_.setButtonText (tr ("Stop"));
            }
        }

        return true;
    }

    const auto modifiers = key.getModifiers();

    if (! modifiers.isCommandDown())
        return false;

    const auto character = juce::CharacterFunctions::toLowerCase (key.getTextCharacter());

    if (character == 's')
    {
        if (modifiers.isShiftDown())
        {
            saveProjectAs();
        }
        else
        {
            juce::String error;

            if (! saveProject (error))
                showProjectError (error);
        }

        return true;
    }

    if (character == 'n')
    {
        newProject();
        return true;
    }

    if (character == 'o')
    {
        openButton_.triggerClick();
        return true;
    }

    if (character == 'c')
    {
        if (arrangement_.copySelectedClips())
            return true;
    }

    if (character == 'v')
    {
        const auto prefix = "paste-" + juce::Uuid().toString().substring (0, 8);

        if (arrangement_.pasteClips (prefix))
        {
            arrangementView_->repaint();
            return true;
        }
    }

    if (character == 'z' && modifiers.isAltDown())
    {
        const auto redoing = modifiers.isShiftDown();
        bool handled = false;

        if (currentEditorView() == EditorView::Piano)
            handled = redoing ? pianoRoll_.redo() : pianoRoll_.undo();
        else if (currentEditorView() == EditorView::Steps)
            handled = redoing ? steps_.redo() : steps_.undo();

        if (handled)
        {
            stepView_->repaint();
            pianoView_->repaint();
        }

        return true;
    }

    if (character == 'z')
    {
        if (modifiers.isShiftDown())
            redoProject();
        else
            undoProject();

        return true;
    }

    if (character == 'y')
    {
        redoProject();
        return true;
    }

    return false;
}

void MainComponent::syncTimeSignatureControl (int numerator, int denominator)
{
    const auto id = numerator * 100 + denominator;
    const auto text = juce::String (numerator) + "/" + juce::String (denominator);

    if (timeSigBox_.indexOfItemId (id) < 0)
        timeSigBox_.addItem (text, id);

    timeSigBox_.setSelectedId (id, juce::dontSendNotification);

    if (arrangementView_ != nullptr && numerator > 0 && denominator > 0)
        arrangementView_->setBeatsPerBar (static_cast<double> (numerator) * 4.0
                                          / static_cast<double> (denominator));
}

void MainComponent::resized()
{
    auto area = getLocalBounds();
    auto menuBar = area.removeFromTop (28);
    fileMenuButton_.setBounds (menuBar.removeFromLeft (54).reduced (2));
    viewMenuButton_.setBounds (menuBar.removeFromLeft (60).reduced (2));
    instrumentMenuButton_.setBounds (menuBar.removeFromLeft (96).reduced (2));
    recordMenuButton_.setBounds (menuBar.removeFromLeft (86).reduced (2));
    trackMenuButton_.setBounds (menuBar.removeFromLeft (70).reduced (2));
    helpMenuButton_.setBounds (menuBar.removeFromLeft (54).reduced (2));
    menuBar.removeFromLeft (8);
    recentBox_.setBounds (menuBar.removeFromLeft (180).reduced (2));
    transportLabel_.setBounds (menuBar.removeFromRight (250).reduced (2));
    projectLabel_.setBounds (menuBar);

    auto top = area.removeFromTop (32);
    playButton_.setBounds (top.removeFromLeft (64).reduced (2));
    top.removeFromLeft (6);
    recordButton_.setBounds (top.removeFromLeft (84).reduced (2));
    top.removeFromLeft (10);
    tempoSlider_.setBounds (top.removeFromLeft (116).reduced (2));
    top.removeFromLeft (4);
    timeSigBox_.setBounds (top.removeFromLeft (64).reduced (2));
    top.removeFromLeft (4);
    metronomeButton_.setBounds (top.removeFromLeft (54).reduced (2));
    metronomeVolumeSlider_.setBounds (top.removeFromLeft (108).reduced (2));
    metronomeEmphasisButton_.setBounds (top.removeFromLeft (54).reduced (2));
    top.removeFromLeft (10);
    countInBox_.setBounds (top.removeFromLeft (118).reduced (2));
    top.removeFromLeft (6);
    inputBox_.setBounds (top.removeFromLeft (128).reduced (2));

    auto statusBar = area.removeFromBottom (22);
    statusLabel_.setBounds (statusBar.reduced (6, 0));

    auto editorArea = area.removeFromBottom (juce::jmin (200, area.getHeight() / 2));

    if (effectPanel_ != nullptr && effectPanel_->isOpen() && editor_ == EditorView::Mixer)
        effectPanel_->setBounds (editorArea.removeFromRight (juce::jmin (280, editorArea.getWidth() / 2)));

    arrangementView_->setBounds (area);
    sessionView_->setBounds (area);
    mixerView_->setBounds (editorArea);
    stepView_->setBounds (editorArea);

    auto pianoArea = editorArea;

    if (editor_ == EditorView::Piano)
    {
        auto pianoBar = pianoArea.removeFromTop (26);
        pianoTrackBox_.setBounds (pianoBar.removeFromLeft (220).reduced (2));
    }

    pianoView_->setBounds (pianoArea);
}

} // namespace prw
