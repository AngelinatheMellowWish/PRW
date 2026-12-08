// SPDX-License-Identifier: AGPL-3.0-or-later
#include <catch2/catch_approx.hpp>
#include <catch2/catch_test_macros.hpp>

#include <random>

#include "Pattern/ClipLauncher.h"

using namespace prw;
using Catch::Approx;

TEST_CASE ("clip launcher moves a track column")
{
    ClipLauncher launcher (2, 3);
    launcher.setClip (0, 0, "a");
    launcher.setClip (0, 1, "b");
    launcher.setClip (0, 2, "c");

    Pattern pattern (1, 480, 4);
    pattern.addNote (0, LogicalDrum::Kick);
    launcher.setClipPattern (0, 2, pattern);

    launcher.moveTrack (0, 2);

    REQUIRE (launcher.clipId (0, 0) == "b");
    REQUIRE (launcher.clipId (0, 1) == "c");
    REQUIRE (launcher.clipId (0, 2) == "a");
    REQUIRE (launcher.patternFor (0, 1) != nullptr);
    REQUIRE (launcher.patternFor (0, 2) == nullptr);

    launcher.moveTrack (2, 0);
    REQUIRE (launcher.clipId (0, 0) == "a");
    REQUIRE (launcher.clipId (0, 2) == "c");
}

TEST_CASE ("clip launcher stores a scene grid")
{
    ClipLauncher launcher (4, 2);

    REQUIRE (launcher.numScenes() == 4);
    REQUIRE (launcher.numTracks() == 2);

    launcher.setClip (0, 0, "clip-a");
    REQUIRE (launcher.hasClip (0, 0));
    REQUIRE (launcher.clipId (0, 0) == "clip-a");
    REQUIRE_FALSE (launcher.hasClip (0, 1));

    launcher.clearClip (0, 0);
    REQUIRE_FALSE (launcher.hasClip (0, 0));
}

TEST_CASE ("clip launcher quantizes launch beats")
{
    REQUIRE (nextQuantizedBeat (0.3, LaunchQuantize::Sixteenth) == Approx (0.5));
    REQUIRE (nextQuantizedBeat (0.3, LaunchQuantize::Eighth) == Approx (0.5));
    REQUIRE (nextQuantizedBeat (0.3, LaunchQuantize::Quarter) == Approx (1.0));
    REQUIRE (nextQuantizedBeat (0.3, LaunchQuantize::Bar, 4.0) == Approx (4.0));
    REQUIRE (nextQuantizedBeat (1.0, LaunchQuantize::Quarter) == Approx (1.0));
    REQUIRE (nextQuantizedBeat (0.3, LaunchQuantize::None) == Approx (0.3));
}

TEST_CASE ("clip launcher schedules and commits a trigger")
{
    ClipLauncher launcher (4, 2);
    launcher.setClip (0, 0, "clip-a");

    double beat = 0.0;
    REQUIRE (launcher.scheduleLaunch (0, 0, LaunchMode::Trigger, LaunchQuantize::Quarter, 0.3, beat));
    REQUIRE (beat == Approx (1.0));
    REQUIRE (launcher.pendingScene (0) == 0);
    REQUIRE (launcher.activeScene (0) == -1);

    launcher.advanceTo (0.9);
    REQUIRE (launcher.activeScene (0) == -1);

    launcher.advanceTo (1.0);
    REQUIRE (launcher.activeScene (0) == 0);
    REQUIRE (launcher.isPlaying (0));
    REQUIRE (launcher.pendingScene (0) == -1);

    REQUIRE (launcher.scheduleStop (0, LaunchQuantize::Quarter, 1.0, beat));
    REQUIRE (beat == Approx (1.0));
    launcher.advanceTo (1.0);
    REQUIRE_FALSE (launcher.isPlaying (0));
    REQUIRE (launcher.activeScene (0) == -1);
}

TEST_CASE ("clip launcher toggles but gates retrigger the same scene")
{
    ClipLauncher launcher (4, 1);
    launcher.setClip (0, 0, "clip-a");

    double beat = 0.0;

    REQUIRE (launcher.scheduleLaunch (0, 0, LaunchMode::Toggle, LaunchQuantize::None, 0.0, beat));
    launcher.advanceTo (beat);
    REQUIRE (launcher.activeScene (0) == 0);

    REQUIRE (launcher.scheduleLaunch (0, 0, LaunchMode::Toggle, LaunchQuantize::None, 0.0, beat));
    launcher.advanceTo (beat);
    REQUIRE_FALSE (launcher.isPlaying (0));

    REQUIRE (launcher.scheduleLaunch (0, 0, LaunchMode::Gate, LaunchQuantize::None, 0.0, beat));
    launcher.advanceTo (beat);
    REQUIRE (launcher.activeScene (0) == 0);

    REQUIRE (launcher.scheduleLaunch (0, 0, LaunchMode::Gate, LaunchQuantize::None, 0.0, beat));
    launcher.advanceTo (beat);
    REQUIRE (launcher.activeScene (0) == 0);
    REQUIRE (launcher.isPlaying (0));
}

