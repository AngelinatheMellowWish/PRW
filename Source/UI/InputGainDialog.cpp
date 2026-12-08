// SPDX-License-Identifier: AGPL-3.0-or-later
#include "UI/InputGainDialog.h"

#include "UI/AppRuntime.h"
#include "UI/Localisation.h"

namespace prw {

void showInputGainDialog (juce::Component* parent, AppRuntime& runtime)
{
    juce::ignoreUnused (parent);

    juce::AlertWindow dialog (tr ("Input Gain"), tr ("Wave input gain in dB"),
                              juce::MessageBoxIconType::NoIcon);
    dialog.addTextEditor ("gain", juce::String (runtime.inputGainDb(), 1), tr ("Gain (dB)"));
    dialog.addButton (tr ("Apply"), 1, juce::KeyPress (juce::KeyPress::returnKey));
    dialog.addButton (tr ("Cancel"), 0, juce::KeyPress (juce::KeyPress::escapeKey));

    if (dialog.runModalLoop() != 1)
        return;

    const auto gain = dialog.getTextEditorContents ("gain").getDoubleValue();

    if (gain < -60.0 || gain > 24.0)
    {
        juce::AlertWindow::showMessageBoxAsync (juce::MessageBoxIconType::WarningIcon,
                                                tr ("Input Gain"),
                                                tr ("Gain must be between -60 and +24 dB."));
        return;
    }

    runtime.setInputGainDb (static_cast<float> (gain));
}

} // namespace prw
