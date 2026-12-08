// SPDX-License-Identifier: AGPL-3.0-or-later
#include <catch2/catch_approx.hpp>
#include <catch2/catch_test_macros.hpp>

#include "Session/ArrangementModel.h"

using namespace prw;
using Catch::Approx;

namespace {

ArrangementClip makeClip (const juce::String& id, const juce::String& trackId,
                          double startBeat, double lengthBeats)
{
    ArrangementClip clip;
    clip.id = id;
    clip.trackId = trackId;
    clip.startBeat = startBeat;
    clip.lengthBeats = lengthBeats;
    return clip;
}

} // namespace

TEST_CASE ("arrangement renames tracks")
{
    ArrangementModel model;
    REQUIRE (model.addTrack ("drums", "Drums"));

    REQUIRE (model.renameTrack ("drums", "  Kick & Snare  "));
    REQUIRE (model.findTrack ("drums")->name == "Kick & Snare");

    REQUIRE_FALSE (model.renameTrack ("drums", "   "));
    REQUIRE (model.findTrack ("drums")->name == "Kick & Snare");

    REQUIRE_FALSE (model.renameTrack ("missing", "Nope"));

    REQUIRE (model.undo());
    REQUIRE (model.findTrack ("drums")->name == "Drums");
}

TEST_CASE ("arrangement adds tracks and clips")
{
    ArrangementModel model;

    REQUIRE (model.addTrack ("drums", "Drums"));
    REQUIRE_FALSE (model.addTrack ("drums", "Duplicate"));
    REQUIRE (model.tracks().size() == 1);
    REQUIRE (model.findTrack ("drums") != nullptr);
    REQUIRE (model.findTrack ("missing") == nullptr);

    juce::String error;
    REQUIRE (model.addClip (makeClip ("c1", "drums", 2.0, 4.0), error));

    const auto* clip = model.findClip ("c1");
    REQUIRE (clip != nullptr);
    REQUIRE (clip->startBeat == Approx (2.0));
    REQUIRE (clip->lengthBeats == Approx (4.0));
    REQUIRE (model.clipsOnTrack ("drums").size() == 1);
}

TEST_CASE ("arrangement rejects invalid clips")
{
    ArrangementModel model;
    REQUIRE (model.addTrack ("drums", "Drums"));

    juce::String error;
    REQUIRE_FALSE (model.addClip (makeClip ("x", "missing", 0.0, 1.0), error));
    REQUIRE (error.isNotEmpty());

    error.clear();
    REQUIRE_FALSE (model.addClip (makeClip ("z", "drums", 0.0, 0.0), error));
    REQUIRE (error.isNotEmpty());

    REQUIRE (model.addClip (makeClip ("c", "drums", 0.0, 1.0), error));

    error.clear();
    REQUIRE_FALSE (model.addClip (makeClip ("c", "drums", 4.0, 1.0), error));
    REQUIRE (error.isNotEmpty());
}

TEST_CASE ("arrangement moves clips and clamps the start")
{
    ArrangementModel model;
    REQUIRE (model.addTrack ("drums", "Drums"));

    juce::String error;
    REQUIRE (model.addClip (makeClip ("c1", "drums", 2.0, 4.0), error));

    REQUIRE (model.moveClip ("c1", 8.0));
    REQUIRE (model.findClip ("c1")->startBeat == Approx (8.0));

    REQUIRE (model.moveClip ("c1", -3.0));
    REQUIRE (model.findClip ("c1")->startBeat == Approx (0.0));

    REQUIRE_FALSE (model.moveClip ("missing", 1.0));
}

TEST_CASE ("arrangement zoom maps beats to pixels")
{
    ArrangementModel model;
    model.setZoom (48.0);

    REQUIRE (model.getZoom() == Approx (48.0));
    REQUIRE (model.beatToPixel (2.0) == Approx (96.0));
    REQUIRE (model.pixelToBeat (96.0) == Approx (2.0));

    model.setZoom (-10.0);
    REQUIRE (model.getZoom() > 0.0);
}

TEST_CASE ("arrangement selection only accepts existing clips")
{
    ArrangementModel model;
    REQUIRE (model.addTrack ("drums", "Drums"));

    juce::String error;
    REQUIRE (model.addClip (makeClip ("c1", "drums", 0.0, 4.0), error));

    model.setSelectedClip ("c1");
    REQUIRE (model.selectedClip() == "c1");

    model.setSelectedClip ("missing");
    REQUIRE (model.selectedClip().isEmpty());

    REQUIRE (model.removeClip ("c1"));
    REQUIRE (model.findClip ("c1") == nullptr);
}

TEST_CASE ("arrangement reorders tracks")
{
    ArrangementModel model;
    REQUIRE (model.addTrack ("a", "A"));
    REQUIRE (model.addTrack ("b", "B"));
    REQUIRE (model.addTrack ("c", "C"));

    REQUIRE (model.moveTrack ("a", 2));
    REQUIRE (model.tracks()[0].id == "b");
    REQUIRE (model.tracks()[1].id == "c");
    REQUIRE (model.tracks()[2].id == "a");

    REQUIRE_FALSE (model.moveTrack ("missing", 0));
}

