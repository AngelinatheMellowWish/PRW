// SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include <juce_gui_basics/juce_gui_basics.h>

namespace prw {

/** Dark look-and-feel derived from Theme, adding consistent button hover,
    focus and disabled states across the standard JUCE controls. */
class PrwLookAndFeel : public juce::LookAndFeel_V4 {
public:
    PrwLookAndFeel();

    void drawButtonBackground (juce::Graphics& graphics, juce::Button& button,
                               const juce::Colour& backgroundColour,
                               bool shouldDrawButtonAsHighlighted,
                               bool shouldDrawButtonAsDown) override;
};

} // namespace prw
