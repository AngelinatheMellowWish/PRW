// SPDX-License-Identifier: AGPL-3.0-or-later
#include <catch2/catch_test_macros.hpp>
#include "Sound/DrumKitMap.h"

#include <array>

namespace {
constexpr int numDrums = static_cast<int> (prw::LogicalDrum::Count);

struct DrumNote { prw::LogicalDrum drum; int note; };

constexpr std::array<DrumNote, static_cast<size_t> (prw::LogicalDrum::Count)> gmDefaultTable {{
    { prw::LogicalDrum::Kick,      36 },
    { prw::LogicalDrum::Snare,     38 },
    { prw::LogicalDrum::Clap,      39 },
    { prw::LogicalDrum::ClosedHat, 42 },
    { prw::LogicalDrum::PedalHat,  44 },
    { prw::LogicalDrum::OpenHat,   46 },
    { prw::LogicalDrum::LowTom,    45 },
    { prw::LogicalDrum::MidTom,    47 },
    { prw::LogicalDrum::HighTom,   50 },
    { prw::LogicalDrum::Crash,     49 },
    { prw::LogicalDrum::Ride,      51 },
    { prw::LogicalDrum::Rimshot,   37 },
    { prw::LogicalDrum::Cowbell,   56 },
}};
}

TEST_CASE ("drum kit map exposes GM default notes", "[DrumKitMap]")
{
    prw::DrumKitMap map;

    for (const auto& entry : gmDefaultTable)
    {
        REQUIRE (map.noteFor (entry.drum) == entry.note);
        REQUIRE (prw::DrumKitMap::gmDefaultNote (entry.drum) == entry.note);
    }
}

TEST_CASE ("drum kit map looks up drums by note", "[DrumKitMap]")
{
    prw::DrumKitMap map;

    REQUIRE (map.drumFor (36) == prw::LogicalDrum::Kick);
    REQUIRE (map.drumFor (38) == prw::LogicalDrum::Snare);
    REQUIRE_FALSE (map.drumFor (999).has_value());
    REQUIRE_FALSE (map.drumFor (-1).has_value());

    for (int i = 0; i < numDrums; ++i)
        REQUIRE (map.drumFor (map.noteFor (static_cast<prw::LogicalDrum> (i)))
                 == static_cast<prw::LogicalDrum> (i));
}

TEST_CASE ("drum kit map override moves a drum", "[DrumKitMap]")
{
    prw::DrumKitMap map;

    map.setNote (prw::LogicalDrum::Kick, 35);

    REQUIRE (map.noteFor (prw::LogicalDrum::Kick) == 35);
    REQUIRE (map.drumFor (35) == prw::LogicalDrum::Kick);
    REQUIRE_FALSE (map.drumFor (36).has_value());
}

TEST_CASE ("drum kit map clearOverride restores the GM default", "[DrumKitMap]")
{
    prw::DrumKitMap map;

    map.setNote (prw::LogicalDrum::Kick, 35);
    REQUIRE (map.noteFor (prw::LogicalDrum::Kick) == 35);

    map.clearOverride (prw::LogicalDrum::Kick);

    REQUIRE (map.noteFor (prw::LogicalDrum::Kick) == 36);
    REQUIRE (map.drumFor (36) == prw::LogicalDrum::Kick);
    REQUIRE_FALSE (map.drumFor (35).has_value());
}

TEST_CASE ("drum kit map duplicate note resolves to the first drum", "[DrumKitMap]")
{
    prw::DrumKitMap map;

    map.setNote (prw::LogicalDrum::Snare, 36);

    REQUIRE (map.noteFor (prw::LogicalDrum::Snare) == 36);
    REQUIRE (map.drumFor (36) == prw::LogicalDrum::Kick);
    REQUIRE_FALSE (map.drumFor (38).has_value());
}

