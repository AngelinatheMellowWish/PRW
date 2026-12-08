// SPDX-License-Identifier: AGPL-3.0-or-later
#include "UI/PrwLookAndFeel.h"

#include "UI/Theme.h"

namespace prw {

PrwLookAndFeel::PrwLookAndFeel()
{
    setColourScheme ({
        Theme::background(),   // windowBackground
        Theme::background(),   // widgetBackground
        Theme::panel(),        // menuBackground
        Theme::text(),         // outline
        Theme::text(),         // defaultText
        Theme::accent(),       // defaultFill
        Theme::text(),         // highlightedText
        Theme::accent(),       // highlightedFill
        Theme::text()          // menuText
    });

    setColour (juce::TextButton::buttonColourId, Theme::panel());
    setColour (juce::TextButton::buttonOnColourId, Theme::accent());
    setColour (juce::TextButton::textColourOffId, Theme::text());
    setColour (juce::TextButton::textColourOnId, Theme::background());

    setColour (juce::ComboBox::backgroundColourId, Theme::panel().darker (0.35f));
    setColour (juce::ComboBox::textColourId, Theme::text());
    setColour (juce::ComboBox::outlineColourId, Theme::background().withAlpha (0.7f));
    setColour (juce::ComboBox::arrowColourId, Theme::text());

    setColour (juce::PopupMenu::backgroundColourId, Theme::panel().darker (0.45f));
    setColour (juce::PopupMenu::textColourId, Theme::text());
    setColour (juce::PopupMenu::highlightedBackgroundColourId, Theme::accent());
    setColour (juce::PopupMenu::highlightedTextColourId, Theme::background());

    setColour (juce::Slider::backgroundColourId, Theme::background());
    setColour (juce::Slider::trackColourId, Theme::panel());
    setColour (juce::Slider::thumbColourId, Theme::accent());

    setColour (juce::TextEditor::backgroundColourId, Theme::background().brighter (0.08f));
    setColour (juce::TextEditor::textColourId, Theme::text());
    setColour (juce::TextEditor::outlineColourId, Theme::panel());
    setColour (juce::TextEditor::focusedOutlineColourId, Theme::accent());

    setColour (juce::AlertWindow::backgroundColourId, Theme::background());
    setColour (juce::AlertWindow::textColourId, Theme::text());
    setColour (juce::AlertWindow::outlineColourId, Theme::panel());

    setColour (juce::Label::textColourId, Theme::text());
    setColour (juce::ToggleButton::textColourId, Theme::text());
    setColour (juce::ToggleButton::tickColourId, Theme::accent());
}

void PrwLookAndFeel::drawButtonBackground (juce::Graphics& graphics, juce::Button& button,
                                           const juce::Colour& backgroundColour,
                                           bool shouldDrawButtonAsHighlighted,
                                           bool shouldDrawButtonAsDown)
{
    juce::ignoreUnused (backgroundColour);

    auto bounds = button.getLocalBounds().toFloat().reduced (0.5f);

    auto base = button.getToggleState() ? Theme::accent() : Theme::panel();

    if (! button.isEnabled())
        base = Theme::panel().withAlpha (0.35f);
    else if (shouldDrawButtonAsDown)
        base = base.brighter (0.16f);
    else if (shouldDrawButtonAsHighlighted)
        base = base.brighter (0.08f);

    graphics.setColour (base);
    graphics.fillRoundedRectangle (bounds, 3.0f);

    graphics.setColour (Theme::background().withAlpha (0.65f));
    graphics.drawRoundedRectangle (bounds, 3.0f, 1.0f);

    if (button.hasKeyboardFocus (false))
    {
        graphics.setColour (Theme::accent());
        graphics.drawRoundedRectangle (bounds.reduced (1.5f), 3.0f, 1.5f);
    }
}

} // namespace prw