TEST_CASE ("arrangement resizes clips and records undo history")
{
    ArrangementModel model;
    juce::String error;

    REQUIRE (model.addTrack ("a", "A"));

    ArrangementClip clip;
    clip.id = "c";
    clip.trackId = "a";
    clip.startBeat = 1.0;
    clip.lengthBeats = 4.0;
    REQUIRE (model.addClip (clip, error));

    REQUIRE (model.canUndo());
    REQUIRE (model.undo());
    REQUIRE (model.findClip ("c") == nullptr);
    REQUIRE (model.redo());
    REQUIRE (model.findClip ("c") != nullptr);

    REQUIRE (model.resizeClip ("c", 2.0));
    REQUIRE (model.findClip ("c")->lengthBeats == Approx (2.0));
    REQUIRE (model.undo());
    REQUIRE (model.findClip ("c")->lengthBeats == Approx (4.0));
    REQUIRE (model.redo());
    REQUIRE (model.findClip ("c")->lengthBeats == Approx (2.0));

    REQUIRE (model.resizeClip ("c", 0.1));
    REQUIRE (model.findClip ("c")->lengthBeats == Approx (0.25));
    REQUIRE_FALSE (model.resizeClip ("missing", 1.0));
}

TEST_CASE ("arrangement copies and pastes clips")
{
    ArrangementModel model;
    juce::String error;
    REQUIRE (model.addTrack ("a", "A"));

    ArrangementClip clip;
    clip.id = "c";
    clip.trackId = "a";
    clip.startBeat = 1.0;
    clip.lengthBeats = 2.0;
    REQUIRE (model.addClip (clip, error));

    REQUIRE (model.copyClip ("c"));
    REQUIRE (model.pasteClip ("c2"));

    const auto* pasted = model.findClip ("c2");
    REQUIRE (pasted != nullptr);
    REQUIRE (pasted->startBeat == Approx (3.0));
    REQUIRE (pasted->lengthBeats == Approx (2.0));

    REQUIRE_FALSE (model.copyClip ("missing"));
    REQUIRE_FALSE (model.pasteClip ("c2"));
}

TEST_CASE ("arrangement multi-select copy paste and clip loop")
{
    ArrangementModel model;
    juce::String error;
    REQUIRE (model.addTrack ("a", "A"));

    ArrangementClip c1;
    c1.id = "c1";
    c1.trackId = "a";
    c1.startBeat = 0.0;
    c1.lengthBeats = 2.0;
    REQUIRE (model.addClip (c1, error));

    ArrangementClip c2;
    c2.id = "c2";
    c2.trackId = "a";
    c2.startBeat = 4.0;
    c2.lengthBeats = 2.0;
    REQUIRE (model.addClip (c2, error));

    model.setSelectedClip ("c1");
    model.toggleClipSelection ("c2");
    REQUIRE (model.selectedClips().size() == 2);
    REQUIRE (model.isClipSelected ("c1"));
    REQUIRE (model.isClipSelected ("c2"));

    REQUIRE (model.copySelectedClips());
    REQUIRE (model.pasteClips ("p"));
    REQUIRE (model.findClip ("p-0") != nullptr);
    REQUIRE (model.findClip ("p-1") != nullptr);
    REQUIRE (model.findClip ("p-0")->startBeat == Approx (6.0));
    REQUIRE (model.findClip ("p-1")->startBeat == Approx (10.0));

    REQUIRE (model.setClipLoop ("c1", true));
    REQUIRE (model.findClip ("c1")->loop);

    const auto restored = ArrangementModel::fromJson (model.toJson());
    REQUIRE (restored.findClip ("c1") != nullptr);
    REQUIRE (restored.findClip ("c1")->loop);

    model.toggleClipSelection ("c1");
    REQUIRE (model.selectedClips().size() == 1);
    model.clearSelection();
    REQUIRE (model.selectedClips().empty());
}

