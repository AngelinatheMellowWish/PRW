// SPDX-License-Identifier: AGPL-3.0-or-later
#include <catch2/catch_approx.hpp>
#include <catch2/catch_test_macros.hpp>

#include <tracktion_engine/tracktion_engine.h>

#include "Audio/MixerModel.h"
#include "Core/EngineContext.h"
#include "Session/EngineBridge.h"

using namespace prw;
using Catch::Approx;

TEST_CASE ("engine bridge syncs launcher scenes into engine clips")
{
    EngineContext context;
    auto edit = context.createEdit ("session");
    REQUIRE (edit != nullptr);

    EngineBridge bridge (*edit);
    ClipLauncher launcher (4, 2);
    launcher.setClip (0, 0, "a");
    launcher.setClip (1, 0, "b");
    launcher.setClip (0, 1, "c");

    double beat = 0.0;

    REQUIRE (launcher.scheduleLaunch (0, 0, LaunchMode::Trigger, LaunchQuantize::None, 0.0, beat));
    launcher.advanceTo (beat);
    bridge.syncLauncher (launcher, 0.0, 4.0);

    REQUIRE (bridge.numTracks() == 2);
    REQUIRE (bridge.isLaunched (EngineBridge::sessionClipId (0, 0, "a")));

    REQUIRE (launcher.scheduleLaunch (1, 0, LaunchMode::Trigger, LaunchQuantize::None, 0.0, beat));
    launcher.advanceTo (beat);
    bridge.syncLauncher (launcher, 0.0, 4.0);

    REQUIRE (bridge.isLaunched (EngineBridge::sessionClipId (0, 1, "b")));
    REQUIRE_FALSE (bridge.isLaunched (EngineBridge::sessionClipId (0, 0, "a")));

    REQUIRE (launcher.scheduleStop (0, LaunchQuantize::None, 0.0, beat));
    launcher.advanceTo (beat);
    bridge.syncLauncher (launcher, 0.0, 4.0);

    REQUIRE_FALSE (bridge.isLaunched (EngineBridge::sessionClipId (0, 1, "b")));
}

TEST_CASE ("engine bridge materialises a recorded pattern into a clip")
{
    EngineContext context;
    auto edit = context.createEdit ("take");
    EngineBridge bridge (*edit);

    const auto track = bridge.ensureTrack ("drums");

    Pattern pattern (1, 480, 4);
    pattern.addNote (0, LogicalDrum::Kick);
    pattern.addNote (4, LogicalDrum::Snare);

    REQUIRE (bridge.recordPatternTake (pattern, track, 0.0, 4.0, "take-1"));
    REQUIRE (bridge.isLaunched ("take-1"));
    REQUIRE (bridge.clipLengthBeats ("take-1") == Approx (4.0));
}

TEST_CASE ("engine bridge materialises launcher patterns")
{
    EngineContext context;
    auto edit = context.createEdit ("launcher-pattern");
    EngineBridge bridge (*edit);

    ClipLauncher launcher (2, 1);
    launcher.setClip (0, 0, "a");

    Pattern pattern (1, 480, 4);
    pattern.addNote (0, LogicalDrum::Kick);
    pattern.addNote (4, LogicalDrum::Snare);
    launcher.setClipPattern (0, 0, pattern);

    double beat = 0.0;
    REQUIRE (launcher.scheduleLaunch (0, 0, LaunchMode::Trigger, LaunchQuantize::None, 0.0, beat));
    launcher.advanceTo (beat);

    bridge.syncLauncher (launcher, 0.0, 4.0);

    const auto id = EngineBridge::sessionClipId (0, 0, "a");
    REQUIRE (bridge.isLaunched (id));
    REQUIRE (bridge.clipLengthBeats (id) == Approx (4.0));
}

TEST_CASE ("sync launcher releases clips for removed tracks")
{
    EngineContext context;
    auto edit = context.createEdit ("shrink");
    EngineBridge bridge (*edit);

    ClipLauncher launcher (2, 3);
    launcher.setClip (0, 2, "c");

    Pattern pattern (1, 480, 4);
    pattern.addNote (0, LogicalDrum::Kick);
    launcher.setClipPattern (0, 2, pattern);

    double beat = 0.0;
    REQUIRE (launcher.scheduleLaunch (0, 2, LaunchMode::Trigger, LaunchQuantize::None, 0.0, beat));
    launcher.advanceTo (beat);

    bridge.syncLauncher (launcher, 0.0, 4.0);

    const auto id = EngineBridge::sessionClipId (2, 0, "c");
    REQUIRE (bridge.isLaunched (id));

    launcher.resize (2, 2);
    bridge.syncLauncher (launcher, 0.0, 4.0);

    REQUIRE_FALSE (bridge.isLaunched (id));
}

TEST_CASE ("engine bridge applies mixer settings to tracks")
{
    EngineContext context;
    auto edit = context.createEdit ("mixer");
    EngineBridge bridge (*edit);
    bridge.ensureTrack ("t");

    MixerModel mixer;
    REQUIRE (mixer.addChannel ("t", "T"));
    REQUIRE (mixer.setVolumeDb ("t", -6.0f));
    REQUIRE (mixer.setPan ("t", 0.5f));
    REQUIRE (mixer.setMute ("t", true));
    mixer.setMasterVolumeDb (-6.0f);

    bridge.applyMixer (mixer);

    const auto tracks = tracktion::engine::getAudioTracks (*edit);
    REQUIRE (tracks.size() >= 5);

    auto* volume = tracks[0]->getVolumePlugin();
    REQUIRE (volume != nullptr);
    REQUIRE (volume->getVolumeDb() == Approx (-6.0).margin (0.5));
    REQUIRE (volume->getPan() == Approx (0.5).margin (0.01));
    REQUIRE (tracks[0]->isMuted (false));

    REQUIRE (edit->getMasterVolumePlugin() != nullptr);
    REQUIRE (edit->getMasterVolumePlugin()->getVolumeDb() == Approx (-6.0).margin (0.5));

    std::vector<float> levels;
    bridge.readLevels (levels);
    REQUIRE (levels.size() == 1);
    REQUIRE (levels[0] >= 0.0f);
    REQUIRE (levels[0] <= 1.0f);
}

TEST_CASE ("engine bridge adds effects to a track")
{
    EngineContext context;
    auto edit = context.createEdit ("effects");
    EngineBridge bridge (*edit);
    bridge.ensureTrack ("t");

    juce::String error;
    REQUIRE (bridge.addEffectToTrack (0, "eq", error));
    REQUIRE (bridge.effectCount (0) == 1);
    REQUIRE (bridge.setEffectBypass (0, 0, true));
    REQUIRE_FALSE (bridge.setEffectBypass (0, 5, true));
    REQUIRE_FALSE (bridge.addEffectToTrack (99, "eq", error));
    REQUIRE (bridge.addAuxReturnEffect (0, "reverb", error));
}
