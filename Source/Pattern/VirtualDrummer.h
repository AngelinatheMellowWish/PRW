// SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include <cstdint>

#include "Pattern/PatternGenerator.h"
#include "Pattern/SectionProvider.h"

namespace prw {

struct VirtualDrummerSettings {
    DrumStyle style = DrumStyle::Rock;
    int stepsPerBeat = 4;
    int beatsPerBar = 4;
    double baseIntensity = 0.7;
    double complexity = 0.5;
    double fillAmount = 0.0;
    std::uint32_t seed = 0;
};

/**
    Section-aware drummer. Generates one editable Pattern over [startBeat,
    endBeat) by feeding DrumPatternGenerator per bar with parameters derived
    from the section at that bar. Chorus sections add open hats, Fill sections
    force a fill, and the same seed always reproduces the same output.
*/
class VirtualDrummer {
public:
    Pattern generate (const SectionProvider& sections,
                      double startBeat,
                      double endBeat,
                      const VirtualDrummerSettings& settings) const;

    static double effectiveIntensity (SectionType type,
                                      double sectionIntensity,
                                      double baseIntensity);
};

} // namespace prw
