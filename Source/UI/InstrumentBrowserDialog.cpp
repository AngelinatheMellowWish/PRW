// SPDX-License-Identifier: AGPL-3.0-or-later
#include "UI/InstrumentBrowserDialog.h"

#include "Sound/FluidSynthSource.h"
#include "UI/AppRuntime.h"
#include "UI/Localisation.h"

namespace prw {

void showInstrumentBrowserDialog (juce::Component* parent, AppRuntime& runtime)
{
    juce::ignoreUnused (parent);

    const auto trackNames = runtime.trackNames();

    if (trackNames.empty())
    {
        juce::AlertWindow::showMessageBoxAsync (juce::MessageBoxIconType::InfoIcon,
                                                tr ("Instrument Browser"),
                                                tr ("No tracks available."));
        return;
    }

    struct BrowserEntry {
        juce::String sourceName;
        juce::String path;
        int bank = 0;
        int preset = 0;
        juce::String name;
    };

    std::vector<BrowserEntry> entries;

    for (const auto& source : runtime.soundSources())
        for (const auto& preset : FluidSynthSource::listPresets (juce::File (source.path)))
            entries.push_back ({ source.name, source.path, preset.bank, preset.preset, preset.name });

    if (entries.empty())
    {
        juce::AlertWindow::showMessageBoxAsync (juce::MessageBoxIconType::InfoIcon,
                                                tr ("Instrument Browser"),
                                                tr ("No soundfont presets available."));
        return;
    }

    juce::StringArray trackItems;

    for (const auto& name : trackNames)
        trackItems.add (name.isNotEmpty() ? name : juce::String (tr ("Track")));

    juce::AlertWindow dialog (tr ("Instrument Browser"),
                              tr ("Search and apply a soundfont preset"),
                              juce::MessageBoxIconType::NoIcon);
    dialog.addComboBox ("track", trackItems, tr ("Track"));
    dialog.addTextEditor ("search", "", tr ("Search"));
    dialog.addComboBox ("preset", {}, tr ("Preset"));
    dialog.addButton (tr ("Apply"), 1, juce::KeyPress (juce::KeyPress::returnKey));
    dialog.addButton (tr ("Cancel"), 0, juce::KeyPress (juce::KeyPress::escapeKey));

    std::vector<int> filtered;

    const auto rebuild = [&dialog, &entries, &filtered] (const juce::String& filter)
    {
        auto* presetBox = dialog.getComboBoxComponent ("preset");

        if (presetBox == nullptr)
            return;

        presetBox->clear (juce::dontSendNotification);
        filtered.clear();

        for (int index = 0; index < static_cast<int> (entries.size()); ++index)
        {
            const auto& entry = entries[static_cast<std::size_t> (index)];
            const auto label = entry.sourceName + " | " + juce::String (entry.bank) + ":"
                               + juce::String (entry.preset) + "  " + entry.name;

            if (filter.isNotEmpty() && ! label.containsIgnoreCase (filter))
                continue;

            filtered.push_back (index);
            presetBox->addItem (label, static_cast<int> (filtered.size()));
        }

        if (presetBox->getNumItems() > 0)
            presetBox->setSelectedItemIndex (0, juce::dontSendNotification);
    };

    rebuild ({});

    if (auto* search = dialog.getTextEditor ("search"))
        search->onTextChange = [&dialog, &rebuild]
        {
            rebuild (dialog.getTextEditorContents ("search"));
        };

    if (dialog.runModalLoop() != 1)
        return;

    auto* trackBox = dialog.getComboBoxComponent ("track");
    auto* presetBox = dialog.getComboBoxComponent ("preset");
    const auto trackIndex = trackBox != nullptr ? trackBox->getSelectedItemIndex() : 0;
    const auto presetListIndex = presetBox != nullptr ? presetBox->getSelectedItemIndex() : -1;

    if (presetListIndex < 0 || presetListIndex >= static_cast<int> (filtered.size()))
        return;

    const auto& entry = entries[static_cast<std::size_t> (filtered[static_cast<std::size_t> (presetListIndex)])];

    juce::String error;

    if (! runtime.setTrackInstrument (trackIndex, "fluidsynth", entry.path,
                                      entry.bank, entry.preset, error))
        juce::AlertWindow::showMessageBoxAsync (juce::MessageBoxIconType::WarningIcon,
                                                tr ("Instrument Browser"),
                                                error.isNotEmpty() ? error
                                                                   : tr ("Could not load preset."));
}

} // namespace prw
