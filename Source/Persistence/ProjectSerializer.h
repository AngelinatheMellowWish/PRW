// SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include <optional>
#include <vector>

#include <juce_core/juce_core.h>

#include "Audio/MixerModel.h"
#include "Automation/AutomationModel.h"
#include "Pattern/ClipLauncher.h"
#include "Pattern/FaderRhythm.h"
#include "Pattern/SectionProvider.h"
#include "Session/ArrangementModel.h"
#include "Sound/ArticulationMapper.h"
#include "Sound/InstrumentDescriptor.h"
#include "UI/PianoRollModel.h"

namespace prw {

struct ProjectTrackState {
    juce::String sourceType = "fluidsynth";
    juce::String path;
    int bank = 0;
    int preset = 0;
    juce::String stateXml;
    Articulation articulation = Articulation::Sustain;
    ArticulationMapper mapper;
    float velocityLayerStrength = 0.5f;

    juce::var toJson() const;
    static std::optional<ProjectTrackState> fromJson (const juce::var& json);
};

struct ProjectPluginState {
    int track = 0;
    juce::String descriptionXml;
    juce::String stateXml;
    bool bypassed = false;

    juce::var toJson() const;
    static std::optional<ProjectPluginState> fromJson (const juce::var& json);
};

struct ProjectData {
    static constexpr int currentSchemaVersion = 4;

    int schemaVersion = currentSchemaVersion;
    juce::String name = "Untitled";
    double sampleRate = 48000.0;
    double tempoBpm = 120.0;
    int timeSigNumerator = 4;
    int timeSigDenominator = 4;
    float metronomeVolume = 0.6f;
    bool metronomeEmphasis = false;
    bool metronomeRecordingOnly = false;
    juce::String metronomeOutputDevice;

    ArrangementModel arrangement;
    SectionProvider sections;
    MixerModel mixer;
    AutomationModel automation;
    ClipLauncher session { 8, 4 };
    Pattern steps { 1, 480, 4 };
    PianoRollModel pianoRoll;
    std::vector<PianoRollModel> trackPianoRolls;

    juce::StringArray assetPaths;
    juce::StringArray collapsedGroups;
    std::vector<FaderRhythm> grooves;
    std::vector<InstrumentDescriptor> instruments;
    std::vector<ProjectTrackState> trackStates;
    std::vector<ProjectPluginState> externalPlugins;
};

class ProjectSerializer {
public:
    static juce::var toJson (const ProjectData& project);
    static std::optional<ProjectData> fromJson (const juce::var& json);

    static bool save (const ProjectData& project, const juce::File& file, juce::String& error);
    static std::optional<ProjectData> load (const juce::File& file, juce::String& error);
};

} // namespace prw
