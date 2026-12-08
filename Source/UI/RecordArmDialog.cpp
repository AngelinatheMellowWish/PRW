// SPDX-License-Identifier: AGPL-3.0-or-later
#include "UI/RecordArmDialog.h"

#include "UI/AppRuntime.h"
#include "UI/Localisation.h"

namespace prw {

void showRecordArmDialog (juce::Component* parent, AppRuntime& runtime)
{
    juce::ignoreUnused (parent);

    juce::StringArray tokens;

    for (const auto index : runtime.armedTracks())
        tokens.add (juce::String (index + 1));

    juce::AlertWindow dialog (tr ("Record Arm"),
                              tr ("Track numbers separated by commas (empty = all tracks)"),
                              juce::MessageBoxIconType::NoIcon);
    dialog.addTextEditor ("tracks", tokens.joinIntoString (", "), tr ("Armed tracks"));
    dialog.addButton (tr ("Apply"), 1, juce::KeyPress (juce::KeyPress::returnKey));
    dialog.addButton (tr ("Cancel"), 0, juce::KeyPress (juce::KeyPress::escapeKey));

    if (dialog.runModalLoop() != 1)
        return;

    const auto text = dialog.getTextEditorContents ("tracks").trim();
    std::vector<int> indices;

    if (text.isNotEmpty())
    {
        const auto parts = juce::StringArray::fromTokens (text, ",; ", "");

        for (const auto& part : parts)
        {
            const auto number = part.trim().getIntValue();

            if (number > 0)
                indices.push_back (number - 1);
        }
    }

    runtime.setArmedTracks (indices);
}

} // namespace prw
