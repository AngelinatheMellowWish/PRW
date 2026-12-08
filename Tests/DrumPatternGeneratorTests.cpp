// SPDX-License-Identifier: AGPL-3.0-or-later
#include <catch2/catch_test_macros.hpp>

#include <juce_core/juce_core.h>

#include "Pattern/DrumPatternGenerator.h"

using namespace prw;

namespace {

GenerationContext makeContext (DrumStyle style = DrumStyle::Rock)
{
    GenerationContext context;
    context.bars = 2;
    context.stepsPerBeat = 4;
    context.beatsPerBar = 4;
    context.intensity = 0.7;
    context.complexity = 0.5;
    context.fillAmount = 0.0;
    context.seed = 42;
    context.style = style;
    return context;
}

int noteCount (const Pattern& pattern)
{
    return static_cast<int> (pattern.notes().size());
}

int notesInLastBar (const Pattern& pattern, int stepsPerBar)
{
    int count = 0;

    for (const auto& note : pattern.notes())
        if (note.step >= stepsPerBar)
            ++count;

    return count;
}

double averageVelocity (const Pattern& pattern)
{
    if (pattern.notes().empty())
        return 0.0;

    double total = 0.0;

    for (const auto& note : pattern.notes())
        total += static_cast<double> (note.velocity);

    return total / static_cast<double> (pattern.notes().size());
}

} // namespace

TEST_CASE ("drum generator is deterministic for a seed")
{
    DrumPatternGenerator generator;
    auto context = makeContext();

    const auto first = generator.generate (context);
    const auto second = generator.generate (context);

    REQUIRE (juce::JSON::toString (first.toJson())
             == juce::JSON::toString (second.toJson()));

    context.seed = 7;
    const auto third = generator.generate (context);
    REQUIRE (juce::JSON::toString (first.toJson())
             != juce::JSON::toString (third.toJson()));
}

TEST_CASE ("drum generator complexity only adds notes")
{
    DrumPatternGenerator generator;
    auto context = makeContext();

    context.complexity = 0.0;
    const auto low = noteCount (generator.generate (context));

    context.complexity = 0.5;
    const auto mid = noteCount (generator.generate (context));

    context.complexity = 1.0;
    const auto high = noteCount (generator.generate (context));

    REQUIRE (low > 0);
    REQUIRE (mid >= low);
    REQUIRE (high >= mid);
    REQUIRE (high > low);
}

TEST_CASE ("drum generator intensity scales velocities")
{
    DrumPatternGenerator generator;
    auto context = makeContext();

    context.intensity = 0.2;
    const auto quiet = averageVelocity (generator.generate (context));

    context.intensity = 1.0;
    const auto loud = averageVelocity (generator.generate (context));

    REQUIRE (quiet > 0.0);
    REQUIRE (loud > quiet);
}

TEST_CASE ("drum generator fill adds notes in the last bar")
{
    DrumPatternGenerator generator;
    auto context = makeContext();
    const auto stepsPerBar = context.stepsPerBeat * context.beatsPerBar;

    context.fillAmount = 0.0;
    const auto plain = generator.generate (context);

    context.fillAmount = 1.0;
    const auto filled = generator.generate (context);

    REQUIRE (notesInLastBar (filled, stepsPerBar)
             > notesInLastBar (plain, stepsPerBar));
}

TEST_CASE ("drum generator handles one bar and three four")
{
    DrumPatternGenerator generator;
    auto context = makeContext();
    context.bars = 1;
    context.beatsPerBar = 3;

    const auto pattern = generator.generate (context);

    REQUIRE (pattern.getTotalSteps() == 12);
    REQUIRE (noteCount (pattern) > 0);

    for (const auto& note : pattern.notes())
    {
        REQUIRE (note.step >= 0);
        REQUIRE (note.step < pattern.getTotalSteps());
    }
}

TEST_CASE ("drum generator styles produce notes")
{
    DrumPatternGenerator generator;

    for (const auto style : { DrumStyle::FourOnFloor, DrumStyle::Rock, DrumStyle::Funk,
                              DrumStyle::Electronic, DrumStyle::HipHop, DrumStyle::Latin,
                              DrumStyle::Jazz })
    {
        auto context = makeContext (style);
        REQUIRE (generator.getKind() == "drum");
        REQUIRE (noteCount (generator.generate (context)) > 0);
    }
}
