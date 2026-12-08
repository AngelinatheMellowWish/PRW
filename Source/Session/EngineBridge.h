// SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include <functional>
#include <memory>
#include <vector>

#include <juce_core/juce_core.h>

#include <tracktion_engine/tracktion_engine.h>

#include "Audio/Effects/BuiltinEffects.h"
#include "Pattern/ClipLauncher.h"
#include "Pattern/Pattern.h"
#include "Sound/SynthParameterInfo.h"

namespace prw {

class MixerModel;
class InstrumentPlugin;

/**
    Bridges the headless session/arrangement model to Tracktion Engine clips.
    All calls are message-thread operations; the Edit must outlive the bridge.
*/
class EngineBridge {
public:
    explicit EngineBridge (tracktion::engine::Edit& edit);
    ~EngineBridge();

    int ensureTrack (const juce::String& name = {});
    int numTracks() const;
    tracktion::engine::AudioTrack* track (int index) const;

    bool removeTrack (int index);

    struct MidiNoteSpec {
        int pitch = 60;
        double startBeat = 0.0;
        double lengthBeats = 1.0;
        int velocity = 100;
    };

    struct ArrangementClipSpec {
        juce::String clipId;
        double startBeat = 0.0;
        double lengthBeats = 0.0;
        std::vector<MidiNoteSpec> notes;
        juce::String audioFile;
        double fadeInBeats = 0.0;
        double fadeOutBeats = 0.0;
    };

    bool setArrangementClips (int trackIndex, const std::vector<ArrangementClipSpec>& clips);

    bool launchClip (const juce::String& clipId, int trackIndex,
                     double startBeat, double lengthBeats);
    bool stopClip (const juce::String& clipId);
    bool isLaunched (const juce::String& clipId) const;

    /** Length in beats of a live clip, or -1 when it is not launched. */
    double clipLengthBeats (const juce::String& clipId) const;

    /** Records (materialises) a session take into Arrangement as a clip. */
    bool recordSessionTake (const juce::String& clipId, int trackIndex,
                            double startBeat, double lengthBeats);

    /** Creates/replaces Engine clips to mirror the launcher's active scenes. */
    void syncLauncher (ClipLauncher& launcher, double startBeat = 0.0,
                       double clipLengthBeats = 4.0);

    bool recordPatternTake (const Pattern& pattern, int trackIndex,
                            double startBeat, double lengthBeats,
                            const juce::String& clipId);

    bool recordNotesTake (const std::vector<MidiNoteSpec>& notes, int trackIndex,
                          double startBeat, double lengthBeats,
                          const juce::String& clipId);

    /** Optional per-track velocity mapping applied when materialising patterns. */
    using VelocityTransform = std::function<int (int trackIndex, int velocity)>;
    void setVelocityTransform (VelocityTransform transform);

    struct ExternalPluginInfo {
        juce::String name;
        juce::String format;
        juce::String descriptionXml;
        juce::String stateXml;
        bool bypassed = false;
    };

    bool addExternalPlugin (int trackIndex, const juce::PluginDescription& description,
                            juce::String& error);
    std::vector<ExternalPluginInfo> externalPlugins (int trackIndex) const;
    int externalPluginCount (int trackIndex) const;
    bool setExternalPluginBypass (int trackIndex, int pluginIndex, bool bypassed);
    bool setExternalPluginState (int trackIndex, int pluginIndex,
                                 const juce::String& stateXml, juce::String& error);
    bool removeExternalPlugin (int trackIndex, int pluginIndex);

    /** Reattaches external plugins so they follow a logical track reorder. */
    void moveExternalPlugins (int from, int to, int trackCount);
    std::unique_ptr<tracktion::engine::Plugin::EditorComponent>
        createExternalPluginEditor (int trackIndex, int pluginIndex);

    bool addInstrument (int trackIndex, const juce::String& sourceType,
                        const juce::String& path, juce::String& error);
    bool setInstrument (int trackIndex, const juce::String& sourceType,
                        const juce::String& path, int bank, int preset,
                        juce::String& error);
    bool setSynth (int trackIndex, const juce::String& stateXml, juce::String& error);
    juce::String synthState (int trackIndex);
    std::vector<SynthParameterInfo> synthParameters (int trackIndex) const;
    bool setSynthParameter (int trackIndex, const juce::String& paramId, float value);
    bool triggerKeySwitch (int trackIndex, int midiNote);
    void allNotesOff();

    void applyMixer (const MixerModel& mixer);

    bool addEffectToTrack (int trackIndex, const juce::String& effectKind, juce::String& error);
    bool addEffectToTrack (int trackIndex, const EffectSetting& setting, juce::String& error);
    bool setEffectBypass (int trackIndex, int effectIndex, bool bypassed);
    bool setEffectParameter (int trackIndex, int effectIndex,
                             const juce::String& paramId, float value);
    int effectCount (int trackIndex) const;

    void readLevels (std::vector<float>& out) const;

    bool addAuxReturnEffect (int busIndex, const juce::String& effectKind, juce::String& error);
    bool addAuxReturnEffect (int busIndex, const EffectSetting& setting, juce::String& error);
    bool setAuxReturnEffectParameter (int busIndex, int effectIndex,
                                      const juce::String& paramId, float value);

    static juce::String sessionClipId (int track, int scene, const juce::String& clipId);

private:
    void ensureAuxBuses (int count);
    void ensureSends (int trackIndex, int count);

    struct Entry {
        juce::String id;
        tracktion::engine::Clip* clip = nullptr;
    };

    bool createClip (const juce::String& clipId, int trackIndex,
                     double startBeat, double lengthBeats);
    tracktion::engine::Clip* find (const juce::String& clipId) const;

    tracktion::engine::Edit& edit_;
    std::vector<tracktion::engine::AudioTrack*> tracks_;
    std::vector<InstrumentPlugin*> trackInstruments_;
    std::vector<tracktion::engine::Plugin*> trackSynths_;
    std::vector<std::vector<juce::String>> trackArrangementClipIds_;
    std::vector<std::vector<tracktion::engine::Plugin*>> trackEffects_;
    std::vector<tracktion::engine::Plugin*> masterEffects_;
    std::vector<std::unique_ptr<tracktion::engine::LevelMeasurer::Client>> levelClients_;
    std::vector<tracktion::engine::LevelMeasurer*> levelMeasurers_;
    std::vector<tracktion::engine::AudioTrack*> auxReturnTracks_;
    std::vector<std::vector<tracktion::engine::Plugin*>> auxReturnEffects_;
    std::vector<std::vector<tracktion::engine::AuxSendPlugin*>> auxSendPlugins_;
    std::vector<Entry> clips_;
    std::vector<int> launcherScenes_;
    std::vector<juce::String> launcherClipIds_;
    VelocityTransform velocityTransform_;
};

} // namespace prw
