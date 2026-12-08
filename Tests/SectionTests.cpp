// SPDX-License-Identifier: AGPL-3.0-or-later
#include <catch2/catch_approx.hpp>
#include <catch2/catch_test_macros.hpp>

#include <cmath>
#include <limits>

#include "Pattern/Section.h"
#include "Pattern/SectionProvider.h"

using namespace prw;
using Catch::Approx;

namespace {

Section makeSection (const juce::String& id, SectionType type,
                     double startBeat, double endBeat, double intensity = 0.7)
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

} // namespace

TEST_CASE ("section validates its range")
{
    auto section = makeSection ("a", SectionType::Verse, 0.0, 4.0);

    REQUIRE (section.isValid());
    REQUIRE (section.lengthBeats() == Approx (4.0));

    section.endBeat = section.startBeat;
    REQUIRE_FALSE (section.isValid());

    section.startBeat = -1.0;
    section.endBeat = 2.0;
    REQUIRE_FALSE (section.isValid());

    section.startBeat = 0.0;
    section.endBeat = std::numeric_limits<double>::infinity();
    REQUIRE_FALSE (section.isValid());
}

TEST_CASE ("section provider rejects overlapping sections")
{
    SectionProvider provider;
    juce::String error;

    REQUIRE (provider.addSection (makeSection ("verse", SectionType::Verse, 0.0, 4.0), error));
    REQUIRE_FALSE (provider.addSection (makeSection ("chorus", SectionType::Chorus, 2.0, 6.0), error));
    REQUIRE (error.isNotEmpty());
    REQUIRE (provider.sections().size() == 1);

    REQUIRE (provider.addSection (makeSection ("chorus", SectionType::Chorus, 4.0, 8.0), error));
    REQUIRE (provider.sections().size() == 2);
}

TEST_CASE ("section provider finds the section at a beat")
{
    SectionProvider provider;
    juce::String error;

    REQUIRE (provider.addSection (makeSection ("verse", SectionType::Verse, 0.0, 4.0), error));
    REQUIRE (provider.addSection (makeSection ("chorus", SectionType::Chorus, 4.0, 8.0), error));

    REQUIRE (provider.sectionAt (0.0) != nullptr);
    REQUIRE (provider.sectionAt (0.0)->id == "verse");
    REQUIRE (provider.sectionAt (3.999)->id == "verse");
    REQUIRE (provider.sectionAt (4.0)->id == "chorus");
    REQUIRE (provider.sectionAt (8.0) == nullptr);
    REQUIRE (provider.sectionAt (-1.0) == nullptr);
    REQUIRE (provider.sectionAt (std::numeric_limits<double>::quiet_NaN()) == nullptr);
}

TEST_CASE ("section type round-trips json")
{
    auto section = makeSection ("v", SectionType::Chorus, 4.0, 8.0, 0.9);
    section.tags.add ("loud");

    const auto restored = Section::fromJson (section.toJson());

    REQUIRE (restored.has_value());
    REQUIRE (restored->id == "v");
    REQUIRE (restored->type == SectionType::Chorus);
    REQUIRE (restored->startBeat == Approx (4.0));
    REQUIRE (restored->endBeat == Approx (8.0));
    REQUIRE (restored->intensity == Approx (0.9));
    REQUIRE (restored->tags.contains ("loud"));

    REQUIRE (sectionTypeName (SectionType::Chorus) == "Chorus");
    REQUIRE (sectionTypeFromName ("chorus").value() == SectionType::Chorus);
}
