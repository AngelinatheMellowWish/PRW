// SPDX-License-Identifier: AGPL-3.0-or-later
#include <catch2/catch_test_macros.hpp>

#include <juce_core/juce_core.h>

#include "Sound/ArticulationMapper.h"
#include "Sound/KeySwitchMap.h"

using namespace prw;

TEST_CASE ("articulation mapper maps configured keyswitches")
{
    ArticulationMapper mapper;
    mapper.keySwitches().set (Articulation::Legato, 36);

    const auto legato = mapper.keySwitchFor (Articulation::Legato);

    REQUIRE (legato.has_value());
    REQUIRE (*legato == 36);
    REQUIRE_FALSE (mapper.keySwitchFor (Articulation::Pizzicato).has_value());
}

TEST_CASE ("keyswitch notes are clamped and removable")
{
    KeySwitchMap map;
    map.set (Articulation::Staccato, 300);
    REQUIRE (map.noteFor (Articulation::Staccato).value() == 127);

    map.set (Articulation::Staccato, -5);
    REQUIRE (map.noteFor (Articulation::Staccato).value() == 0);

    map.remove (Articulation::Staccato);
    REQUIRE_FALSE (map.noteFor (Articulation::Staccato).has_value());
}

TEST_CASE ("velocity layer map respects boundaries")
{
    VelocityLayerMap map;
    map.setBoundaries ({ 63, 95 });

    REQUIRE (map.numLayers() == 3);
    REQUIRE (map.layerFor (0) == 0);
    REQUIRE (map.layerFor (63) == 0);
    REQUIRE (map.layerFor (64) == 1);
    REQUIRE (map.layerFor (95) == 1);
    REQUIRE (map.layerFor (96) == 2);
    REQUIRE (map.layerFor (127) == 2);

    map.setBoundaries ({});
    REQUIRE (map.numLayers() == 1);
    REQUIRE (map.layerFor (100) == 0);
}

TEST_CASE ("velocity layer ranges and centres are derived from boundaries")
{
    VelocityLayerMap map;
    map.setBoundaries ({ 63, 95 });

    REQUIRE (map.layerRange (0) == std::pair<int, int> { 0, 63 });
    REQUIRE (map.layerRange (1) == std::pair<int, int> { 64, 95 });
    REQUIRE (map.layerRange (2) == std::pair<int, int> { 96, 127 });

    REQUIRE (map.layerCenter (0) == 31);
    REQUIRE (map.layerCenter (1) == 79);
    REQUIRE (map.layerCenter (2) == 111);

    REQUIRE (map.layerLow (99) == 96);
    REQUIRE (map.layerHigh (-4) == 63);

    VelocityLayerMap single;
    REQUIRE (single.numLayers() == 1);
    REQUIRE (single.layerRange (0) == std::pair<int, int> { 0, 127 });
    REQUIRE (single.layerCenter (0) == 63);

    VelocityLayerMap extreme;
    extreme.setBoundaries ({ 0, 127 });
    REQUIRE (extreme.layerRange (0) == std::pair<int, int> { 0, 0 });
    REQUIRE (extreme.layerRange (1) == std::pair<int, int> { 1, 127 });
    REQUIRE (extreme.layerRange (2) == std::pair<int, int> { 127, 127 });
}

TEST_CASE ("velocity modulation blends toward the layer centre")
{
    VelocityLayerMap map;
    map.setBoundaries ({ 63, 95 });

    REQUIRE (map.modulate (10, 0.0f) == 10);
    REQUIRE (map.modulate (10, 1.0f) == 31);
    REQUIRE (map.modulate (120, 1.0f) == 111);
    REQUIRE (map.modulate (10, 0.5f) == 21);

    REQUIRE (map.modulate (0, 1.0f) == 31);
    REQUIRE (map.modulate (127, 1.0f) == 111);

    VelocityLayerMap single;
    REQUIRE (single.modulate (20, 1.0f) == 63);
    REQUIRE (single.modulate (120, 1.0f) == 63);
}

TEST_CASE ("velocity layer boundaries are sanitised")
{
    VelocityLayerMap map;
    map.setBoundaries ({ 100, 50, 50, -1, 200, 120 });

    REQUIRE (map.boundaries().size() == 3);
    REQUIRE (map.boundaries()[0] == 50);
    REQUIRE (map.boundaries()[1] == 100);
    REQUIRE (map.boundaries()[2] == 120);
}

TEST_CASE ("articulation mapper round-trips json")
{
    ArticulationMapper mapper;
    mapper.keySwitches().set (Articulation::Legato, 36);
    mapper.keySwitches().set (Articulation::Staccato, 38);
    mapper.velocityLayers().setBoundaries ({ 50, 100 });

    const auto restored = ArticulationMapper::fromJson (mapper.toJson());

    REQUIRE (restored.keySwitchFor (Articulation::Legato).value() == 36);
    REQUIRE (restored.keySwitchFor (Articulation::Staccato).value() == 38);
    REQUIRE (restored.velocityLayerFor (50) == 0);
    REQUIRE (restored.velocityLayerFor (51) == 1);
    REQUIRE (restored.velocityLayerFor (101) == 2);

    REQUIRE (articulationName (Articulation::Tremolo) == "Tremolo");
    REQUIRE (articulationFromName ("pizzicato").value() == Articulation::Pizzicato);
    REQUIRE_FALSE (articulationFromName ("unknown").has_value());
}
