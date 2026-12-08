// SPDX-License-Identifier: AGPL-3.0-or-later
#include "UI/CatalogDialog.h"

#include "Sound/StringCatalog.h"
#include "UI/AppRuntime.h"
#include "UI/Localisation.h"

namespace prw {

void showCatalogDialog (juce::Component* parent, AppRuntime& runtime)
{
    juce::ignoreUnused (parent);

    juce::String error;
    const auto catalog = StringCatalog::fromFile (runtime.catalogFile(), error);

    if (error.isNotEmpty())
    {
        juce::AlertWindow::showMessageBoxAsync (juce::MessageBoxIconType::WarningIcon,
                                                tr ("Catalog"),
                                                error);
        return;
    }

    const auto entries = catalog.entries();
    const auto baseDirectory = runtime.catalogFile().getParentDirectory().getParentDirectory();

    int availableCount = 0;

    for (const auto& entry : entries)
        if (baseDirectory.getChildFile (entry.path).existsAsFile())
            ++availableCount;

    if (entries.empty())
    {
        juce::AlertWindow::showMessageBoxAsync (juce::MessageBoxIconType::InfoIcon,
                                                tr ("Catalog"),
                                                tr ("The instrument catalog is empty."));
        return;
    }

    const auto missingCount = static_cast<int> (entries.size()) - availableCount;

    const auto trackNames = runtime.trackNames();

    if (trackNames.empty())
        return;

    juce::StringArray trackItems;

    for (const auto& name : trackNames)
        trackItems.add (name.isNotEmpty() ? name : juce::String (tr ("Track")));

    juce::StringArray familyItems;
    familyItems.add (tr ("All"));
    familyItems.addArray (StringCatalog::families());

    juce::AlertWindow dialog (tr ("Instrument Catalog"),
                              juce::String (availableCount) + tr (" installed, ")
                                  + juce::String (missingCount)
                                  + tr (" missing. Apply on a missing entry to locate its file."),
                              juce::MessageBoxIconType::NoIcon);
    dialog.addComboBox ("track", trackItems, tr ("Track"));
    dialog.addComboBox ("family", familyItems, tr ("Family"));
    dialog.addTextEditor ("search", "", tr ("Search"));
    dialog.addComboBox ("entry", {}, tr ("Entry"));
    dialog.addButton (tr ("Apply"), 1, juce::KeyPress (juce::KeyPress::returnKey));
    dialog.addButton (tr ("Cancel"), 0, juce::KeyPress (juce::KeyPress::escapeKey));

    std::vector<int> filtered;

    const auto rebuild = [&dialog, &entries, &filtered, &baseDirectory]
    {
        auto* entryBox = dialog.getComboBoxComponent ("entry");

        if (entryBox == nullptr)
            return;

        auto* familyBox = dialog.getComboBoxComponent ("family");
        const auto family = familyBox != nullptr && familyBox->getSelectedItemIndex() > 0
                                ? familyBox->getItemText (familyBox->getSelectedItemIndex())
                                : juce::String();
        const auto search = dialog.getTextEditorContents ("search");

        entryBox->clear (juce::dontSendNotification);
        filtered.clear();

        for (int index = 0; index < static_cast<int> (entries.size()); ++index)
        {
            const auto& entry = entries[static_cast<std::size_t> (index)];

            if (family.isNotEmpty() && ! entry.family.equalsIgnoreCase (family))
                continue;

            const auto installed = baseDirectory.getChildFile (entry.path).existsAsFile();
            const auto label = entry.name + "  [" + entry.family + ", "
                               + instrumentEngineName (entry.engine) + "]"
                               + (installed ? juce::String() : juce::String (tr ("  (missing)")));

            if (search.isNotEmpty() && ! label.containsIgnoreCase (search))
                continue;

            filtered.push_back (index);
            entryBox->addItem (label, static_cast<int> (filtered.size()));
        }

        if (entryBox->getNumItems() > 0)
            entryBox->setSelectedItemIndex (0, juce::dontSendNotification);
    };

    rebuild();

    if (auto* familyBox = dialog.getComboBoxComponent ("family"))
        familyBox->onChange = [&rebuild] { rebuild(); };

    if (auto* search = dialog.getTextEditor ("search"))
        search->onTextChange = [&rebuild] { rebuild(); };

    if (dialog.runModalLoop() != 1)
        return;

    auto* trackBox = dialog.getComboBoxComponent ("track");
    auto* entryBox = dialog.getComboBoxComponent ("entry");
    const auto trackIndex = trackBox != nullptr ? trackBox->getSelectedItemIndex() : 0;
    const auto entryListIndex = entryBox != nullptr ? entryBox->getSelectedItemIndex() : -1;

    if (entryListIndex < 0 || entryListIndex >= static_cast<int> (filtered.size()))
        return;

    const auto& entry = entries[static_cast<std::size_t> (filtered[static_cast<std::size_t> (entryListIndex)])];
    auto file = baseDirectory.getChildFile (entry.path);

    if (! file.existsAsFile())
    {
        const auto extension = file.getFileExtension();
        juce::FileChooser chooser (tr ("Locate ") + file.getFileName(),
                                   file.getParentDirectory(),
                                   extension.isNotEmpty() ? "*" + extension
                                                          : juce::String ("*.*"));

        if (! chooser.browseForFileToOpen())
        {
            juce::AlertWindow::showMessageBoxAsync (
                juce::MessageBoxIconType::InfoIcon,
                tr ("Catalog"),
                tr ("No file selected.\n\nExpected:\n") + file.getFullPathName()
                    + (entry.sourceUrl.isNotEmpty() ? tr ("\n\nSource:\n") + entry.sourceUrl
                                                    : juce::String()));
            return;
        }

        file = chooser.getResult();
    }

    const auto sourceType = entry.engine == InstrumentEngine::FluidSynth ? "fluidsynth" : "sfz";
    juce::String loadError;

    if (! runtime.setTrackInstrument (trackIndex, sourceType, file.getFullPathName(),
                                      entry.bank, entry.preset, loadError))
        juce::AlertWindow::showMessageBoxAsync (juce::MessageBoxIconType::WarningIcon,
                                                tr ("Catalog"),
                                                loadError.isNotEmpty() ? loadError
                                                                       : tr ("Could not load entry."));
}

} // namespace prw