TEST_CASE ("drum kit map sentinel enum is inert", "[DrumKitMap]")
{
    prw::DrumKitMap map;

    REQUIRE (map.noteFor (prw::LogicalDrum::Count) == 0);
    REQUIRE (prw::DrumKitMap::gmDefaultNote (prw::LogicalDrum::Count) == 0);

    map.setNote (prw::LogicalDrum::Count, 60);
    REQUIRE_FALSE (map.drumFor (60).has_value());

    map.clearOverride (prw::LogicalDrum::Count);
    REQUIRE_FALSE (map.drumFor (60).has_value());
}

TEST_CASE ("drum kit map JSON round-trips overrides", "[DrumKitMap]")
{
    prw::DrumKitMap map;
    map.setNote (prw::LogicalDrum::Kick, 35);

    const auto restored = prw::DrumKitMap::fromJson (map.toJson());

    REQUIRE (restored.noteFor (prw::LogicalDrum::Kick) == 35);
    REQUIRE (restored.drumFor (35) == prw::LogicalDrum::Kick);
    REQUIRE_FALSE (restored.drumFor (36).has_value());

    REQUIRE (restored.noteFor (prw::LogicalDrum::Snare) == 38);
}

TEST_CASE ("drum kit map JSON ignores invalid entries", "[DrumKitMap]")
{
    const auto json = juce::JSON::parse (
        R"({ "overrides": { "Kick": 35, "Snare": 999, "Bogus": 40, "Clap": -1 } })");

    REQUIRE (json.isObject());

    const auto map = prw::DrumKitMap::fromJson (json);

    REQUIRE (map.noteFor (prw::LogicalDrum::Kick) == 35);
    REQUIRE (map.noteFor (prw::LogicalDrum::Snare) == 38);
    REQUIRE (map.noteFor (prw::LogicalDrum::Clap) == 39);
    REQUIRE (map.drumFor (36) == std::nullopt);
}

TEST_CASE ("drum kit map JSON accepts flat input", "[DrumKitMap]")
{
    const auto json = juce::JSON::parse (R"({ "Kick": 35 })");
    REQUIRE (json.isObject());

    const auto map = prw::DrumKitMap::fromJson (json);

    REQUIRE (map.noteFor (prw::LogicalDrum::Kick) == 35);
    REQUIRE_FALSE (map.drumFor (36).has_value());
}

TEST_CASE ("drum kit map JSON falls back when overrides is not an object", "[DrumKitMap]")
{
    const auto json = juce::JSON::parse (R"({ "overrides": 5, "Kick": 35 })");
    REQUIRE (json.isObject());

    const auto map = prw::DrumKitMap::fromJson (json);

    REQUIRE (map.noteFor (prw::LogicalDrum::Kick) == 35);
    REQUIRE_FALSE (map.drumFor (36).has_value());
}

TEST_CASE ("drum kit map clamps out-of-range notes", "[DrumKitMap]")
{
    prw::DrumKitMap map;

    map.setNote (prw::LogicalDrum::Kick, -1);
    REQUIRE (map.noteFor (prw::LogicalDrum::Kick) == 0);
    REQUIRE (map.drumFor (0) == prw::LogicalDrum::Kick);

    map.setNote (prw::LogicalDrum::Kick, 200);
    REQUIRE (map.noteFor (prw::LogicalDrum::Kick) == 127);
    REQUIRE (map.drumFor (127) == prw::LogicalDrum::Kick);
}

TEST_CASE ("drum kit map names round-trip", "[DrumKitMap]")
{
    for (int i = 0; i < numDrums; ++i)
    {
        const auto drum = static_cast<prw::LogicalDrum> (i);
        const auto name = prw::DrumKitMap::nameFor (drum);

        REQUIRE (name.isNotEmpty());
        REQUIRE (prw::DrumKitMap::drumFromName (name) == drum);
    }

    REQUIRE (prw::DrumKitMap::nameFor (prw::LogicalDrum::Count).isEmpty());
    REQUIRE_FALSE (prw::DrumKitMap::drumFromName ("Bogus").has_value());
}
