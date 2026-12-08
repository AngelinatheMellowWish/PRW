// SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include <juce_graphics/juce_graphics.h>

namespace prw {

/** Dark Ableton-style palette with TR-909 grey panels and an orange accent. */
struct Theme {
    static juce::Colour background();
    static juce::Colour panel();
    static juce::Colour accent();
    static juce::Colour text();
    static juce::Colour textDim();
    static juce::Colour groupColour (const juce::String& group);
    static juce::Colour trackColour (const juce::String& colour, const juce::String& group);
    static juce::Colour contrastingText (juce::Colour background);
};

} // namespace prw
