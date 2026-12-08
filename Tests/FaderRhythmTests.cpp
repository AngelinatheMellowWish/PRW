// SPDX-License-Identifier: AGPL-3.0-or-later
#include <catch2/catch_approx.hpp>
#include <catch2/catch_test_macros.hpp>

#include <juce_core/juce_core.h>

#include "Pattern/FaderRhythm.h"

using namespace prw;
using Catch::Approx;

namespace {

const PatternStep* findNote (const Pattern& pattern, LogicalDrum drum, int step)
{
    for (const auto& note : pattern.notes())
        if (note.drum == drum && note.step == step)
            return &note;

    return nullptr;
}

} // namespace

TEST_CASE ("fader rhythm exposes twelve slots and clamps the active slot")
{
    FaderRhythm rhythm;

    REQUIRE (FaderRhythm::numSlots == 12);

    rhythm.setActiveSlot (11);
    REQUIRE (rhythm.getActiveSlot() == 11);

    rhythm.setActiveSlot (12);
    REQUIRE (rhythm.getActiveSlot() == 11);

    rhythm.setActiveSlot (-1);
    REQUIRE (rhythm.getActiveSlot() == 0);
}

TEST_CASE ("fader rhythm stores patterns per slot")
{
    FaderRhythm rhythm;

    Pattern pattern (1, 480, 4);
    REQUIRE (pattern.addNote (0, LogicalDrum::Kick));

    rhythm.setPattern (5, pattern);
    REQUIRE (rhythm.getPattern (5).notes().size() == 1);

    rhythm.setPattern (99, pattern);
    REQUIRE (rhythm.getPattern (11).notes().size() == 1);
}

TEST_CASE ("fader rhythm morph endpoints return the source slots")
{
    FaderRhythm rhythm;

    Pattern a (1, 480, 4);
    REQUIRE (a.addNote (0, LogicalDrum::Kick, 0.8f));

    Pattern b (1, 480, 4);
    REQUIRE (b.addNote (4, LogicalDrum::Snare, 0.6f));

    rhythm.setPattern (0, a);
    rhythm.setPattern (1, b);

    REQUIRE (juce::JSON::toString (rhythm.morph (0, 1, 0.0).toJson())
             == juce::JSON::toString (a.toJson()));
    REQUIRE (juce::JSON::toString (rhythm.morph (0, 1, 1.0).toJson())
             == juce::JSON::toString (b.toJson()));
}

TEST_CASE ("fader rhythm morph unions non-overlapping hits")
{
    FaderRhythm rhythm;

    Pattern a (1, 480, 4);
    REQUIRE (a.addNote (0, LogicalDrum::Kick, 0.8f));

    Pattern b (1, 480, 4);
    REQUIRE (b.addNote (4, LogicalDrum::Snare, 0.6f));

    rhythm.setPattern (0, a);
    rhythm.setPattern (1, b);

    const auto morphed = rhythm.morph (0, 1, 0.5);
    REQUIRE (morphed.notes().size() == 2);

    const auto* kick = findNote (morphed, LogicalDrum::Kick, 0);
    const auto* snare = findNote (morphed, LogicalDrum::Snare, 4);

    REQUIRE (kick != nullptr);
    REQUIRE (snare != nullptr);
    REQUIRE (kick->velocity == Approx (0.4f));
    REQUIRE (snare->velocity == Approx (0.3f));
}

TEST_CASE ("fader rhythm morph averages overlapping hits")
{
    FaderRhythm rhythm;

    Pattern a (1, 480, 4);
    REQUIRE (a.addNote (0, LogicalDrum::Kick, 0.8f));

    Pattern b (1, 480, 4);
    REQUIRE (b.addNote (0, LogicalDrum::Kick, 0.4f));

    rhythm.setPattern (0, a);
    rhythm.setPattern (1, b);

    const auto morphed = rhythm.morph (0, 1, 0.5);

    REQUIRE (morphed.notes().size() == 1);

    const auto* kick = findNote (morphed, LogicalDrum::Kick, 0);
    REQUIRE (kick != nullptr);
    REQUIRE (kick->velocity == Approx (0.6f));
}

TEST_CASE ("fader rhythm ignores a non-integral active slot in json")
{
    auto* object = new juce::DynamicObject();
    object->setProperty ("activeSlot", 3.9);

    const auto restored = FaderRhythm::fromJson (juce::var (object));

    REQUIRE (restored.getActiveSlot() == 0);
}

TEST_CASE ("fader rhythm JSON round-trips slots and active slot")
{
    FaderRhythm rhythm;

    Pattern pattern (1, 480, 4);
    REQUIRE (pattern.addNote (2, LogicalDrum::ClosedHat, 0.5f));

    rhythm.setPattern (3, pattern);
    rhythm.setActiveSlot (5);

    const auto restored = FaderRhythm::fromJson (rhythm.toJson());

    REQUIRE (restored.getActiveSlot() == 5);
    REQUIRE (restored.getPattern (3).notes().size() == 1);
    REQUIRE (restored.getPattern (3).notes()[0].drum == LogicalDrum::ClosedHat);
}
