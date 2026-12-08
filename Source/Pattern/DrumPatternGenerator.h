// SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include "Pattern/PatternGenerator.h"

namespace prw {

/**
    Rule/seed driven drum pattern generator. The same seed and context always
    produce identical output. Complexity only adds layers (never removes base
    hits), so note density is monotonic in complexity. Intensity scales
    velocities. A positive fillAmount adds fills in the last bar.
*/
class DrumPatternGenerator : public PatternGenerator {
public:
    juce::String getKind() const override;
    Pattern generate (const GenerationContext& context) override;
};

} // namespace prw
