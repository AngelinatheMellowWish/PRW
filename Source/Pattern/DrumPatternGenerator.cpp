// SPDX-License-Identifier: AGPL-3.0-or-later
#include "Pattern/DrumPatternGenerator.h"

#include <cstdint>

namespace prw {

namespace {

std::uint64_t splitmix64 (std::uint64_t value)
{
    value += 0x9E3779B97F4A7C15ULL;
    value = (value ^ (value >> 30)) * 0xBF58476D1CE4E5B9ULL;
    value = (value ^ (value >> 27)) * 0x94D049BB133111EBULL;
    return value ^ (value >> 31);
}

double unitHash (std::uint32_t seed, int step, int layer)
{
    const auto hashed = splitmix64 (static_cast<std::uint64_t> (seed)
                                    ^ (static_cast<std::uint64_t> (step) * 0x9E3779B97F4A7C15ULL)
                                    ^ (static_cast<std::uint64_t> (layer) * 0xD6E8FEB86659FD93ULL));
    return static_cast<double> (hashed >> 11) * (1.0 / 9007199254740992.0);
}

float clampUnit (float value)
{
    return juce::jlimit (0.0f, 1.0f, value);
}

} // namespace

juce::String DrumPatternGenerator::getKind() const
{
    return "drum";
}

Pattern DrumPatternGenerator::generate (const GenerationContext& context)
{
    const auto bars = juce::jlimit (1, 16, context.bars);
    const auto stepsPerBeat = juce::jlimit (1, 16, context.stepsPerBeat);
    const auto beatsPerBar = juce::jlimit (1, 16, context.beatsPerBar);
    const auto intensity = juce::jlimit (0.0, 1.0, context.intensity);
    const auto complexity = juce::jlimit (0.0, 1.0, context.complexity);
    const auto fillAmount = juce::jlimit (0.0, 1.0, context.fillAmount);

    Pattern pattern (bars, 480, stepsPerBeat, context.swingPercent);
    pattern.setBeatsPerBar (beatsPerBar);

    const auto stepsPerBar = stepsPerBeat * beatsPerBar;
    const auto totalSteps = pattern.getTotalSteps();
    const auto velocityScale = static_cast<float> (0.4 + 0.6 * intensity);

    const auto add = [&pattern, velocityScale] (int step, LogicalDrum drum, float base, float accent = 1.0f)
    {
        pattern.addNote (step, drum, clampUnit (base * velocityScale * accent));
    };

    for (int bar = 0; bar < bars; ++bar)
    {
        for (int local = 0; local < stepsPerBar; ++local)
        {
            const auto step = bar * stepsPerBar + local;
            const auto beat = local / stepsPerBeat;
            const auto sub = local % stepsPerBeat;
            const bool beatStart = sub == 0;
            const bool offEighth = stepsPerBeat >= 2 && sub == stepsPerBeat / 2;
            const bool eight = stepsPerBeat >= 4 && sub % 2 == 0;

            switch (context.style)
            {
                case DrumStyle::FourOnFloor:
                    if (beatStart) add (step, LogicalDrum::Kick, 0.95f);
                    if (beat == 1 || beat == 3) add (step, LogicalDrum::Clap, 0.8f);
                    if (offEighth) add (step, LogicalDrum::ClosedHat, 0.45f);
                    break;

                case DrumStyle::Rock:
                    if ((beat == 0 || beat == 2) && beatStart) add (step, LogicalDrum::Kick, 0.9f);
                    if (beat == 1 || beat == 3) add (step, LogicalDrum::Snare, 0.85f);
                    if (offEighth) add (step, LogicalDrum::ClosedHat, 0.5f);
                    if (beat == 2 && offEighth) add (step, LogicalDrum::Kick, 0.55f);
                    break;

                case DrumStyle::Funk:
                    if (beat == 0 && beatStart) add (step, LogicalDrum::Kick, 0.9f);
                    if (beat == 2 && (beatStart || offEighth)) add (step, LogicalDrum::Kick, 0.65f);
                    if (beat == 1 || beat == 3) add (step, LogicalDrum::Snare, 0.8f);
                    if (eight) add (step, LogicalDrum::ClosedHat, 0.4f);
                    break;

                case DrumStyle::Electronic:
                    if (beatStart) add (step, LogicalDrum::Kick, 0.95f);
                    if (beat == 1 || beat == 3) add (step, LogicalDrum::Clap, 0.85f);
                    if (offEighth) add (step, LogicalDrum::OpenHat, 0.35f);
                    if (eight) add (step, LogicalDrum::ClosedHat, 0.4f);
                    break;

                case DrumStyle::HipHop:
                    if (beat == 0 && beatStart) add (step, LogicalDrum::Kick, 0.95f);
                    if (beat == 2 && beatStart) add (step, LogicalDrum::Kick, 0.85f);
                    if (beat == 3 && offEighth) add (step, LogicalDrum::Kick, 0.7f);
                    if (beat == 1 || beat == 3) add (step, LogicalDrum::Snare, 0.9f);
                    if (eight) add (step, LogicalDrum::ClosedHat, 0.4f);
                    break;

                case DrumStyle::Latin:
                    if (beat == 0 && beatStart) add (step, LogicalDrum::Kick, 0.85f);
                    if (beat == 2 && beatStart) add (step, LogicalDrum::Kick, 0.8f);
                    if ((beat == 1 && beatStart) || (beat == 3 && offEighth))
                        add (step, LogicalDrum::Rimshot, 0.55f);
                    if (beat == 1 || beat == 3) add (step, LogicalDrum::Snare, 0.45f);
                    if (eight) add (step, LogicalDrum::ClosedHat, 0.35f);
                    break;

                case DrumStyle::Jazz:
                    if (eight) add (step, LogicalDrum::Ride, 0.45f);
                    if (beat == 0 && beatStart) add (step, LogicalDrum::Kick, 0.45f);
                    if (beat == 2 && beatStart) add (step, LogicalDrum::Snare, 0.35f);
                    if (offEighth) add (step, LogicalDrum::ClosedHat, 0.3f);
                    break;
            }
        }
    }

    // Complexity layers use monotonic thresholds: raising complexity only adds
    // notes, so density never decreases.
    for (int step = 0; step < totalSteps; ++step)
    {
        if (unitHash (context.seed, step, 1) < complexity * 0.6)
            add (step, LogicalDrum::ClosedHat, 0.35f);

        if (unitHash (context.seed, step, 2) < complexity * 0.25)
            add (step, LogicalDrum::Snare, 0.28f);

        if (unitHash (context.seed, step, 3) < complexity * 0.2)
            add (step, LogicalDrum::Kick, 0.5f);
    }

    if (fillAmount > 0.0)
    {
        const auto lastBarStart = (bars - 1) * stepsPerBar;
        const auto fillStart = lastBarStart + (beatsPerBar - 1) * stepsPerBeat;

        for (int step = fillStart; step < totalSteps; ++step)
        {
            if (unitHash (context.seed, step, 4) < fillAmount)
                add (step, LogicalDrum::Snare, 0.5f);
        }
    }

    return pattern;
}

} // namespace prw
