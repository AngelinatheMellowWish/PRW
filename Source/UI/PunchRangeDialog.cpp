// SPDX-License-Identifier: AGPL-3.0-or-later
#include "UI/PunchRangeDialog.h"

#include "UI/AppRuntime.h"
#include "UI/Localisation.h"

namespace prw {

void showPunchRangeDialog (juce::Component* parent, AppRuntime& runtime)
{
    juce::ignoreUnused (parent);

    juce::AlertWindow dialog (tr ("Punch Range"), tr ("Set punch in/out in beats"),
                              juce::MessageBoxIconType::NoIcon);
    dialog.addTextEditor ("start", juce::String (runtime.punchStartBeats(), 2), tr ("Start (beats)"));
    dialog.addTextEditor ("end", juce::String (runtime.punchEndBeats(), 2), tr ("End (beats)"));
    dialog.addButton (tr ("Apply"), 1, juce::KeyPress (juce::KeyPress::returnKey));
    dialog.addButton (tr ("Cancel"), 0, juce::KeyPress (juce::KeyPress::escapeKey));

    if (dialog.runModalLoop() != 1)
        return;

    const auto start = dialog.getTextEditorContents ("start").getDoubleValue();
    const auto end = dialog.getTextEditorContents ("end").getDoubleValue();

    if (! runtime.setPunchRangeBeats (start, end))
        juce::AlertWindow::showMessageBoxAsync (juce::MessageBoxIconType::WarningIcon,
                                                tr ("Punch Range"),
                                                tr ("Start must be >= 0 and less than End."));
}

} // namespace prw
