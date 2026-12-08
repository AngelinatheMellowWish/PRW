// SPDX-License-Identifier: AGPL-3.0-or-later
#include <catch2/catch_approx.hpp>
#include <catch2/catch_test_macros.hpp>

#include <juce_core/juce_core.h>

#include "Pattern/AutoDrumRegion.h"

using namespace prw;
using Catch::Approx;

namespace {

Section makeSection (const juce::String& id, SectionType type,
                     double startBeat, double endBeat, double intensity = 0.5)
{
    Section section;
    section.id = id;
    section.name = id;
    section.type = type;
    section.startBeat = startBeat;
    section.endBeat = endBeat;
    section.intensity = intensity;
    return section;
}

AutoDrumRegionConfig makeConfig()
{
    AutoDrumRegionConfig config;
    config.id = "region-1";
    config.trackId = "drums";
    config.startBeat = 0.0;
    config.endBeat = 4.0;
    config.style = DrumStyle::Rock;
    config.intensity = 0.6;
    config.complexity = 0.5;
    config.fillAmount = 0.0;
    config.stepsPerBeat = 4;
    config.beatsPerBar = 4;
    config.drummerPreset = "basic-rock";
    config.seed = 42;
    config.locked = false;
    return config;
}

} // namespace

TEST_CASE ("auto drum region blocks regeneration when locked")
{
    SectionProvider sections;
    juce::String error;
    REQUIRE (sections.addSection (makeSection ("verse", SectionType::Verse, 0.0, 4.0), error));

    AutoDrumRegion region (makeConfig());
    REQUIRE (region.regenerate (sections));

    const auto before = juce::JSON::toString (region.pattern().toJson());

    region.setLocked (true);
    REQUIRE (region.isLocked());
    REQUIRE_FALSE (region.regenerate (sections));

    REQUIRE (juce::JSON::toString (region.pattern().toJson()) == before);
}

TEST_CASE ("auto drum region re-renders when unlocked intensity changes")
{
    SectionProvider sections;
    juce::String error;
    REQUIRE (sections.addSection (makeSection ("verse", SectionType::Verse, 0.0, 4.0), error));

    AutoDrumRegion region (makeConfig());
    REQUIRE (region.regenerate (sections));

    const auto before = juce::JSON::toString (region.pattern().toJson());

    auto config = region.config();
    config.intensity = 0.2;
    region.setConfig (config);

    REQUIRE (region.regenerate (sections));
    REQUIRE (juce::JSON::toString (region.pattern().toJson()) != before);
}

TEST_CASE ("auto drum region round-trips json")
{
    AutoDrumRegion region (makeConfig());

    SectionProvider sections;
    juce::String error;
    REQUIRE (sections.addSection (makeSection ("verse", SectionType::Verse, 0.0, 4.0), error));
    REQUIRE (region.regenerate (sections));
    region.setLocked (true);

    const auto restored = AutoDrumRegion::fromJson (region.toJson());

    REQUIRE (restored.config().id == "region-1");
    REQUIRE (restored.config().trackId == "drums");
    REQUIRE (restored.config().startBeat == Approx (0.0));
    REQUIRE (restored.config().endBeat == Approx (4.0));
    REQUIRE (restored.config().style == DrumStyle::Rock);
    REQUIRE (restored.config().intensity == Approx (0.6));
    REQUIRE (restored.config().seed == 42);
    REQUIRE (restored.isLocked());

    REQUIRE (juce::JSON::toString (restored.pattern().toJson())
             == juce::JSON::toString (region.pattern().toJson()));
}