TEST_CASE ("arrangement batch moves and fades selected clips")
{
    ArrangementModel model;
    juce::String error;
    REQUIRE (model.addTrack ("a", "A"));

    ArrangementClip c1;
    c1.id = "c1";
    c1.trackId = "a";
    c1.startBeat = 0.0;
    c1.lengthBeats = 2.0;
    REQUIRE (model.addClip (c1, error));

    ArrangementClip c2;
    c2.id = "c2";
    c2.trackId = "a";
    c2.startBeat = 4.0;
    c2.lengthBeats = 2.0;
    REQUIRE (model.addClip (c2, error));

    model.setSelectedClips ({ "c1", "c2" });
    REQUIRE (model.selectedClips().size() == 2);

    REQUIRE (model.moveSelectedClips (1.0, true));
    REQUIRE (model.findClip ("c1")->startBeat == Approx (1.0));
    REQUIRE (model.findClip ("c2")->startBeat == Approx (5.0));

    REQUIRE (model.undo());
    REQUIRE (model.findClip ("c1")->startBeat == Approx (0.0));
    REQUIRE (model.findClip ("c2")->startBeat == Approx (4.0));

    model.setSelectedClips ({ "c1" });
    REQUIRE (model.moveSelectedClips (1.0, false));
    REQUIRE (model.findClip ("c1")->startBeat == Approx (1.0));
    REQUIRE (model.findClip ("c2")->startBeat == Approx (4.0));

    REQUIRE (model.setClipFade ("c1", 0.5, 0.75));
    REQUIRE (model.findClip ("c1")->fadeInBeats == Approx (0.5));
    REQUIRE (model.findClip ("c1")->fadeOutBeats == Approx (0.75));

    const auto restored = ArrangementModel::fromJson (model.toJson());
    REQUIRE (restored.findClip ("c1") != nullptr);
    REQUIRE (restored.findClip ("c1")->fadeInBeats == Approx (0.5));
    REQUIRE (restored.findClip ("c1")->fadeOutBeats == Approx (0.75));
}

TEST_CASE ("arrangement selects clips belonging to a group")
{
    ArrangementModel model;
    REQUIRE (model.addTrack ("a", "A", "Rhythm"));
    REQUIRE (model.addTrack ("b", "B", "Rhythm"));
    REQUIRE (model.addTrack ("c", "C", "Harmony"));

    juce::String error;
    REQUIRE (model.addClip (makeClip ("a1", "a", 0.0, 1.0), error));
    REQUIRE (model.addClip (makeClip ("a2", "a", 1.0, 1.0), error));
    REQUIRE (model.addClip (makeClip ("b1", "b", 2.0, 1.0), error));
    REQUIRE (model.addClip (makeClip ("c1", "c", 3.0, 1.0), error));

    REQUIRE (model.selectClipsInGroup ("Rhythm") == 3);
    REQUIRE (model.selectedClips().size() == 3);
    REQUIRE (model.isClipSelected ("a1"));
    REQUIRE (model.isClipSelected ("a2"));
    REQUIRE (model.isClipSelected ("b1"));
    REQUIRE_FALSE (model.isClipSelected ("c1"));

    REQUIRE (model.selectClipsInGroup ("Missing") == 0);
    REQUIRE (model.selectedClips().empty());
    REQUIRE (model.selectClipsInGroup ("") == 0);
}

TEST_CASE ("arrangement track groups round-trip through json")
{
    ArrangementModel model;
    REQUIRE (model.addTrack ("a", "A", "Rhythm"));
    REQUIRE (model.addTrack ("b", "B", "Harmony"));

    REQUIRE (model.findTrack ("a")->group == "Rhythm");
    REQUIRE (model.setTrackGroup ("a", "Lead"));
    REQUIRE (model.findTrack ("a")->group == "Lead");
    REQUIRE_FALSE (model.setTrackGroup ("missing", "Lead"));

    const auto restored = ArrangementModel::fromJson (model.toJson());
    REQUIRE (restored.findTrack ("a") != nullptr);
    REQUIRE (restored.findTrack ("a")->group == "Lead");
    REQUIRE (restored.findTrack ("b") != nullptr);
    REQUIRE (restored.findTrack ("b")->group == "Harmony");
}

TEST_CASE ("arrangement track colours round-trip and support undo and reset")
{
    ArrangementModel model;
    REQUIRE (model.addTrack ("a", "A"));

    REQUIRE (model.setTrackColour ("a", "  #ff8800  "));
    REQUIRE (model.findTrack ("a")->colour == "#ff8800");
    REQUIRE_FALSE (model.setTrackColour ("a", "orange"));
    REQUIRE_FALSE (model.setTrackColour ("missing", "#ff8800"));

    const auto restored = ArrangementModel::fromJson (model.toJson());
    REQUIRE (restored.findTrack ("a") != nullptr);
    REQUIRE (restored.findTrack ("a")->colour == "#ff8800");

    REQUIRE (model.undo());
    REQUIRE (model.findTrack ("a")->colour.isEmpty());

    REQUIRE (model.setTrackColour ("a", "#11223344"));
    REQUIRE (model.findTrack ("a")->colour == "#11223344");

    REQUIRE (model.setTrackColour ("a", {}));
    REQUIRE (model.findTrack ("a")->colour.isEmpty());
}

TEST_CASE ("arrangement audio clips round-trip through json")
{
    ArrangementModel model;
    REQUIRE (model.addTrack ("a", "A"));

    ArrangementClip clip;
    clip.id = "audio-1";
    clip.trackId = "a";
    clip.startBeat = 2.0;
    clip.lengthBeats = 4.0;
    clip.audioFile = "C:/samples/kick.wav";

    juce::String error;
    REQUIRE (model.addClip (clip, error));

    const auto restored = ArrangementModel::fromJson (model.toJson());
    REQUIRE (restored.findClip ("audio-1") != nullptr);
    REQUIRE (restored.findClip ("audio-1")->audioFile == "C:/samples/kick.wav");
}
