// SPDX-License-Identifier: AGPL-3.0-or-later
#include <catch2/catch_test_macros.hpp>
#include <catch2/catch_approx.hpp>
#include <tracktion_engine/tracktion_engine.h>
#include "Core/EngineContext.h"
#include "Audio/TransportController.h"
#include <cmath>

using Catch::Approx;

TEST_CASE("transport play and stop") {
    prw::EngineContext ctx;
    auto edit = ctx.createEdit("transport-play");
    prw::TransportController transport(*edit);

    REQUIRE_FALSE(transport.isPlaying());

    transport.play();
    REQUIRE(transport.isPlaying());

    transport.stop();
    REQUIRE_FALSE(transport.isPlaying());
}

TEST_CASE("transport tempo clamps") {
    prw::EngineContext ctx;
    auto edit = ctx.createEdit("transport-tempo");
    prw::TransportController transport(*edit);

    transport.setTempoBpm(1000.0);
    REQUIRE(transport.tempoBpm() == Approx(300.0));

    transport.setTempoBpm(-5.0);
    REQUIRE(transport.tempoBpm() == Approx(20.0));

    transport.setTempoBpm(90.0);
    REQUIRE(transport.tempoBpm() == Approx(90.0));

    transport.setTempoBpm(120.0);
    REQUIRE(transport.tempoBpm() == Approx(120.0));
}

TEST_CASE("transport position round-trip") {
    prw::EngineContext ctx;
    auto edit = ctx.createEdit("transport-position");
    prw::TransportController transport(*edit);

    transport.setTempoBpm(120.0);

    transport.setPositionSeconds(2.0);
    REQUIRE(transport.positionSeconds() == Approx(2.0).epsilon(0.001));
    REQUIRE(transport.positionBeats() == Approx(4.0).epsilon(0.001));

    transport.setPositionBeats(8.0);
    REQUIRE(transport.positionSeconds() == Approx(4.0).epsilon(0.001));

    transport.setTempoBpm(60.0);

    transport.setPositionSeconds(2.0);
    REQUIRE(transport.positionSeconds() == Approx(2.0).epsilon(0.001));
    REQUIRE(transport.positionBeats() == Approx(2.0).epsilon(0.001));

    transport.setPositionBeats(4.0);
    REQUIRE(transport.positionSeconds() == Approx(4.0).epsilon(0.001));
}

TEST_CASE("transport loop region validation") {
    prw::EngineContext ctx;
    auto edit = ctx.createEdit("transport-loop");
    prw::TransportController transport(*edit);

    REQUIRE_FALSE(transport.hasLoop());

    REQUIRE_FALSE(transport.setLoopRegion(2.0, 1.0));
    REQUIRE_FALSE(transport.hasLoop());

    REQUIRE_FALSE(transport.setLoopRegion(1.0, 1.0));
    REQUIRE_FALSE(transport.hasLoop());

    REQUIRE_FALSE(transport.setLoopRegion(-1.0, 2.0));
    REQUIRE_FALSE(transport.setLoopRegion(std::nan(""), 2.0));
    REQUIRE_FALSE(transport.hasLoop());

    REQUIRE(transport.setLoopRegion(1.0, 2.0));
    REQUIRE(transport.hasLoop());
    REQUIRE(transport.native().looping.get());
    REQUIRE(transport.loopStartSeconds() == Approx(1.0));
    REQUIRE(transport.loopEndSeconds() == Approx(2.0));

    REQUIRE_FALSE(transport.setLoopRegion(2.0, 1.0));
    REQUIRE(transport.hasLoop());
    REQUIRE(transport.loopStartSeconds() == Approx(1.0));
    REQUIRE(transport.loopEndSeconds() == Approx(2.0));

    REQUIRE_FALSE(transport.setLoopRegion(std::nan(""), 2.0));
    REQUIRE(transport.hasLoop());
    REQUIRE(transport.loopStartSeconds() == Approx(1.0));
    REQUIRE(transport.loopEndSeconds() == Approx(2.0));

    REQUIRE(transport.setLoopEnabled(false));
    REQUIRE_FALSE(transport.hasLoop());
    REQUIRE_FALSE(transport.native().looping.get());
}

TEST_CASE("transport toggles punch in/out") {
    prw::EngineContext ctx;
    auto edit = ctx.createEdit("transport-punch");
    prw::TransportController transport(*edit);

    REQUIRE_FALSE(transport.isPunchInOut());
    transport.setPunchInOut(true);
    REQUIRE(transport.isPunchInOut());
    transport.setPunchInOut(false);
    REQUIRE_FALSE(transport.isPunchInOut());
}

