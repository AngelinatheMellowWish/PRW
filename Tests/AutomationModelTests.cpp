// SPDX-License-Identifier: AGPL-3.0-or-later
#include <catch2/catch_approx.hpp>
#include <catch2/catch_test_macros.hpp>

#include "Automation/AutomationModel.h"

using namespace prw;
using Catch::Approx;

TEST_CASE ("automation interpolates points")
{
    AutomationModel model;
    AutomationLane lane;
    lane.id = "trackVolume:0";
    lane.target = AutomationTarget::TrackVolume;
    lane.trackIndex = 0;
    REQUIRE (model.addLane (lane));

    REQUIRE (model.addPoint (lane.id, 4.0, 0.0f));
    REQUIRE (model.addPoint (lane.id, 0.0, -6.0f));
    REQUIRE (model.addPoint (lane.id, 2.0, 6.0f));

    REQUIRE (model.valueAt (lane.id, -1.0, 99.0f) == Approx (-6.0f));
    REQUIRE (model.valueAt (lane.id, 0.0, 99.0f) == Approx (-6.0f));
    REQUIRE (model.valueAt (lane.id, 1.0, 99.0f) == Approx (0.0f));
    REQUIRE (model.valueAt (lane.id, 3.0, 99.0f) == Approx (3.0f));
    REQUIRE (model.valueAt (lane.id, 8.0, 99.0f) == Approx (0.0f));
    REQUIRE (model.valueAt ("missing", 1.0, 42.0f) == Approx (42.0f));
}

TEST_CASE ("automation edits and json round-trip")
{
    AutomationModel model;
    AutomationLane lane;
    lane.id = "effect:1:0:delayMs";
    lane.target = AutomationTarget::EffectParameter;
    lane.trackIndex = 1;
    lane.effectIndex = 0;
    lane.paramId = "delayMs";
    REQUIRE (model.addLane (lane));
    REQUIRE_FALSE (model.addLane (lane));

    REQUIRE (model.addPoint (lane.id, 1.0, 100.0f));
    REQUIRE (model.addPoint (lane.id, 2.0, 200.0f));
    REQUIRE (model.removePoint (lane.id, 0));
    REQUIRE_FALSE (model.removePoint (lane.id, 9));

    const auto restored = AutomationModel::fromJson (model.toJson());
    REQUIRE (restored.lanes().size() == 1);
    REQUIRE (restored.findLane (lane.id) != nullptr);
    REQUIRE (restored.valueAt (lane.id, 2.0, 0.0f) == Approx (200.0f));

    REQUIRE (model.removeLane (lane.id));
    REQUIRE (model.lanes().empty());
}
