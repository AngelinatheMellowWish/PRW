// SPDX-License-Identifier: AGPL-3.0-or-later
#include <catch2/catch_approx.hpp>
#include <catch2/catch_test_macros.hpp>

#include <juce_core/juce_core.h>

#include "Persistence/ProjectSerializer.h"

using namespace prw;
using Catch::Approx;

namespace {

ProjectData makeProject()
{
    ProjectData project;
    project.name = "Demo";
    project.sampleRate = 48000.0;

    juce::String error;
    REQUIRE (project.arrangement.addTrack ("drums", "Drums", {}, "#ff8800"));

    ArrangementClip clip;
    clip.id = "clip-1";
    clip.trackId = "drums";
    clip.startBeat = 2.0;
    clip.lengthBeats = 4.0;
    REQUIRE (project.arrangement.addClip (clip, error));

    Section section;
    section.id = "verse";
    section.name = "Verse";
    section.type = SectionType::Verse;
    section.startBeat = 0.0;
    section.endBeat = 4.0;
    section.intensity = 0.6;
    REQUIRE (project.sections.addSection (section, error));

    REQUIRE (project.mixer.addChannel ("drums", "Drums", {}, "#ff8800"));
    REQUIRE (project.mixer.setVolumeDb ("drums", -6.0f));

    project.assetPaths.add ("Audio/kick.wav");

    Pattern pattern (1, 480, 4);
    pattern.addNote (0, LogicalDrum::Kick);
    FaderRhythm rhythm;
    rhythm.setPattern (0, pattern);
    project.grooves.push_back (rhythm);

    InstrumentDescriptor instrument;
    instrument.id = "violin";
    instrument.name = "Violin";
    instrument.engine = InstrumentEngine::Sfizz;
    project.instruments.push_back (instrument);

    return project;
}

juce::File tempProjectFile()
{
    return juce::File::getSpecialLocation (juce::File::tempDirectory)
        .getChildFile ("prw_project_" + juce::Uuid().toString() + ".prw.json");
}

} // namespace

TEST_CASE ("project round-trips through json")
{
    const auto project = makeProject();
    const auto restored = ProjectSerializer::fromJson (ProjectSerializer::toJson (project));

    REQUIRE (restored.has_value());
    REQUIRE (restored->schemaVersion == ProjectData::currentSchemaVersion);
    REQUIRE (restored->name == "Demo");
    REQUIRE (restored->sampleRate == Approx (48000.0));

    REQUIRE (restored->arrangement.tracks().size() == 1);
    REQUIRE (restored->arrangement.tracks()[0].colour == "#ff8800");
    REQUIRE (restored->arrangement.findClip ("clip-1") != nullptr);
    REQUIRE (restored->arrangement.findClip ("clip-1")->startBeat == Approx (2.0));

    REQUIRE (restored->sections.sections().size() == 1);
    REQUIRE (restored->sections.sections()[0].type == SectionType::Verse);

    REQUIRE (restored->mixer.findChannel ("drums") != nullptr);
    REQUIRE (restored->mixer.findChannel ("drums")->colour == "#ff8800");
    REQUIRE (restored->mixer.findChannel ("drums")->volumeDb == Approx (-6.0f));

    REQUIRE (restored->assetPaths.contains ("Audio/kick.wav"));
    REQUIRE (restored->grooves.size() == 1);
    REQUIRE (restored->grooves[0].getPattern (0).notes().size() == 1);
    REQUIRE (restored->instruments.size() == 1);
    REQUIRE (restored->instruments[0].engine == InstrumentEngine::Sfizz);
}

TEST_CASE ("project saves and loads from a file")
{
    const auto file = tempProjectFile();
    const auto project = makeProject();

    juce::String error;
    REQUIRE (ProjectSerializer::save (project, file, error));
    REQUIRE (error.isEmpty());
    REQUIRE (file.existsAsFile());

    const auto restored = ProjectSerializer::load (file, error);
    REQUIRE (restored.has_value());
    REQUIRE (restored->name == "Demo");
    REQUIRE (restored->arrangement.clips().size() == 1);

    file.deleteFile();
}

TEST_CASE ("project ignores unknown fields")
{
    auto json = ProjectSerializer::toJson (makeProject());

    if (auto* object = json.getDynamicObject())
        object->setProperty ("futureField", 12345);

    const auto restored = ProjectSerializer::fromJson (json);
    REQUIRE (restored.has_value());
    REQUIRE (restored->name == "Demo");
}

TEST_CASE ("project migrates older schema and rejects newer schema")
{
    auto older = ProjectSerializer::toJson (makeProject());

    if (auto* object = older.getDynamicObject())
        object->setProperty ("schemaVersion", 0);

    const auto migrated = ProjectSerializer::fromJson (older);
    REQUIRE (migrated.has_value());
    REQUIRE (migrated->schemaVersion == ProjectData::currentSchemaVersion);

    auto newer = ProjectSerializer::toJson (makeProject());

    if (auto* object = newer.getDynamicObject())
        object->setProperty ("schemaVersion", 999);

    REQUIRE_FALSE (ProjectSerializer::fromJson (newer).has_value());
}

