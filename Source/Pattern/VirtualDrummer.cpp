// SPDX-License-Identifier: AGPL-3.0-or-later
#include "Pattern/VirtualDrummer.h"

#include <cmath>

#include "Pattern/DrumPatternGenerator.h"

namespace prw {

namespace {

double typeIntensityMultiplier (SectionType type)
{
    switch (type)
    {
        case SectionType::Intro:   return 0.85;
        case SectionType::Verse:   return 1.0;
        case SectionType::Chorus:  return 1.25;
        case SectionType::Bridge:  return 0.9;
        case SectionType::Fill:    return 1.0;
        case SectionType::Outro:   return 0.8;
        case SectionType::Custom:  return 1.0;
    }

    return 1.0;
}

float scaledVelocity (double scale)
{
    return static_cast<float> (juce::jlimit (0.0, 1.0, scale));
}

} // namespace

double VirtualDrummer::effectiveIntensity (SectionType type,
                                           double sectionIntensity,
                                           double baseIntensity)
{
    const auto blended = 0.5 * juce::jlimit (0.0, 1.0, baseIntensity)
                         + 0.5 * juce::jlimit (0.0, 1.0, sectionIntensity);

    return juce::jlimit (0.0, 1.0, blended * typeIntensityMultiplier (type));
}

Pattern VirtualDrummer::generate (const SectionProvider& sections,
                                  double startBeat,
                                  double endBeat,
                                  const VirtualDrummerSettings& settings) const
{
    const auto stepsPerBeat = juce::jlimit (1, 16, settings.stepsPerBeat);
    const auto beatsPerBar = juce::jlimit (1, 16, settings.beatsPerBar);
    const auto stepsPerBar = stepsPerBeat * beatsPerBar;

    const bool valid = std::isfinite (startBeat) && std::isfinite (endBeat) && endBeat > startBeat;
    const auto spanBeats = valid ? endBeat - startBeat : 0.0;
    const auto bars = valid ? juce::jmax (1, static_cast<int> (std::ceil (spanBeats / beatsPerBar - 1.0e-9)))
                            : 1;

    Pattern result (bars, 480, stepsPerBeat);
    result.setBeatsPerBar (beatsPerBar);

    if (! valid)
        return result;

    DrumPatternGenerator generator;

    for (int bar = 0; bar < bars; ++bar)
    {
        const auto barStart = startBeat + bar * beatsPerBar;

        if (barStart >= endBeat - 1.0e-9)
            break;

        const auto* section = sections.sectionAt (barStart);
        const auto type = section != nullptr ? section->type : SectionType::Custom;
        const auto sectionIntensity = section != nullptr ? section->intensity : settings.baseIntensity;
        const auto intensity = effectiveIntensity (type, sectionIntensity, settings.baseIntensity);

        GenerationContext context;
        context.bars = 1;
        context.stepsPerBeat = stepsPerBeat;
        context.beatsPerBar = beatsPerBar;
        context.intensity = intensity;
        context.complexity = juce::jlimit (0.0, 1.0, settings.complexity);
        context.fillAmount = type == SectionType::Fill
                                 ? juce::jmax (settings.fillAmount, 0.9)
                                 : juce::jlimit (0.0, 1.0, settings.fillAmount);
        context.seed = settings.seed + static_cast<std::uint32_t> (bar) * 0x9E3779B9u;
        context.style = settings.style;

        const auto barPattern = generator.generate (context);
        const auto stepOffset = bar * stepsPerBar;

        for (const auto& note : barPattern.notes())
            result.addNote (stepOffset + note.step, note.drum, note.velocity,
                            note.probability, note.microOffsetBeats);

        if (type == SectionType::Chorus && stepsPerBeat >= 2)
        {
            const auto half = stepsPerBeat / 2;
            const auto openVelocity = scaledVelocity (0.5 * (0.4 + 0.6 * intensity));

            for (int beat = 0; beat < beatsPerBar; ++beat)
            {
                const auto localStep = beat * stepsPerBeat + half;
                result.addNote (stepOffset + localStep, LogicalDrum::OpenHat, openVelocity);
            }
        }
    }

    return result;
}

} // namespace prw
