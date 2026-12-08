// SPDX-License-Identifier: AGPL-3.0-or-later
#include "UI/MappingDialog.h"

#include "UI/AppRuntime.h"
#include "UI/Localisation.h"

namespace prw {

void showMappingDialog (juce::Component* parent, AppRuntime& runtime)
{
    juce::ignoreUnused (parent);

    const auto trackNames = runtime.trackNames();

    if (trackNames.empty())
        return;

    juce::StringArray trackItems;

    for (const auto& name : trackNames)
        trackItems.add (name.isNotEmpty() ? name : juce::String (tr ("Track")));

    juce::AlertWindow dialog (tr ("Keyswitch / Velocity Mapping"),
                              tr ("MIDI notes 0-127; velocity boundaries are comma separated; "
                                  "strength blends notes toward their layer centre (0-100%)"),
                              juce::MessageBoxIconType::NoIcon);
    dialog.addComboBox ("track", trackItems, tr ("Track"));
    dialog.addTextEditor ("sustain", "", tr ("Sustain"));
    dialog.addTextEditor ("legato", "", tr ("Legato"));
    dialog.addTextEditor ("staccato", "", tr ("Staccato"));
    dialog.addTextEditor ("pizzicato", "", tr ("Pizzicato"));
    dialog.addTextEditor ("tremolo", "", tr ("Tremolo"));
    dialog.addTextEditor ("layers", "", tr ("Velocity boundaries"));
    dialog.addTextEditor ("strength", "", tr ("Velocity layer strength %"));
    dialog.addButton (tr ("Apply"), 1, juce::KeyPress (juce::KeyPress::returnKey));
    dialog.addButton (tr ("Cancel"), 0, juce::KeyPress (juce::KeyPress::escapeKey));

    const auto setEditor = [&dialog] (const char* name, const juce::String& text)
    {
        if (auto* editor = dialog.getTextEditor (name))
            editor->setText (text, false);
    };

    const auto fillFromTrack = [&dialog, &runtime, &setEditor]
    {
        auto* trackBox = dialog.getComboBoxComponent ("track");

        if (trackBox == nullptr)
            return;

        const auto trackIndex = trackBox->getSelectedItemIndex();

        if (trackIndex < 0)
            return;

        setEditor ("sustain", juce::String (runtime.keySwitchForTrack (trackIndex, Articulation::Sustain)));
        setEditor ("legato", juce::String (runtime.keySwitchForTrack (trackIndex, Articulation::Legato)));
        setEditor ("staccato", juce::String (runtime.keySwitchForTrack (trackIndex, Articulation::Staccato)));
        setEditor ("pizzicato", juce::String (runtime.keySwitchForTrack (trackIndex, Articulation::Pizzicato)));
        setEditor ("tremolo", juce::String (runtime.keySwitchForTrack (trackIndex, Articulation::Tremolo)));

        juce::StringArray boundaryTokens;

        for (const auto boundary : runtime.velocityLayerBoundariesForTrack (trackIndex))
            boundaryTokens.add (juce::String (boundary));

        setEditor ("layers", boundaryTokens.joinIntoString (", "));
        setEditor ("strength", juce::String (juce::roundToInt (
                                       runtime.velocityLayerStrengthForTrack (trackIndex) * 100.0f)));
    };

    if (auto* trackBox = dialog.getComboBoxComponent ("track"))
        trackBox->onChange = fillFromTrack;

    fillFromTrack();

    if (dialog.runModalLoop() != 1)
        return;

    auto* trackBox = dialog.getComboBoxComponent ("track");
    const auto trackIndex = trackBox != nullptr ? trackBox->getSelectedItemIndex() : -1;

    if (trackIndex < 0)
        return;

    const auto applyNote = [&dialog, &runtime, trackIndex] (const char* name, Articulation articulation)
    {
        const auto value = dialog.getTextEditorContents (name).trim();

        if (value.isNotEmpty())
            runtime.setKeySwitchForTrack (trackIndex, articulation, value.getIntValue());
    };

    applyNote ("sustain", Articulation::Sustain);
    applyNote ("legato", Articulation::Legato);
    applyNote ("staccato", Articulation::Staccato);
    applyNote ("pizzicato", Articulation::Pizzicato);
    applyNote ("tremolo", Articulation::Tremolo);

    std::vector<int> boundaries;
    const auto layerText = dialog.getTextEditorContents ("layers").trim();

    if (layerText.isNotEmpty())
        for (const auto& token : juce::StringArray::fromTokens (layerText, ",; ", ""))
            if (const auto value = token.trim().getIntValue(); value >= 0 && value <= 127)
                boundaries.push_back (value);

    runtime.setVelocityLayerBoundariesForTrack (trackIndex, std::move (boundaries));

    const auto strengthText = dialog.getTextEditorContents ("strength").trim();

    if (strengthText.isNotEmpty())
        runtime.setVelocityLayerStrengthForTrack (
            trackIndex, juce::jlimit (0, 100, strengthText.getIntValue()) / 100.0f);
}

} // namespace prw
