// SPDX-License-Identifier: AGPL-3.0-or-later
#include <catch2/catch_approx.hpp>
#include <catch2/catch_test_macros.hpp>

#include <random>

#include "Pattern/Pattern.h"
#include "Pattern/StepSequencer.h"

using namespace prw;
using Catch::Approx;

namespace {

Pattern makeBar (int stepsPerBeat = 4)
{
    return Pattern (1, 480, stepsPerBeat);
}

} // namespace

TEST_CASE ("step sequencer maps sixteen steps to four beats")
{
    auto pattern = makeBar();
    REQUIRE (pattern.getTotalSteps() == 16);

    for (const auto step : { 0, 4, 8, 12 })
        REQUIRE (pattern.addNote (step, LogicalDrum::Kick));

    std::mt19937 rng (7);
    const auto events = StepSequencer::eventsInRange (pattern, DrumKitMap{}, 0.0, 4.0, rng);

    REQUIRE (events.size() == 4);
    REQUIRE (events[0].beat == Approx (0.0));
    REQUIRE (events[1].beat == Approx (1.0));
    REQUIRE (events[2].beat == Approx (2.0));
    REQUIRE (events[3].beat == Approx (3.0));

    for (const auto& event : events)
        REQUIRE (event.midiNote == 36);
}

TEST_CASE ("step sequencer applies swing to odd steps")
{
    auto pattern = makeBar();
    pattern.setSwing (100.0);
    REQUIRE (pattern.addNote (1, LogicalDrum::Kick));
    REQUIRE (pattern.addNote (2, LogicalDrum::Kick));

    std::mt19937 rng (1);
    const auto events = StepSequencer::eventsInRange (pattern, DrumKitMap{}, 0.0, 4.0, rng);

    REQUIRE (events.size() == 2);
    REQUIRE (events[0].beat == Approx (0.375));
    REQUIRE (events[1].beat == Approx (0.500));
}

TEST_CASE ("step sequencer emits nothing for steps without notes")
{
    auto pattern = makeBar();
    REQUIRE (pattern.addNote (0, LogicalDrum::Kick));

    std::mt19937 rng (1);
    REQUIRE (StepSequencer::eventsInRange (pattern, DrumKitMap{}, 0.0, 4.0, rng).size() == 1);
    REQUIRE (StepSequencer::eventsInRange (pattern, DrumKitMap{}, 1.0, 4.0, rng).empty());
}

TEST_CASE ("step sequencer honours probability extremes")
{
    auto never = makeBar();

    for (int step = 0; step < never.getTotalSteps(); ++step)
        REQUIRE (never.addNote (step, LogicalDrum::Kick, 0.8f, 0.0f));

    std::mt19937 rngA (42);
    REQUIRE (StepSequencer::eventsInRange (never, DrumKitMap{}, 0.0, 4.0, rngA).empty());

    auto always = makeBar();

    for (int step = 0; step < always.getTotalSteps(); ++step)
        REQUIRE (always.addNote (step, LogicalDrum::Kick, 0.8f, 1.0f));

    std::mt19937 rngB (42);
    REQUIRE (StepSequencer::eventsInRange (always, DrumKitMap{}, 0.0, 4.0, rngB).size() == 16);
}

TEST_CASE ("step sequencer uses a half open range")
{
    Pattern pattern (2, 480, 4);
    REQUIRE (pattern.addNote (16, LogicalDrum::Kick));
    REQUIRE (pattern.addNote (0, LogicalDrum::Snare));
    REQUIRE (pattern.addNote (4, LogicalDrum::ClosedHat));

    std::mt19937 rng (3);
    REQUIRE (StepSequencer::eventsInRange (pattern, DrumKitMap{}, 0.0, 4.0, rng).size() == 2);
    REQUIRE (StepSequencer::eventsInRange (pattern, DrumKitMap{}, 0.0, 4.0001, rng).size() == 3);
    REQUIRE (StepSequencer::eventsInRange (pattern, DrumKitMap{}, 1.0, 4.0, rng).size() == 1);
}

