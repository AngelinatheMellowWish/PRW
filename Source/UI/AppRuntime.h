// SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include <memory>
#include <vector>

#include <tracktion_engine/tracktion_engine.h>

#include "Audio/TransportController.h"
#include "Pattern/ClipLauncher.h"
#include "Pattern/Pattern.h"
#include "Session/EditExporter.h"
#include "Sound/Articulation.h"
#include "Sound/ArticulationMapper.h"
#include "Sound/SynthParameterInfo.h"

namespace prw {

class EngineContext;
class EngineBridge;
class MixerModel;

enum class InputSource {
    Midi,
    Audio,
    Both
};

class AppRuntime {
public:
    struct TakeInfo {
        juce::String id;
        juce::String name;
        juce::String trackName;
        int track = 0;
        double startBeats = 0.0;
        double lengthBeats = 0.0;
    };

    struct TrackInstrumentInfo {
        juce::String sourceType = "fluidsynth";
        juce::String path;
        int bank = 0;
        int preset = 0;
        juce::String stateXml;
    };

    struct SoundSource {
        juce::String name;
        juce::String path;
    };

    struct PianoNote {
        int pitch = 60;
        double startBeat = 0.0;
        double lengthBeats = 1.0;
        int velocity = 100;
    };

    struct ArrangementClipNotes {
        juce::String clipId;
        double startBeat = 0.0;
        double lengthBeats = 0.0;
        std::vector<PianoNote> notes;
        juce::String audioFile;
        double fadeInBeats = 0.0;
        double fadeOutBeats = 0.0;
    };

    struct ExternalPluginInfo {
        juce::String name;
        juce::String format;
        juce::String descriptionXml;
        juce::String stateXml;
        bool bypassed = false;
    };

    AppRuntime();
    ~AppRuntime();

    AppRuntime (const AppRuntime&) = delete;
    AppRuntime& operator= (const AppRuntime&) = delete;

    bool audioReady() const { return audioReady_; }
    juce::String status() const { return status_; }
    juce::String audioDeviceSummary() const;
    juce::AudioDeviceManager* audioDeviceManager();

    void play();
    void stop();
    void allNotesOff();
    void record();
    bool isPlaying() const;
    bool isRecording() const;
    void setPunchEnabled (bool enabled);
    bool isPunchEnabled() const;
    bool setPunchRangeBeats (double startBeats, double endBeats);
    double punchStartBeats() const;
    double punchEndBeats() const;
    void setCountInMode (CountInMode mode);
    CountInMode countInMode() const;
    void setTempoBpm (double bpm);
    double tempoBpm() const;
    double positionBeats() const;
    double positionSeconds() const;
    void setMetronomeEnabled (bool enabled);
    bool isMetronomeEnabled() const;
    void setMetronomeVolume (float gain);
    float metronomeVolume() const;
    void setMetronomeEmphasis (bool enabled);
    bool metronomeEmphasis() const;
    void setMetronomeRecordingOnly (bool enabled);
    bool metronomeRecordingOnly() const;
    void setMetronomeOutputDevice (const juce::String& deviceName);
    juce::String metronomeOutputDevice() const;
    bool isMetronomeOutputDefault() const;
    std::vector<juce::String> metronomeOutputDevices() const;
    bool setTimeSignature (int numerator, int denominator);
    int timeSignatureNumerator() const;
    int timeSignatureDenominator() const;
    void setInputSource (InputSource source);
    InputSource inputSource() const { return inputSource_; }
    void setInputMonitoring (bool enabled);
    bool isInputMonitoring() const { return monitoring_; }
    void setInputGainDb (float db);
    float inputGainDb() const;
    void setArmedTracks (const std::vector<int>& trackIndices);
    std::vector<int> armedTracks() const { return armedTrackIndices_; }
    bool isTrackArmed (int trackIndex) const;

