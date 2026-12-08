// SPDX-License-Identifier: AGPL-3.0-or-later
#include <catch2/catch_test_macros.hpp>
#include <tracktion_engine/tracktion_engine.h>
#include "Core/EngineContext.h"

TEST_CASE("tracktion engine creates an edit") {
    prw::EngineContext ctx;
    REQUIRE(ctx.engine() != nullptr);
    auto edit = ctx.createEdit("test");
    REQUIRE(edit != nullptr);
    REQUIRE(tracktion::engine::getAudioTracks(*edit).size() == 0);
    REQUIRE(edit->getTransport().getPosition() == tracktion::TimePosition{});
    REQUIRE(edit->tempoSequence.getBpmAt(tracktion::TimePosition{}) == 120.0);
}