TEST_CASE("transport count-in modes") {
    prw::EngineContext ctx;
    auto edit = ctx.createEdit("transport-count-in");
    prw::TransportController transport(*edit);

    transport.setCountInMode(prw::CountInMode::None);
    REQUIRE(transport.countInMode() == prw::CountInMode::None);
    REQUIRE(transport.countInBeats() == 0);

    transport.setCountInMode(prw::CountInMode::OneBeat);
    REQUIRE(transport.countInMode() == prw::CountInMode::OneBeat);
    REQUIRE(transport.countInBeats() == 1);

    transport.setCountInMode(prw::CountInMode::TwoBeats);
    REQUIRE(transport.countInMode() == prw::CountInMode::TwoBeats);
    REQUIRE(transport.countInBeats() == 2);

    transport.setCountInMode(prw::CountInMode::OneBar);
    REQUIRE(transport.countInMode() == prw::CountInMode::OneBar);
    REQUIRE(transport.countInBeats() == 4);

    transport.setCountInMode(prw::CountInMode::TwoBars);
    REQUIRE(transport.countInMode() == prw::CountInMode::TwoBars);
    REQUIRE(transport.countInBeats() == 8);
}

TEST_CASE("transport toggles metronome") {
    prw::EngineContext ctx;
    auto edit = ctx.createEdit("transport-metronome");
    prw::TransportController transport(*edit);

    REQUIRE_FALSE(transport.isMetronomeEnabled());
    transport.setMetronomeEnabled(true);
    REQUIRE(transport.isMetronomeEnabled());
    transport.setMetronomeEnabled(false);
    REQUIRE_FALSE(transport.isMetronomeEnabled());
}

TEST_CASE("transport metronome volume clamps and emphasis toggles")
{
    prw::EngineContext ctx;
    auto edit = ctx.createEdit("transport-metronome-level");
    prw::TransportController transport(*edit);

    REQUIRE_FALSE(transport.metronomeEmphasis());
    transport.setMetronomeEmphasis(true);
    REQUIRE(transport.metronomeEmphasis());
    transport.setMetronomeEmphasis(false);
    REQUIRE_FALSE(transport.metronomeEmphasis());

    transport.setMetronomeVolume(0.1f);
    REQUIRE(transport.metronomeVolume() == Approx(0.2f));

    transport.setMetronomeVolume(2.0f);
    REQUIRE(transport.metronomeVolume() == Approx(1.0f));

    transport.setMetronomeVolume(0.75f);
    REQUIRE(transport.metronomeVolume() == Approx(0.75f));
}

TEST_CASE("transport metronome recording-only and output device")
{
    prw::EngineContext ctx;
    auto edit = ctx.createEdit("transport-metronome-output");
    prw::TransportController transport(*edit);

    REQUIRE_FALSE(transport.metronomeRecordingOnly());
    transport.setMetronomeRecordingOnly(true);
    REQUIRE(transport.metronomeRecordingOnly());

    transport.setMetronomeRecordingOnly(false);
    REQUIRE_FALSE(transport.metronomeRecordingOnly());

    REQUIRE(transport.isMetronomeOutputDefault());
    transport.setMetronomeOutputDevice({});
    REQUIRE(transport.isMetronomeOutputDefault());

    transport.setMetronomeOutputDevice("PRW Missing Device");
    REQUIRE(transport.isMetronomeOutputDefault());
}

TEST_CASE("transport time signature validates and round-trips")
{
    prw::EngineContext ctx;
    auto edit = ctx.createEdit("transport-time-signature");
    prw::TransportController transport(*edit);

    REQUIRE(transport.timeSignatureNumerator() == 4);
    REQUIRE(transport.timeSignatureDenominator() == 4);

    REQUIRE(transport.setTimeSignature(3, 4));
    REQUIRE(transport.timeSignatureNumerator() == 3);
    REQUIRE(transport.timeSignatureDenominator() == 4);

    REQUIRE(transport.setTimeSignature(6, 8));
    REQUIRE(transport.timeSignatureNumerator() == 6);
    REQUIRE(transport.timeSignatureDenominator() == 8);

    REQUIRE_FALSE(transport.setTimeSignature(0, 4));
    REQUIRE_FALSE(transport.setTimeSignature(4, 0));
    REQUIRE_FALSE(transport.setTimeSignature(4, 5));
    REQUIRE_FALSE(transport.setTimeSignature(33, 4));
    REQUIRE(transport.timeSignatureNumerator() == 6);
    REQUIRE(transport.timeSignatureDenominator() == 8);
}

TEST_CASE("transport punch range does not enable looping") {
    prw::EngineContext ctx;
    auto edit = ctx.createEdit("transport-punch-range");
    prw::TransportController transport(*edit);

    transport.setPunchInOut(true);
    REQUIRE(transport.setPunchRangeSeconds(1.0, 3.0));
    REQUIRE(transport.punchStartSeconds() == Approx(1.0).epsilon(0.001));
    REQUIRE(transport.punchEndSeconds() == Approx(3.0).epsilon(0.001));
    REQUIRE_FALSE(transport.hasLoop());

    REQUIRE_FALSE(transport.setPunchRangeSeconds(3.0, 1.0));
    REQUIRE_FALSE(transport.setPunchRangeSeconds(-1.0, 2.0));
}
