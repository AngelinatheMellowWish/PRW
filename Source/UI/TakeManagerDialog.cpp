// SPDX-License-Identifier: AGPL-3.0-or-later
#include "UI/TakeManagerDialog.h"

#include "UI/AppRuntime.h"
#include "UI/Localisation.h"

namespace prw {

void showTakeManagerDialog (juce::Component* parent, AppRuntime& runtime)
{
    juce::ignoreUnused (parent);

    const auto takes = runtime.takes();

    if (takes.empty())
    {
        juce::AlertWindow::showMessageBoxAsync (juce::MessageBoxIconType::InfoIcon,
                                                tr ("Takes"),
                                                tr ("No clips or takes found."));
        return;
    }

    juce::StringArray items;

    for (int index = 0; index < static_cast<int> (takes.size()); ++index)
        items.add (juce::String (index + 1) + ". " + takes[static_cast<std::size_t> (index)].trackName
                   + " - " + takes[static_cast<std::size_t> (index)].name + " ["
                   + juce::String (takes[static_cast<std::size_t> (index)].startBeats, 2) + tr (" beats]"));

    juce::AlertWindow dialog (tr ("Takes"), tr ("Rename or delete recorded/arranged takes"),
                              juce::MessageBoxIconType::NoIcon);
    dialog.addComboBox ("take", items, tr ("Take"));
    dialog.addTextEditor ("name", takes.front().name, tr ("New name"));
    dialog.addTextEditor ("deleteList", "", tr ("Delete #s (comma separated)"));
    dialog.addButton (tr ("Rename"), 1, juce::KeyPress (juce::KeyPress::returnKey));
    dialog.addButton (tr ("Delete"), 2, juce::KeyPress (juce::KeyPress::deleteKey));
    dialog.addButton (tr ("Delete Multiple"), 4);
    dialog.addButton (tr ("Cancel"), 0, juce::KeyPress (juce::KeyPress::escapeKey));

    if (auto* takeBox = dialog.getComboBoxComponent ("take"))
    {
        takeBox->onChange = [&dialog, &takes, takeBox]
        {
            const auto index = takeBox->getSelectedItemIndex();

            if (index >= 0 && index < static_cast<int> (takes.size()))
                if (auto* editor = dialog.getTextEditor ("name"))
                    editor->setText (takes[static_cast<std::size_t> (index)].name, false);
        };
    }

    const auto result = dialog.runModalLoop();

    if (result == 0)
        return;

    if (result == 4)
    {
        const auto text = dialog.getTextEditorContents ("deleteList").trim();
        int deleted = 0;

        if (text.isNotEmpty())
        {
            const auto parts = juce::StringArray::fromTokens (text, ",; ", "");

            for (const auto& part : parts)
            {
                const auto number = part.trim().getIntValue();

                if (number <= 0 || number > static_cast<int> (takes.size()))
                    continue;

                if (runtime.deleteTake (takes[static_cast<std::size_t> (number - 1)].id))
                    ++deleted;
            }
        }

        if (deleted == 0)
            juce::AlertWindow::showMessageBoxAsync (juce::MessageBoxIconType::WarningIcon,
                                                    tr ("Takes"),
                                                    tr ("No matching takes were deleted."));

        return;
    }

    auto* takeBox = dialog.getComboBoxComponent ("take");
    const auto index = takeBox != nullptr ? takeBox->getSelectedItemIndex() : 0;

    if (index < 0 || index >= static_cast<int> (takes.size()))
        return;

    const auto& take = takes[static_cast<std::size_t> (index)];

    if (result == 2)
    {
        const auto confirmed = juce::AlertWindow::showOkCancelBox (
            juce::MessageBoxIconType::QuestionIcon,
            tr ("Delete take"),
            tr ("Delete \"{name}\"?").replace ("{name}", take.name),
            tr ("Delete"),
            tr ("Cancel"));

        if (confirmed && ! runtime.deleteTake (take.id))
            juce::AlertWindow::showMessageBoxAsync (juce::MessageBoxIconType::WarningIcon,
                                                    tr ("Takes"),
                                                    tr ("Could not delete the selected take."));

        return;
    }

    const auto newName = dialog.getTextEditorContents ("name").trim();

    if (! runtime.renameTake (take.id, newName))
        juce::AlertWindow::showMessageBoxAsync (juce::MessageBoxIconType::WarningIcon,
                                                tr ("Takes"),
                                                tr ("Could not rename the selected take."));
}

} // namespace prw