TEST_CASE ("project load reports a missing file")
{
    juce::String error;
    const auto restored = ProjectSerializer::load (tempProjectFile(), error);

    REQUIRE_FALSE (restored.has_value());
    REQUIRE (error.isNotEmpty());
}

TEST_CASE ("project round-trips session steps piano roll and track state")
{
    ProjectData project;
    project.name = "Full State";
    project.tempoBpm = 96.0;
    project.timeSigNumerator = 6;
    project.timeSigDenominator = 8;
    project.metronomeVolume = 0.8f;
    project.metronomeEmphasis = true;
    project.metronomeRecordingOnly = true;
    project.metronomeOutputDevice = "Speakers";
    project.collapsedGroups.add ("Rhythm");

    project.session.setClip (2, 1, "verse-beat");
    Pattern beat (1, 480, 4);
    beat.addNote (0, LogicalDrum::Kick, 0.8f);
    project.session.setClipPattern (2, 1, beat);
    project.session.setFollowAction (1, FollowAction { FollowActionType::Next, 1.0 });

    project.steps = Pattern (2, 480, 4);
    project.steps.addNote (3, LogicalDrum::Snare, 0.7f);

    project.pianoRoll.addNote (60, 1.0, 0.5, 111);
    project.pianoRoll.addNote (64, 2.0, 1.0, 88);

    PianoRollModel secondPiano;
    secondPiano.addNote (55, 0.0, 2.0, 70);
    project.trackPianoRolls.push_back (project.pianoRoll);
    project.trackPianoRolls.push_back (secondPiano);

    ProjectTrackState track;
    track.sourceType = "sfz";
    track.path = "soundfonts/erhu/Programs/02-erhu_long.sfz";
    track.bank = 2;
    track.preset = 7;
    track.articulation = Articulation::Tremolo;
    track.velocityLayerStrength = 0.75f;
    track.mapper.keySwitches().set (Articulation::Sustain, 48);
    track.mapper.velocityLayers().setBoundaries ({ 40, 90 });
    track.stateXml = "<4osc version=\"1\"/>";
    project.trackStates.push_back (track);

    ProjectPluginState plugin;
    plugin.track = 1;
    plugin.descriptionXml = "<PLUGIN name=\"Test\" file=\"test.vst3\"/>";
    plugin.stateXml = "<PLUGIN state=\"base64Data\"/>";
    plugin.bypassed = true;
    project.externalPlugins.push_back (plugin);

    const auto restored = ProjectSerializer::fromJson (ProjectSerializer::toJson (project));
    REQUIRE (restored.has_value());
    REQUIRE (restored->tempoBpm == Approx (96.0));
    REQUIRE (restored->timeSigNumerator == 6);
    REQUIRE (restored->timeSigDenominator == 8);
    REQUIRE (restored->metronomeVolume == Approx (0.8f));
    REQUIRE (restored->metronomeEmphasis);
    REQUIRE (restored->metronomeRecordingOnly);
    REQUIRE (restored->metronomeOutputDevice == "Speakers");
    REQUIRE (restored->collapsedGroups.contains ("Rhythm"));

    REQUIRE (restored->session.numScenes() == project.session.numScenes());
    REQUIRE (restored->session.numTracks() == project.session.numTracks());
    REQUIRE (restored->session.clipId (2, 1) == "verse-beat");
    REQUIRE (restored->session.patternFor (2, 1) != nullptr);
    REQUIRE (restored->session.patternFor (2, 1)->notes().size() == 1);
    REQUIRE (restored->session.followAction (1).type == FollowActionType::Next);

    REQUIRE (restored->steps.notes().size() == 1);
    REQUIRE (restored->pianoRoll.notes().size() == 2);
    REQUIRE (restored->pianoRoll.findNote (restored->pianoRoll.notes()[0].id) != nullptr);
    REQUIRE (restored->trackPianoRolls.size() == 2);
    REQUIRE (restored->trackPianoRolls[0].notes().size() == 2);
    REQUIRE (restored->trackPianoRolls[1].notes().size() == 1);
    REQUIRE (restored->trackPianoRolls[1].notes()[0].pitch == 55);

    REQUIRE (restored->trackStates.size() == 1);
    REQUIRE (restored->trackStates[0].sourceType == "sfz");
    REQUIRE (restored->trackStates[0].preset == 7);
    REQUIRE (restored->trackStates[0].stateXml.contains ("4osc"));
    REQUIRE (restored->trackStates[0].articulation == Articulation::Tremolo);
    REQUIRE (restored->trackStates[0].velocityLayerStrength == Approx (0.75f));
    REQUIRE (restored->trackStates[0].mapper.keySwitchFor (Articulation::Sustain).value() == 48);
    REQUIRE (restored->trackStates[0].mapper.velocityLayers().boundaries().size() == 2);

    REQUIRE (restored->externalPlugins.size() == 1);
    REQUIRE (restored->externalPlugins[0].track == 1);
    REQUIRE (restored->externalPlugins[0].bypassed);
    REQUIRE (restored->externalPlugins[0].descriptionXml.contains ("test.vst3"));
    REQUIRE (restored->externalPlugins[0].stateXml.contains ("base64Data"));
}
