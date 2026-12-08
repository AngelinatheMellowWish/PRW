// SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include <cstdint>
#include <juce_core/juce_core.h>

#include "Pattern/Pattern.h"

namespace prw {

enum class DrumStyle {
    FourOnFloor,
    Rock,
    Funk,
    Electronic,
    HipHop,
    Latin,
    Jazz
};

struct GenerationContext {
    int bars = 1;
    int stepsPerBeat = 4;
    int beatsPerBar = 4;
    double swingPercent = 0.0;

    double intensity = 0.7;   // 0..1
    double complexity = 0.5;  // 0..1
    double fillAmount = 0.0;  // 0..1
    std::uint32_t seed = 0;
    DrumStyle style = DrumStyle::Rock;
};

class PatternGenerator {
public:
    virtual ~PatternGenerator() = default;

    virtual juce::String getKind() const = 0;
    virtual Pattern generate (const GenerationContext& context) = 0;
};

} // namespace prw
