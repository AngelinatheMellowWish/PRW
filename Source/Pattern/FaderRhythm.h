// SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include <array>

#include "Pattern/Pattern.h"

namespace prw {

/**
    Twelve-slot fader rhythm. Slot 0..11 are selected by the fader; morph()
    blends two slots (union of hits, overlapping hits averaged) for the
    in-between positions.
*/
class FaderRhythm {
public:
    static constexpr int numSlots = 12;

    FaderRhythm();

    void setPattern (int slot, const Pattern& pattern);
    const Pattern& getPattern (int slot) const;

    /** Clamped to [0, numSlots - 1]. */
    void setActiveSlot (int slot);
    int getActiveSlot() const;

    /**
        t <= 0 returns slot A, t >= 1 returns slot B. In between, the result is
        the union of A and B; A-only hits scale by (1 - t), B-only by t, and
        overlapping hits average their velocity/probability/offset.
    */
    Pattern morph (int slotA, int slotB, double t) const;

    juce::var toJson() const;
    static FaderRhythm fromJson (const juce::var& json);

private:
    static int clampSlot (int slot);

    std::array<Pattern, (size_t) numSlots> slots_{};
    int activeSlot_ = 0;
};

} // namespace prw
