// SPDX-License-Identifier: AGPL-3.0-or-later
#include "UI/Theme.h"

namespace prw {

juce::Colour Theme::background()
{
    return juce::Colour (0xff1a1a1a);
}

juce::Colour Theme::panel()
{
    return juce::Colour (0xff6e6e6e);
}

juce::Colour Theme::accent()
{
    return juce::Colour (0xffe8802a);
}

juce::Colour Theme::text()
{
    return juce::Colour (0xffe8e8e8);
}

juce::Colour Theme::textDim()
{
    return juce::Colour (0xff9a9a9a);
}

juce::Colour Theme::groupColour (const juce::String& group)
{
    if (group.isEmpty())
        return juce::Colours::transparentBlack;

    unsigned int hash = 0;

    for (int index = 0; index < group.length(); ++index)
        hash = hash * 31u + static_cast<unsigned int> (group[index]);

    const auto hue = static_cast<float> (hash % 360u) / 360.0f;
    return juce::Colour::fromHSV (hue, 0.55f, 0.85f, 1.0f);
}

juce::Colour Theme::trackColour (const juce::String& colour, const juce::String& group)
{
    const auto trimmed = colour.trim();

    if ((trimmed.length() == 7 || trimmed.length() == 9) && trimmed.startsWithChar ('#'))
        return juce::Colour::fromString (trimmed);

    const auto groupColour = Theme::groupColour (group);

    if (groupColour.getAlpha() > 0)
        return groupColour;

    return Theme::accent();
}

juce::Colour Theme::contrastingText (juce::Colour background)
{
    return background.getPerceivedBrightness() > 0.55f ? juce::Colours::black
                                                       : juce::Colours::white;
}

} // namespace prw