TEST_CASE ("clip launcher applies follow actions per track")
{
    ClipLauncher launcher (4, 1);
    std::mt19937 rng (5);

    launcher.setFollowAction (0, { FollowActionType::Next, 1.0 });
    REQUIRE (launcher.processFollowAction (0, 0, rng) == 1);
    REQUIRE (launcher.processFollowAction (0, 3, rng) == 0);

    launcher.setFollowAction (0, { FollowActionType::Stop, 1.0 });
    REQUIRE (launcher.processFollowAction (0, 1, rng) == -1);

    launcher.setFollowAction (0, { FollowActionType::Next, 0.0 });
    REQUIRE (launcher.processFollowAction (0, 1, rng) == 1);

    REQUIRE (launcher.followAction (0).type == FollowActionType::Next);
}

TEST_CASE ("clip launcher rejects launching an empty slot")
{
    ClipLauncher launcher (4, 1);
    double beat = 0.0;

    REQUIRE_FALSE (launcher.scheduleLaunch (2, 0, LaunchMode::Trigger, LaunchQuantize::None, 0.0, beat));
    REQUIRE_FALSE (launcher.scheduleLaunch (99, 0, LaunchMode::Trigger, LaunchQuantize::None, 0.0, beat));
    REQUIRE_FALSE (launcher.scheduleLaunch (0, 99, LaunchMode::Trigger, LaunchQuantize::None, 0.0, beat));
}

TEST_CASE ("clip launcher stores patterns per cell")
{
    ClipLauncher launcher (2, 2);

    Pattern pattern (1, 480, 4);
    pattern.addNote (0, LogicalDrum::Kick);

    launcher.setClipPattern (0, 0, pattern);
    REQUIRE (launcher.patternFor (0, 0) != nullptr);
    REQUIRE (launcher.patternFor (0, 0)->notes().size() == 1);
    REQUIRE (launcher.patternFor (1, 0) == nullptr);

    launcher.setClip (0, 0, "a");
    launcher.clearClip (0, 0);
    REQUIRE (launcher.patternFor (0, 0) == nullptr);
}

TEST_CASE ("clip launcher resizes and preserves content")
{
    ClipLauncher launcher (2, 2);
    launcher.setClip (1, 1, "x");

    Pattern pattern (1, 480, 4);
    pattern.addNote (0, LogicalDrum::Kick);
    launcher.setClipPattern (1, 1, pattern);

    launcher.resize (3, 4);

    REQUIRE (launcher.numScenes() == 3);
    REQUIRE (launcher.numTracks() == 4);
    REQUIRE (launcher.hasClip (1, 1));
    REQUIRE (launcher.clipId (1, 1) == "x");
    REQUIRE (launcher.patternFor (1, 1) != nullptr);

    launcher.resize (1, 1);
    REQUIRE (launcher.numScenes() == 1);
    REQUIRE (launcher.numTracks() == 1);
    REQUIRE_FALSE (launcher.hasClip (1, 1));
}

TEST_CASE ("clip launcher stores pitched session notes")
{
    ClipLauncher launcher (2, 2);
    launcher.setClip (0, 1, "lead");

    const std::vector<ClipLauncher::MidiNote> notes = {
        { 60, 0.0, 1.0, 100 },
        { 67, 2.0, 0.5, 80 }
    };
    launcher.setClipNotes (0, 1, notes);

    REQUIRE (launcher.notesFor (0, 1) != nullptr);
    REQUIRE (launcher.notesFor (0, 1)->size() == 2);

    const auto restored = ClipLauncher::fromJson (launcher.toJson());
    REQUIRE (restored.hasClip (0, 1));
    REQUIRE (restored.notesFor (0, 1) != nullptr);
    REQUIRE (restored.notesFor (0, 1)->size() == 2);
    REQUIRE (restored.notesFor (0, 1)->front().pitch == 60);
}
