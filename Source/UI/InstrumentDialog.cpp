// SPDX-License-Identifier: AGPL-3.0-or-later
#include "UI/InstrumentDialog.h"

#include "Sound/FluidSynthSource.h"
#include "UI/AppRuntime.h"
#include "UI/Localisation.h"

namespace prw {

void showInstrumentDialog (juce::Component* parent, AppRuntime& runtime, int initialTrack)
{
    juce::ignoreUnused (parent);

    const auto trackNames = runtime.trackNames();

    if (trackNames.empty())
    {
        juce::AlertWindow::showMessageBoxAsync (juce::MessageBoxIconType::InfoIcon,
                                                tr ("Instrument"),
                                                tr ("No tracks available."));
        return;
    }

    juce::StringArray trackItems;

    for (const auto& name : trackNames)
        trackItems.add (name.isNotEmpty() ? name : juce::String (tr ("Track")));

    const auto presets = FluidSynthSource::listPresets (juce::File (runtime.soundFontPath()));
    juce::StringArray presetItems;

    if (presets.empty())
        presetItems.add (tr ("bank 0 / preset 0"));
    else
        for (const auto& preset : presets)
            presetItems.add (juce::String (preset.bank) + ":" + juce::String (preset.preset)
                             + "  " + preset.name);

    juce::AlertWindow dialog (tr ("Instrument"), tr ("Choose an instrument per track"),
                              juce::MessageBoxIconType::NoIcon);
    dialog.addComboBox ("track", trackItems, tr ("Track"));
    dialog.addComboBox ("source", { "FluidSynth", "SFZ" }, tr ("Source"));
    dialog.addComboBox ("preset", presetItems, tr ("SF2 preset"));
    dialog.addComboBox ("articulation", { tr ("Sustain"), tr ("Legato"), tr ("Staccato"),
                                          tr ("Pizzicato"), tr ("Tremolo") },
                        tr ("Articulation"));
    dialog.addTextEditor ("path", runtime.soundFontPath(), tr ("SFZ path"));
    dialog.addButton (tr ("Apply"), 1, juce::KeyPress (juce::KeyPress::returnKey));
    dialog.addButton (tr ("Cancel"), 0, juce::KeyPress (juce::KeyPress::escapeKey));

    if (auto* trackBox = dialog.getComboBoxComponent ("track"))
        trackBox->setSelectedItemIndex (juce::jlimit (0, trackItems.size() - 1, initialTrack),
                                        juce::dontSendNotification);

    const auto applyFromTrack = [&dialog, &runtime, &presets]
    {
        auto* trackBox = dialog.getComboBoxComponent ("track");

        if (trackBox == nullptr)
            return;

        const auto index = trackBox->getSelectedItemIndex();
        const auto instruments = runtime.trackInstruments();

        if (index < 0 || index >= static_cast<int> (instruments.size()))
            return;

        const auto& info = instruments[static_cast<std::size_t> (index)];

        if (auto* sourceBox = dialog.getComboBoxComponent ("source"))
            sourceBox->setSelectedItemIndex (info.sourceType.equalsIgnoreCase ("sfz") ? 1 : 0,
                                             juce::dontSendNotification);

        if (auto* presetBox = dialog.getComboBoxComponent ("preset"))
        {
            int selected = 0;

            for (int i = 0; i < static_cast<int> (presets.size()); ++i)
                if (presets[static_cast<std::size_t> (i)].bank == info.bank
                    && presets[static_cast<std::size_t> (i)].preset == info.preset)
                    selected = i;

            presetBox->setSelectedItemIndex (
                juce::jlimit (0, presetBox->getNumItems() - 1, selected),
                juce::dontSendNotification);
        }

        if (auto* pathEditor = dialog.getTextEditor ("path"))
            pathEditor->setText (info.path, false);

        if (auto* articulationBox = dialog.getComboBoxComponent ("articulation"))
        {
            int articulationIndex = 0;

            switch (runtime.trackArticulation (index))
            {
                case Articulation::Sustain:   articulationIndex = 0; break;
                case Articulation::Legato:    articulationIndex = 1; break;
                case Articulation::Staccato:  articulationIndex = 2; break;
                case Articulation::Pizzicato: articulationIndex = 3; break;
                case Articulation::Tremolo:   articulationIndex = 4; break;
            }

            articulationBox->setSelectedItemIndex (articulationIndex, juce::dontSendNotification);
        }
    };

    if (auto* trackBox = dialog.getComboBoxComponent ("track"))
        trackBox->onChange = applyFromTrack;

    applyFromTrack();

    if (dialog.runModalLoop() != 1)
        return;

    auto* trackBox = dialog.getComboBoxComponent ("track");
    auto* sourceBox = dialog.getComboBoxComponent ("source");
    auto* presetBox = dialog.getComboBoxComponent ("preset");

    const auto trackIndex = trackBox != nullptr ? trackBox->getSelectedItemIndex() : 0;
    const auto useSfz = sourceBox != nullptr && sourceBox->getSelectedItemIndex() == 1;
    const auto presetIndex = presetBox != nullptr ? presetBox->getSelectedItemIndex() : 0;

    int bank = 0;
    int preset = 0;

    if (! useSfz && ! presets.empty())
    {
        const auto index = juce::jlimit (0, static_cast<int> (presets.size()) - 1, presetIndex);
        bank = presets[static_cast<std::size_t> (index)].bank;
        preset = presets[static_cast<std::size_t> (index)].preset;
    }

    const auto path = useSfz ? dialog.getTextEditorContents ("path").trim()
                             : runtime.soundFontPath();

    juce::String error;

    if (! runtime.setTrackInstrument (trackIndex, useSfz ? "sfz" : "fluidsynth",
                                      path, bank, preset, error))
    {
        juce::AlertWindow::showMessageBoxAsync (juce::MessageBoxIconType::WarningIcon,
                                                tr ("Instrument"),
                                                error.isNotEmpty() ? error
                                                                   : tr ("Could not load instrument."));
        return;
    }

    auto* articulationBox = dialog.getComboBoxComponent ("articulation");
    const auto articulationIndex = articulationBox != nullptr
                                       ? articulationBox->getSelectedItemIndex()
                                       : 0;

    Articulation articulation = Articulation::Sustain;

    switch (articulationIndex)
    {
        case 1: articulation = Articulation::Legato; break;
        case 2: articulation = Articulation::Staccato; break;
        case 3: articulation = Articulation::Pizzicato; break;
        case 4: articulation = Articulation::Tremolo; break;
        default: articulation = Articulation::Sustain; break;
    }

    runtime.setTrackArticulation (trackIndex, articulation);
}

} // namespace prw