    void syncLauncher (ClipLauncher& launcher);
    void setPattern (const Pattern& pattern);
    void moveTrack (int from, int to);
    void removeLastTrack();
    void removeTrack (int trackIndex);
    bool setPianoNotes (int trackIndex, const std::vector<PianoNote>& notes,
                        double lengthBeats);
    std::vector<PianoNote> lastRecordedMidiNotes (int trackIndex, double& lengthBeats) const;
    bool setTrackArrangementClips (int trackIndex,
                                   const std::vector<ArrangementClipNotes>& clips);
    void setLoopLengthBeats (double lengthBeats);
    void applyMixer (const MixerModel& mixer);
    bool addEffect (int trackIndex, const juce::String& effectKind, juce::String& error);
    bool addAuxReturnEffect (int busIndex, const juce::String& effectKind, juce::String& error);
    bool addExternalPlugin (int trackIndex, const juce::PluginDescription& description,
                            juce::String& error);
    std::vector<ExternalPluginInfo> externalPlugins (int trackIndex) const;
    int externalPluginCount (int trackIndex) const;
    bool setExternalPluginBypass (int trackIndex, int pluginIndex, bool bypassed);
    bool setExternalPluginState (int trackIndex, int pluginIndex,
                                 const juce::String& stateXml, juce::String& error);
    bool removeExternalPlugin (int trackIndex, int pluginIndex);
    std::unique_ptr<tracktion::engine::Plugin::EditorComponent>
        createExternalPluginEditor (int trackIndex, int pluginIndex);
    bool exportEdit (const EditExporter::Options& options, juce::String& error);
    std::vector<juce::String> trackNames() const;
    int renderTrackBitIndex (int trackIndex) const;
    std::vector<TakeInfo> takes() const;
    bool renameTake (const juce::String& id, const juce::String& newName);
    bool deleteTake (const juce::String& id);
    juce::String soundFontPath() const { return soundFontPath_; }
    juce::File catalogFile() const { return catalogFile_; }
    std::vector<SoundSource> soundSources() const { return soundSources_; }
    std::vector<TrackInstrumentInfo> trackInstruments() const { return trackInstruments_; }
    bool setTrackInstrument (int trackIndex, const juce::String& sourceType,
                             const juce::String& path, int bank, int preset,
                             juce::String& error);
    bool setTrackSynth (int trackIndex, const juce::String& stateXml, juce::String& error);
    juce::String trackSynthState (int trackIndex) const;
    std::vector<SynthParameterInfo> trackSynthParameters (int trackIndex) const;
    bool setTrackSynthParameter (int trackIndex, const juce::String& paramId, float value);
    void setTrackArticulation (int trackIndex, Articulation articulation);
    Articulation trackArticulation (int trackIndex) const;
    int keySwitchFor (Articulation articulation) const;
    void setKeySwitch (Articulation articulation, int midiNote);
    std::vector<int> velocityLayerBoundaries() const;
    void setVelocityLayerBoundaries (std::vector<int> boundaries);
    int velocityLayerFor (int velocity) const;
    int keySwitchForTrack (int trackIndex, Articulation articulation) const;
    void setKeySwitchForTrack (int trackIndex, Articulation articulation, int midiNote);
    std::vector<int> velocityLayerBoundariesForTrack (int trackIndex) const;
    void setVelocityLayerBoundariesForTrack (int trackIndex, std::vector<int> boundaries);
    int velocityLayerForTrack (int trackIndex, int velocity) const;
    float velocityLayerStrengthForTrack (int trackIndex) const;
    void setVelocityLayerStrengthForTrack (int trackIndex, float strength);
    void readLevels (std::vector<float>& out) const;

private:
    juce::File findSoundFont() const;
    juce::File findGeneralUserSoundFont() const;
    juce::File findCatalogFile() const;
    void configureInputs();
    ArticulationMapper& trackMapper (int trackIndex);

    std::unique_ptr<EngineContext> engineCtx_;
    std::unique_ptr<tracktion::engine::Edit> edit_;
    std::unique_ptr<EngineBridge> bridge_;
    juce::String soundFontPath_;
    int instrumentTracks_ = 0;
    bool audioReady_ = false;
    InputSource inputSource_ = InputSource::Midi;
    bool monitoring_ = false;
    float inputGainDb_ = 0.0f;
    std::vector<int> armedTrackIndices_;
    std::vector<TrackInstrumentInfo> trackInstruments_;
    std::vector<SoundSource> soundSources_;
    juce::File catalogFile_;
    std::vector<Articulation> trackArticulations_;
    std::vector<ArticulationMapper> trackArticulationMappers_;
    std::vector<float> trackVelocityLayerStrengths_;
    ArticulationMapper articulationMapper_;
    juce::String status_;
};

} // namespace prw