TEST_CASE ("step sequencer maps logical drums to GM notes")
{
    auto pattern = makeBar();
    REQUIRE (pattern.addNote (0, LogicalDrum::Kick));
    REQUIRE (pattern.addNote (4, LogicalDrum::Snare));

    std::mt19937 rng (0);
    const auto events = StepSequencer::eventsInRange (pattern, DrumKitMap{}, 0.0, 4.0, rng);

    REQUIRE (events.size() == 2);
    REQUIRE (events[0].midiNote == 36);
    REQUIRE (events[1].midiNote == 38);
}

TEST_CASE ("step sequencer renders sample accurate midi")
{
    auto pattern = makeBar();
    REQUIRE (pattern.addNote (4, LogicalDrum::Kick, 0.8f));

    StepRenderContext context;
    context.startBeat = 0.0;
    context.endBeat = 4.0;
    context.sampleRate = 48000.0;
    context.bpm = 120.0;

    juce::MidiBuffer buffer;
    std::mt19937 rng (0);
    StepSequencer::render (pattern, DrumKitMap{}, context, rng, buffer);

    REQUIRE (buffer.getNumEvents() == 1);

    for (const auto metadata : buffer)
    {
        REQUIRE (metadata.samplePosition == 24000);

        const auto message = metadata.getMessage();
        REQUIRE (message.isNoteOn());
        REQUIRE (message.getNoteNumber() == 36);
        REQUIRE (message.getVelocity() == 102);
    }
}

TEST_CASE ("step sequencer is deterministic for the same seed")
{
    Pattern pattern (4, 480, 4);

    for (int step = 0; step < pattern.getTotalSteps(); ++step)
        REQUIRE (pattern.addNote (step, LogicalDrum::Kick, 0.8f, 0.5f));

    std::mt19937 a (123);
    std::mt19937 b (123);
    const auto first = StepSequencer::eventsInRange (pattern, DrumKitMap{}, 0.0, 16.0, a);
    const auto second = StepSequencer::eventsInRange (pattern, DrumKitMap{}, 0.0, 16.0, b);

    REQUIRE (first.size() == second.size());

    for (size_t i = 0; i < first.size(); ++i)
        REQUIRE (first[i].beat == Approx (second[i].beat));

    std::mt19937 c (456);
    const auto other = StepSequencer::eventsInRange (pattern, DrumKitMap{}, 0.0, 16.0, c);
    REQUIRE (other.size() <= 64);
}

TEST_CASE ("step sequencer does not advance rng for out-of-range notes")
{
    Pattern noisy (2, 480, 4);
    REQUIRE (noisy.addNote (16, LogicalDrum::Snare, 0.8f, 0.5f));
    REQUIRE (noisy.addNote (0, LogicalDrum::Kick, 0.8f, 0.5f));

    Pattern clean (2, 480, 4);
    REQUIRE (clean.addNote (0, LogicalDrum::Kick, 0.8f, 0.5f));

    std::mt19937 noisyRng (999);
    std::mt19937 cleanRng (999);

    StepSequencer::eventsInRange (noisy, DrumKitMap{}, 0.0, 4.0, noisyRng);
    StepSequencer::eventsInRange (clean, DrumKitMap{}, 0.0, 4.0, cleanRng);

    REQUIRE (noisyRng == cleanRng);
}

TEST_CASE ("step sequencer rejects invalid render contexts")
{
    auto pattern = makeBar();
    REQUIRE (pattern.addNote (0, LogicalDrum::Kick));

    juce::MidiBuffer buffer;
    std::mt19937 rng (0);

    StepRenderContext context;
    context.startBeat = 0.0;
    context.endBeat = 4.0;
    context.sampleRate = 48000.0;
    context.bpm = 0.0;
    StepSequencer::render (pattern, DrumKitMap{}, context, rng, buffer);
    REQUIRE (buffer.getNumEvents() == 0);

    context.bpm = 120.0;
    context.endBeat = context.startBeat;
    StepSequencer::render (pattern, DrumKitMap{}, context, rng, buffer);
    REQUIRE (buffer.getNumEvents() == 0);
}

TEST_CASE ("step sequencer preserves duplicate hits")
{
    auto pattern = makeBar();
    REQUIRE (pattern.addNote (0, LogicalDrum::Kick));
    REQUIRE (pattern.addNote (0, LogicalDrum::Kick));

    std::mt19937 rng (0);
    REQUIRE (StepSequencer::eventsInRange (pattern, DrumKitMap{}, 0.0, 4.0, rng).size() == 2);
}
