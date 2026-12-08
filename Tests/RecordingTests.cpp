// SPDX-License-Identifier: AGPL-3.0-or-later
#include <catch2/catch_approx.hpp>
#include <catch2/catch_test_macros.hpp>

#include "Audio/RecordingController.h"

using namespace prw;
using Catch::Approx;

TEST_CASE ("recording count-in delays the take start")
{
    RecordingController controller;
    controller.setCountInBeats (2.0);

    REQUIRE (controller.countInBeats() == Approx (2.0));
    REQUIRE (controller.recordingStartBeat (10.0) == Approx (12.0));
    REQUIRE (controller.recordingStartBeat (0.0) == Approx (2.0));

    controller.setCountInBeats (-5.0);
    REQUIRE (controller.countInBeats() == Approx (0.0));
}

TEST_CASE ("recording punch range gates capture")
{
    RecordingController controller;
    REQUIRE (controller.shouldRecordAt (5.0));

    controller.setPunchRange (4.0, 8.0);
    REQUIRE (controller.hasPunchRange());
    REQUIRE_FALSE (controller.shouldRecordAt (3.9));
    REQUIRE (controller.shouldRecordAt (4.0));
    REQUIRE (controller.shouldRecordAt (7.999));
    REQUIRE_FALSE (controller.shouldRecordAt (8.0));
    REQUIRE (controller.takeLengthBeats() == Approx (4.0));

    controller.clearPunchRange();
    REQUIRE_FALSE (controller.hasPunchRange());
    REQUIRE (controller.shouldRecordAt (100.0));
}

TEST_CASE ("recording replace clears and overdub merges")
{
    Pattern pattern (1, 480, 4);
    REQUIRE (pattern.addNote (0, LogicalDrum::Kick));

    RecordingController controller;

    controller.beginTake (pattern, RecordMode::Replace);
    REQUIRE (pattern.notes().empty());

    REQUIRE (pattern.addNote (0, LogicalDrum::Kick));
    REQUIRE (pattern.addNote (4, LogicalDrum::Snare));

    controller.beginTake (pattern, RecordMode::Overdub);
    REQUIRE (pattern.notes().size() == 2);

    REQUIRE (controller.recordNote (pattern, 8, LogicalDrum::ClosedHat));
    REQUIRE (pattern.notes().size() == 3);
}
