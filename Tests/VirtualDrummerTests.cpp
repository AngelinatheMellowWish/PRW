// SPDX-License-Identifier: AGPL-3.0-or-later
#include <catch2/catch_approx.hpp>
#include <catch2/catch_test_macros.hpp>

#include <juce_core/juce_core.h>

#include "Pattern/VirtualDrummer.h"

using namespace prw;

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

int countDrumInBar (const Pattern& pattern, LogicalDrum drum, int bar, int stepsPerBar)
{
    int count = 0;

    for (const auto& note : pattern.notes())
        if (note.drum == drum
            && note.step >= bar * stepsPerBar
            && note.step < (bar + 1) * stepsPerBar)
            ++count;

    return count;
}

double maxVelocityInBar (const Pattern& pattern, LogicalDrum drum, int bar, int stepsPerBar)
{
    double maximum = 0.0;

    for (const auto& note : pattern.notes())
        if (note.drum == drum
            && note.step >= bar * stepsPerBar
            && note.step < (bar + 1) * stepsPerBar)
            maximum = juce::jmax (maximum, static_cast<double> (note.velocity));

    return maximum;
}

VirtualDrummerSettings makeSettings()
{
    VirtualDrummerSettings settings;
    settings.style = DrumStyle::Rock;
    settings.stepsPerBeat = 4;
    settings.beatsPerBar = 4;
    settings.baseIntensity = 0.7;
    settings.complexity = 0.5;
    settings.fillAmount = 0.0;
    settings.seed = 42;
    return settings;
}

} // namespace

TEST_CASE ("virtual drummer raises intensity and opens hats in chorus")
{
    SectionProvider sections;
    juce::String error;

    REQUIRE (sections.addSection (makeSection ("verse", SectionType::Verse, 0.0, 4.0), error));
    REQUIRE (sections.addSection (makeSection ("chorus", SectionType::Chorus, 4.0, 8.0), error));

    const auto settings = makeSettings();
    const auto pattern = VirtualDrummer{}.generate (sections, 0.0, 8.0, settings);
    const auto stepsPerBar = settings.stepsPerBeat * settings.beatsPerBar;

    REQUIRE (pattern.getTotalSteps() == 2 * stepsPerBar);

    const auto verseSnare = maxVelocityInBar (pattern, LogicalDrum::Snare, 0, stepsPerBar);
    const auto chorusSnare = maxVelocityInBar (pattern, LogicalDrum::Snare, 1, stepsPerBar);

    REQUIRE (verseSnare > 0.0);
    REQUIRE (chorusSnare > verseSnare);

    REQUIRE (countDrumInBar (pattern, LogicalDrum::OpenHat, 0, stepsPerBar) == 0);
    REQUIRE (countDrumInBar (pattern, LogicalDrum::OpenHat, 1, stepsPerBar) > 0);
}

TEST_CASE ("virtual drummer adds fill notes in a fill section")
{
    SectionProvider plain;
    SectionProvider fill;
    juce::String error;

    REQUIRE (plain.addSection (makeSection ("custom", SectionType::Custom, 0.0, 4.0), error));
    REQUIRE (fill.addSection (makeSection ("fill", SectionType::Fill, 0.0, 4.0), error));

    const auto settings = makeSettings();
    const auto plainPattern = VirtualDrummer{}.generate (plain, 0.0, 4.0, settings);
    const auto fillPattern = VirtualDrummer{}.generate (fill, 0.0, 4.0, settings);

    REQUIRE (fillPattern.notes().size() > plainPattern.notes().size());
}

TEST_CASE ("virtual drummer is reproducible for a seed")
{
    SectionProvider sections;
    juce::String error;

    REQUIRE (sections.addSection (makeSection ("verse", SectionType::Verse, 0.0, 4.0), error));
    REQUIRE (sections.addSection (makeSection ("chorus", SectionType::Chorus, 4.0, 8.0), error));

    auto settings = makeSettings();
    VirtualDrummer drummer;

    const auto first = drummer.generate (sections, 0.0, 8.0, settings);
    const auto second = drummer.generate (sections, 0.0, 8.0, settings);

    REQUIRE (juce::JSON::toString (first.toJson()) == juce::JSON::toString (second.toJson()));

    settings.seed = 99;
    const auto third = drummer.generate (sections, 0.0, 8.0, settings);

    REQUIRE (juce::JSON::toString (first.toJson()) != juce::JSON::toString (third.toJson()));
}

TEST_CASE ("virtual drummer returns an editable pattern")
{
    SectionProvider sections;
    juce::String error;
    REQUIRE (sections.addSection (makeSection ("verse", SectionType::Verse, 0.0, 4.0), error));

    auto pattern = VirtualDrummer{}.generate (sections, 0.0, 4.0, makeSettings());

    REQUIRE (pattern.notes().size() > 0);

    for (const auto& note : pattern.notes())
    {
        REQUIRE (note.step >= 0);
        REQUIRE (note.step < pattern.getTotalSteps());
    }

    const auto before = pattern.notes().size();
    REQUIRE (pattern.addNote (0, LogicalDrum::Cowbell));
    REQUIRE (pattern.notes().size() == before + 1u);
}
