// SPDX-License-Identifier: AGPL-3.0-or-later
#include "UI/Mixer.h"

#include "UI/Localisation.h"
#include "UI/Theme.h"

namespace prw {

namespace {

struct StripLayout {
    juce::Rectangle<int> fader;
    juce::Rectangle<int> pan;
    juce::Rectangle<int> mute;
    juce::Rectangle<int> solo;
    juce::Rectangle<int> effects;
    juce::Rectangle<int> send;
};

StripLayout layoutStrip (juce::Rectangle<int> strip)
{
    strip.removeFromTop (20);
    auto area = strip.reduced (6);
    area.removeFromRight (8);

    StripLayout layout;
    layout.fader = area.removeFromTop (juce::jmax (20, area.getHeight() * 55 / 100));
    layout.pan = area.removeFromTop (16);
    auto muteSolo = area.removeFromTop (20);
    layout.mute = muteSolo.removeFromLeft (muteSolo.getWidth() / 2).reduced (2, 0);
    layout.solo = muteSolo.reduced (2, 0);
    layout.effects = area.removeFromTop (16);
    layout.send = area.removeFromTop (16);
    return layout;
}

int stripCount (const MixerModel& model)
{
    return static_cast<int> (model.channels().size()) + MixerModel::numAuxReturns + 1;
}

} // namespace

MixerView::MixerView (MixerModel& model)
    : model_ (model)
{
    setWantsKeyboardFocus (true);
}

void MixerView::paintOverChildren (juce::Graphics& g)
{
    if (! hasKeyboardFocus (false))
        return;

    g.setColour (Theme::accent());
    g.drawRect (getLocalBounds().reduced (1), 2);
}

void MixerView::paint (juce::Graphics& g)
{
    g.fillAll (Theme::background());

    const auto& channels = model_.channels();

    if (channels.empty())
    {
        g.setColour (Theme::textDim());
        g.setFont (14.0f);
        g.drawText (tr ("No mixer channels"), getLocalBounds(), juce::Justification::centred);
        return;
    }

    const auto numStrips = stripCount (model_);
    const auto stripWidth = juce::jmax (60, getWidth() / numStrips);

    for (std::size_t index = 0; index < channels.size(); ++index)
    {
        const auto& channel = channels[index];
        auto strip = juce::Rectangle<int> (static_cast<int> (index) * stripWidth, 0,
                                           stripWidth, getHeight());

        g.setColour (Theme::panel().withAlpha (0.3f));
        g.fillRect (strip.reduced (1));

        g.setColour (Theme::trackColour (channel.colour, channel.group));
        g.fillRect (strip.getX() + 1, strip.getY() + 1, strip.getWidth() - 2, 3);

        if (channel.group.isNotEmpty())
        {
            const auto collapsed = isGroupCollapsed && isGroupCollapsed (channel.group);
            g.setColour (Theme::trackColour (channel.colour, channel.group)
                             .brighter (0.4f).withAlpha (0.9f));
            g.setFont (8.0f);
            g.drawText ((collapsed ? "[+] " : "[-] ") + channel.group,
                        strip.getX() + 2, strip.getY() + 3, strip.getWidth() - 4, 10,
                        juce::Justification::centredRight);
        }

        g.setColour (Theme::text());
        g.setFont (12.0f);
        g.drawText (channel.name, strip.removeFromTop (20).reduced (4, 0),
                    juce::Justification::centred);

        auto area = strip.reduced (6);
        auto meterArea = area.removeFromRight (8);

        auto faderArea = area.removeFromTop (juce::jmax (20, area.getHeight() * 55 / 100));
        const auto normalised = juce::jlimit (0.0f, 1.0f, (channel.volumeDb + 60.0f) / 72.0f);
        const auto faderX = faderArea.getCentreX();

        g.setColour (Theme::textDim());
        g.drawVerticalLine (faderX, static_cast<float> (faderArea.getY()),
                            static_cast<float> (faderArea.getBottom()));

        const auto knobY = static_cast<int> (faderArea.getBottom() - normalised * faderArea.getHeight());
        g.setColour (Theme::accent());
        g.fillRect (faderX - 6, knobY - 3, 12, 6);

        auto panArea = area.removeFromTop (16);
        g.setColour (Theme::textDim());
        g.drawHorizontalLine (panArea.getCentreY(), static_cast<float> (panArea.getX()),
                              static_cast<float> (panArea.getRight()));

        const auto panX = static_cast<int> (panArea.getCentreX()
                                            + channel.pan * panArea.getWidth() * 0.5f);
        g.setColour (Theme::accent());
        g.fillEllipse (static_cast<float> (panX) - 3.0f,
                       static_cast<float> (panArea.getCentreY()) - 3.0f, 6.0f, 6.0f);

        auto muteSoloArea = area.removeFromTop (20);
        auto muteArea = muteSoloArea.removeFromLeft (muteSoloArea.getWidth() / 2).reduced (2, 0);
        auto soloArea = muteSoloArea.reduced (2, 0);

        g.setColour (channel.mute ? juce::Colours::red : Theme::panel());
        g.fillRect (muteArea);
        g.setColour (Theme::text());
        g.drawText ("M", muteArea, juce::Justification::centred);

        g.setColour (channel.solo ? Theme::accent() : Theme::panel());
        g.fillRect (soloArea);
        g.setColour (Theme::text());
        g.drawText ("S", soloArea, juce::Justification::centred);

        auto effectsArea = area.removeFromTop (16);
        g.setColour (channel.effectsBypassed ? Theme::panel()
                                             : (channel.effects.size() > 0
                                                    ? Theme::accent().withAlpha (0.35f)
                                                    : Theme::panel()));
        g.fillRect (effectsArea.reduced (1, 0));
        g.setColour (Theme::text());
        g.setFont (10.0f);
        g.drawText (tr ("FX") + " " + juce::String (channel.effects.size()), effectsArea,
                    juce::Justification::centred);

        auto sendArea = area.removeFromTop (16);
        g.setColour (channel.sends[static_cast<std::size_t> (sendIndex_)] > 0.0f
                         ? Theme::accent().withAlpha (0.35f)
                         : Theme::panel());
        g.fillRect (sendArea.reduced (1, 0));
        g.setColour (Theme::text());
        g.setFont (10.0f);
        g.drawText ("S" + juce::String (sendIndex_ + 1) + " "
                        + juce::String (juce::roundToInt (
                            channel.sends[static_cast<std::size_t> (sendIndex_)] * 100.0f)) + "%",
                    sendArea, juce::Justification::centred);

        if (channel.overload)
        {
            g.setColour (juce::Colours::red);
            g.fillEllipse (static_cast<float> (meterArea.getX()),
                           static_cast<float> (meterArea.getY()), 5.0f, 5.0f);
        }

        const auto peak = juce::jlimit (0.0f, 1.0f, juce::jmax (channel.peakLeft, channel.peakRight));
        g.setColour (Theme::panel().withAlpha (0.5f));
        g.fillRect (meterArea);

        const auto hold = juce::jlimit (0.0f, 1.0f, channel.peakHold);
        const auto holdY = meterArea.getBottom() - static_cast<int> (hold * meterArea.getHeight());

        const auto meterHeight = static_cast<int> (peak * meterArea.getHeight());
        g.setColour (peak > 0.95f ? juce::Colours::red : Theme::accent());
        g.fillRect (meterArea.removeFromBottom (meterHeight));

        if (hold > 0.001f)
        {
            g.setColour (Theme::text());
            g.fillRect (meterArea.getX(), holdY, meterArea.getWidth(), 1);
        }
    }

    const auto& auxes = model_.auxReturns();

    for (int auxIndex = 0; auxIndex < MixerModel::numAuxReturns; ++auxIndex)
    {
        const auto stripIndex = static_cast<int> (channels.size()) + auxIndex;
        auto strip = juce::Rectangle<int> (stripIndex * stripWidth, 0, stripWidth, getHeight());
        const auto& aux = auxes[static_cast<std::size_t> (auxIndex)];

        g.setColour (Theme::panel().withAlpha (0.3f));
        g.fillRect (strip.reduced (1));

        g.setColour (Theme::text());
        g.setFont (12.0f);
        g.drawText (aux.name, strip.removeFromTop (20).reduced (4, 0), juce::Justification::centred);

        const auto layout = layoutStrip (juce::Rectangle<int> (stripIndex * stripWidth, 0,
                                                               stripWidth, getHeight()));
        const auto normalised = juce::jlimit (0.0f, 1.0f, (aux.volumeDb + 60.0f) / 72.0f);
        const auto faderX = layout.fader.getCentreX();

        g.setColour (Theme::textDim());
        g.drawVerticalLine (faderX, static_cast<float> (layout.fader.getY()),
                            static_cast<float> (layout.fader.getBottom()));

        const auto knobY = static_cast<int> (layout.fader.getBottom() - normalised * layout.fader.getHeight());
        g.setColour (Theme::accent());
        g.fillRect (faderX - 6, knobY - 3, 12, 6);

        g.setColour (Theme::textDim());
        g.drawHorizontalLine (layout.pan.getCentreY(), static_cast<float> (layout.pan.getX()),
                              static_cast<float> (layout.pan.getRight()));

        const auto panX = static_cast<int> (layout.pan.getCentreX()
                                            + aux.pan * layout.pan.getWidth() * 0.5f);
        g.setColour (Theme::accent());
        g.fillEllipse (static_cast<float> (panX) - 3.0f,
                       static_cast<float> (layout.pan.getCentreY()) - 3.0f, 6.0f, 6.0f);

        g.setColour (aux.mute ? juce::Colours::red : Theme::panel());
        g.fillRect (layout.mute);
        g.setColour (Theme::text());
        g.drawText ("M", layout.mute, juce::Justification::centred);

        g.setColour (aux.solo ? Theme::accent() : Theme::panel());
        g.fillRect (layout.solo);
        g.setColour (Theme::text());
        g.drawText ("S", layout.solo, juce::Justification::centred);

        g.setColour (aux.effectsBypassed ? Theme::panel()
                                         : (aux.effects.size() > 0
                                                ? Theme::accent().withAlpha (0.35f)
                                                : Theme::panel()));
        g.fillRect (layout.effects.reduced (1, 0));
        g.setColour (Theme::text());
        g.setFont (10.0f);
        g.drawText (tr ("FX") + " " + juce::String (aux.effects.size()), layout.effects,
                    juce::Justification::centred);
    }

    const auto masterIndex = numStrips - 1;
    auto masterStrip = juce::Rectangle<int> (masterIndex * stripWidth, 0, stripWidth, getHeight());
    g.setColour (Theme::panel().withAlpha (0.3f));
    g.fillRect (masterStrip.reduced (1));

    g.setColour (Theme::text());
    g.setFont (12.0f);
    g.drawText (tr ("Master"), masterStrip.removeFromTop (20).reduced (4, 0), juce::Justification::centred);

    const auto layout = layoutStrip (juce::Rectangle<int> (masterIndex * stripWidth, 0,
                                                           stripWidth, getHeight()));
    const auto normalised = juce::jlimit (0.0f, 1.0f, (model_.getMasterVolumeDb() + 60.0f) / 72.0f);
    const auto faderX = layout.fader.getCentreX();

    g.setColour (Theme::textDim());
    g.drawVerticalLine (faderX, static_cast<float> (layout.fader.getY()),
                        static_cast<float> (layout.fader.getBottom()));

    const auto knobY = static_cast<int> (layout.fader.getBottom() - normalised * layout.fader.getHeight());
    g.setColour (Theme::accent());
    g.fillRect (faderX - 6, knobY - 3, 12, 6);
}

void MixerView::applyVolume (juce::Point<int> position, const juce::Rectangle<int>& faderArea)
{
    if (activeId_.isEmpty() || faderArea.getHeight() <= 0)
        return;

    const auto normalised = juce::jlimit (0.0, 1.0,
                                          (faderArea.getBottom() - position.y)
                                              / static_cast<double> (faderArea.getHeight()));
    const auto db = static_cast<float> (normalised * 72.0 - 60.0);
    model_.setVolumeDb (activeId_, db);

    if (const auto* channel = model_.findChannel (activeId_);
        channel != nullptr && channel->group.isNotEmpty())
        model_.setGroupVolumeDb (channel->group, db);
}

void MixerView::applyPan (juce::Point<int> position, const juce::Rectangle<int>& panArea)
{
    if (activeId_.isEmpty() || panArea.getWidth() <= 0)
        return;

    const auto pan = juce::jlimit (-1.0, 1.0,
                                   (position.x - panArea.getCentreX())
                                       / (panArea.getWidth() * 0.5));
    model_.setPan (activeId_, static_cast<float> (pan));

    if (const auto* channel = model_.findChannel (activeId_);
        channel != nullptr && channel->group.isNotEmpty())
        model_.setGroupPan (channel->group, static_cast<float> (pan));
}

void MixerView::applyMasterVolume (juce::Point<int> position, const juce::Rectangle<int>& faderArea)
{
    if (faderArea.getHeight() <= 0)
        return;

    const auto normalised = juce::jlimit (0.0, 1.0,
                                          (faderArea.getBottom() - position.y)
                                              / static_cast<double> (faderArea.getHeight()));
    model_.setMasterVolumeDb (static_cast<float> (normalised * 72.0 - 60.0));
}

void MixerView::applyAuxVolume (int auxIndex, juce::Point<int> position,
                                const juce::Rectangle<int>& faderArea)
{
    if (faderArea.getHeight() <= 0)
        return;

    const auto normalised = juce::jlimit (0.0, 1.0,
                                          (faderArea.getBottom() - position.y)
                                              / static_cast<double> (faderArea.getHeight()));
    model_.setAuxReturnVolumeDb (auxIndex, static_cast<float> (normalised * 72.0 - 60.0));
}

void MixerView::applyAuxPan (int auxIndex, juce::Point<int> position,
                             const juce::Rectangle<int>& panArea)
{
    if (panArea.getWidth() <= 0)
        return;

    const auto pan = juce::jlimit (-1.0, 1.0,
                                   (position.x - panArea.getCentreX())
                                       / (panArea.getWidth() * 0.5));
    model_.setAuxReturnPan (auxIndex, static_cast<float> (pan));
}

void MixerView::mouseDown (const juce::MouseEvent& event)
{
    const auto& channels = model_.channels();

    if (channels.empty())
        return;

    const auto numStrips = stripCount (model_);
    const auto stripWidth = juce::jmax (60, getWidth() / numStrips);
    const auto index = juce::jlimit (0, numStrips - 1, event.getPosition().x / stripWidth);
    auto strip = juce::Rectangle<int> (index * stripWidth, 0, stripWidth, getHeight());
    const auto layout = layoutStrip (strip);

    const auto auxStart = static_cast<int> (channels.size());
    const auto masterIndex = auxStart + MixerModel::numAuxReturns;

    draggingVolume_ = false;
    draggingPan_ = false;
    draggingMaster_ = false;
    draggingAux_ = false;
    draggingAuxPan_ = false;

    if (index == masterIndex)
    {
        draggingMaster_ = layout.fader.contains (event.getPosition());
        activeId_.clear();
        activeIndex_ = index;

        if (draggingMaster_)
            applyMasterVolume (event.getPosition(), layout.fader);

        repaint();

        if (onChanged)
            onChanged();

        return;
    }

    if (index >= auxStart)
    {
        const auto auxIndex = index - auxStart;
        const auto& aux = model_.auxReturns()[static_cast<std::size_t> (auxIndex)];
        activeIndex_ = index;
        activeAuxIndex_ = auxIndex;

        if (layout.fader.contains (event.getPosition()))
        {
            draggingAux_ = true;
            applyAuxVolume (auxIndex, event.getPosition(), layout.fader);
        }
        else if (layout.pan.contains (event.getPosition()))
        {
            draggingAuxPan_ = true;
            applyAuxPan (auxIndex, event.getPosition(), layout.pan);
        }
        else if (layout.mute.contains (event.getPosition()))
        {
            model_.setAuxReturnMute (auxIndex, ! aux.mute);
        }
        else if (layout.solo.contains (event.getPosition()))
        {
            model_.setAuxReturnSolo (auxIndex, ! aux.solo);
        }
        else if (layout.effects.contains (event.getPosition()))
        {
            if (event.mods.isRightButtonDown())
            {
                if (onToggleAuxEffects)
                    onToggleAuxEffects (auxIndex);
            }
            else if (onSelectAuxEffects)
            {
                onSelectAuxEffects (auxIndex);
            }
            else if (onAddAuxEffect)
            {
                onAddAuxEffect (auxIndex);
            }
        }
        else
        {
            return;
        }

        repaint();

        if (onChanged)
            onChanged();

        return;
    }

    const auto& channel = channels[static_cast<std::size_t> (index)];

    if (event.getPosition().y < 20 && channel.group.isNotEmpty() && onToggleGroup)
    {
        onToggleGroup (channel.group);
        return;
    }

    activeIndex_ = index;
    activeId_ = channel.id;
    draggingVolume_ = layout.fader.contains (event.getPosition());
    draggingPan_ = layout.pan.contains (event.getPosition());

    if (draggingVolume_)
        applyVolume (event.getPosition(), layout.fader);
    else if (draggingPan_)
        applyPan (event.getPosition(), layout.pan);
    else if (layout.mute.contains (event.getPosition()))
        model_.setMute (channel.id, ! channel.mute);
    else if (layout.solo.contains (event.getPosition()))
        model_.setSolo (channel.id, ! channel.solo);
    else if (layout.effects.contains (event.getPosition()))
    {
        if (event.mods.isRightButtonDown())
        {
            if (onToggleEffects)
                onToggleEffects (index, channel.id);
        }
        else if (onSelectEffects)
        {
            onSelectEffects (index, channel.id);
        }
        else if (onAddEffect)
        {
            onAddEffect (index, channel.id);
        }
    }
    else if (layout.send.contains (event.getPosition()))
    {
        if (event.mods.isRightButtonDown())
        {
            sendIndex_ = (sendIndex_ + 1) % 4;
            repaint();
        }
        else if (onCycleSend)
        {
            onCycleSend (index, channel.id, sendIndex_);
        }
    }
    else
    {
        activeId_.clear();
        return;
    }

    repaint();

    if (onChanged)
        onChanged();
}

void MixerView::mouseDrag (const juce::MouseEvent& event)
{
    const auto& channels = model_.channels();

    if (channels.empty())
        return;

    const auto numStrips = stripCount (model_);
    const auto stripWidth = juce::jmax (60, getWidth() / numStrips);
    const auto auxStart = static_cast<int> (channels.size());
    const auto masterIndex = auxStart + MixerModel::numAuxReturns;

    if (draggingMaster_)
    {
        auto strip = juce::Rectangle<int> (masterIndex * stripWidth, 0, stripWidth, getHeight());
        applyMasterVolume (event.getPosition(), layoutStrip (strip).fader);
        repaint();

        if (onChanged)
            onChanged();

        return;
    }

    if (draggingAux_)
    {
        auto strip = juce::Rectangle<int> ((auxStart + activeAuxIndex_) * stripWidth, 0,
                                           stripWidth, getHeight());
        applyAuxVolume (activeAuxIndex_, event.getPosition(), layoutStrip (strip).fader);
        repaint();

        if (onChanged)
            onChanged();

        return;
    }

    if (draggingAuxPan_)
    {
        auto strip = juce::Rectangle<int> ((auxStart + activeAuxIndex_) * stripWidth, 0,
                                           stripWidth, getHeight());
        applyAuxPan (activeAuxIndex_, event.getPosition(), layoutStrip (strip).pan);
        repaint();

        if (onChanged)
            onChanged();

        return;
    }

    if (activeId_.isEmpty() || activeIndex_ < 0 || activeIndex_ >= static_cast<int> (channels.size()))
        return;

    auto strip = juce::Rectangle<int> (activeIndex_ * stripWidth, 0, stripWidth, getHeight());
    const auto layout = layoutStrip (strip);

    if (draggingVolume_)
        applyVolume (event.getPosition(), layout.fader);
    else if (draggingPan_)
        applyPan (event.getPosition(), layout.pan);
    else
        return;

    repaint();

    if (onChanged)
        onChanged();
}

void MixerView::mouseUp (const juce::MouseEvent&)
{
    draggingVolume_ = false;
    draggingPan_ = false;
    draggingMaster_ = false;
    draggingAux_ = false;
    draggingAuxPan_ = false;
    activeId_.clear();
    activeIndex_ = -1;
    activeAuxIndex_ = -1;
}

} // namespace prw
