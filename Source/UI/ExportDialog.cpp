// SPDX-License-Identifier: AGPL-3.0-or-later
#include "UI/ExportDialog.h"

#include "Session/EditExporter.h"
#include "UI/AppRuntime.h"
#include "UI/Localisation.h"

namespace prw {

namespace {

juce::File exportSettingsFile()
{
    return juce::File::getSpecialLocation (juce::File::userApplicationDataDirectory)
        .getChildFile ("PRW")
        .getChildFile ("export-settings.json");
}

juce::var loadExportRoot()
{
    const auto file = exportSettingsFile();

    if (! file.existsAsFile())
        return {};

    const auto parsed = juce::JSON::parse (file);
    return parsed.isObject() ? parsed : juce::var();
}

void saveExportRoot (const juce::var& root)
{
    const auto file = exportSettingsFile();
    const auto parent = file.getParentDirectory();

    if (! parent.exists())
        parent.createDirectory();

    file.replaceWithText (juce::JSON::toString (root, true));
}

class ExportTask final : public juce::ThreadWithProgressWindow {
public:
    ExportTask (AppRuntime& runtime, EditExporter::Options options)
        : juce::ThreadWithProgressWindow (tr ("Exporting..."), true, true),
          runtime_ (runtime),
          options_ (std::move (options))
    {
    }

    void run() override
    {
        setStatusMessage (tr ("Preparing export..."));

        options_.progress = [this] (double progress)
        {
            setProgress (progress);
            setStatusMessage (tr ("Exporting... ") + juce::String (juce::roundToInt (progress * 100.0)) + "%");
            return ! threadShouldExit();
        };

        succeeded_ = runtime_.exportEdit (options_, error_);
    }

    bool succeeded() const { return succeeded_; }
    const juce::String& error() const { return error_; }

private:
    AppRuntime& runtime_;
    EditExporter::Options options_;
    bool succeeded_ = false;
    juce::String error_;
};

} // namespace

void showExportDialog (juce::Component* parent, AppRuntime& runtime)
{
    juce::ignoreUnused (parent);

    juce::AlertWindow dialog (tr ("Export"), tr ("Choose export settings"),
                              juce::MessageBoxIconType::NoIcon);
    juce::StringArray trackItems;
    trackItems.add (tr ("All tracks"));

    for (const auto& name : runtime.trackNames())
        trackItems.add (name.isNotEmpty() ? name : juce::String (tr ("Track")));

    dialog.addComboBox ("format", { "WAV", "FLAC", "MIDI" }, tr ("Format"));
    dialog.addComboBox ("depth", { "16-bit", "24-bit", "32-bit" }, tr ("WAV bit depth"));
    dialog.addComboBox ("rate", { "44.1 kHz", "48 kHz", "96 kHz" }, tr ("Sample rate"));
    dialog.addComboBox ("master", { tr ("Master FX on"), tr ("Master FX off") }, tr ("Master"));
    dialog.addComboBox ("tracks", trackItems, tr ("Tracks"));
    dialog.addTextEditor ("trackList", "", tr ("Track #s (comma separated)"));
    dialog.addComboBox ("preset", { tr ("Load preset...") }, tr ("Preset"));
    dialog.addTextEditor ("presetName", "", tr ("Save as preset"));
    dialog.addTextEditor ("start", "0", tr ("Start (seconds)"));
    dialog.addTextEditor ("end", "", tr ("End (seconds, empty = full)"));
    dialog.addButton (tr ("Export"), 1, juce::KeyPress (juce::KeyPress::returnKey));
    dialog.addButton (tr ("Rename Preset"), 2);
    dialog.addButton (tr ("Delete Preset"), 3);
    dialog.addButton (tr ("Cancel"), 0, juce::KeyPress (juce::KeyPress::escapeKey));

    const auto root = loadExportRoot();
    auto* rootObject = root.getDynamicObject();
    auto* presetsObject = rootObject != nullptr
                              ? rootObject->getProperty ("presets").getDynamicObject()
                              : nullptr;
    const auto lastSettings = rootObject != nullptr && rootObject->getProperty ("last").isObject()
                                  ? rootObject->getProperty ("last")
                                  : root;

    const auto applySettings = [&dialog] (const juce::var& settings)
    {
        const auto* object = settings.getDynamicObject();

        if (object == nullptr)
            return;

        const auto applyCombo = [&dialog, object] (const char* name, const char* property)
        {
            if (auto* box = dialog.getComboBoxComponent (name))
                box->setSelectedItemIndex (
                    juce::jlimit (0, box->getNumItems() - 1,
                                  static_cast<int> (object->getProperty (property))),
                    juce::dontSendNotification);
        };

        applyCombo ("format", "format");
        applyCombo ("depth", "depth");
        applyCombo ("rate", "rate");
        applyCombo ("master", "master");
        applyCombo ("tracks", "tracks");

        if (auto* editor = dialog.getTextEditor ("start"))
            editor->setText (object->getProperty ("start").toString(), false);

        if (auto* editor = dialog.getTextEditor ("end"))
            editor->setText (object->getProperty ("end").toString(), false);

        if (auto* editor = dialog.getTextEditor ("trackList"))
            editor->setText (object->getProperty ("trackList").toString(), false);
    };

    applySettings (lastSettings);

    if (auto* presetBox = dialog.getComboBoxComponent ("preset"))
    {
        if (presetsObject != nullptr)
            for (const auto& property : presetsObject->getProperties())
                presetBox->addItem (property.name.toString(), presetBox->getNumItems() + 1);

        presetBox->setSelectedId (1, juce::dontSendNotification);
        presetBox->onChange = [presetBox, presetsObject, applySettings]
        {
            if (presetsObject == nullptr || presetBox->getSelectedId() <= 1)
                return;

            const auto name = presetBox->getItemText (presetBox->getSelectedItemIndex());
            const auto preset = presetsObject->getProperty (name);

            if (preset.isObject())
                applySettings (preset);
        };
    }

    const auto result = dialog.runModalLoop();

    if (result == 0)
        return;

    auto* presetBox = dialog.getComboBoxComponent ("preset");
    const auto selectedPreset = presetBox != nullptr && presetBox->getSelectedId() > 1
                                    ? presetBox->getItemText (presetBox->getSelectedItemIndex())
                                    : juce::String();

    if (result == 2 || result == 3)
    {
        if (selectedPreset.isEmpty() || presetsObject == nullptr)
        {
            juce::AlertWindow::showMessageBoxAsync (juce::MessageBoxIconType::WarningIcon,
                                                    tr ("Export Preset"),
                                                    tr ("Select a saved preset first."));
            return;
        }

        const auto newName = dialog.getTextEditorContents ("presetName").trim();

        if (result == 2 && newName.isEmpty())
        {
            juce::AlertWindow::showMessageBoxAsync (juce::MessageBoxIconType::WarningIcon,
                                                    tr ("Export Preset"),
                                                    tr ("Enter a new preset name."));
            return;
        }

        auto* newRoot = new juce::DynamicObject();
        newRoot->setProperty ("last", lastSettings);
        auto* newPresets = new juce::DynamicObject();

        for (const auto& property : presetsObject->getProperties())
        {
            const auto name = property.name.toString();

            if (result == 3 && name == selectedPreset)
                continue;

            if (result == 2 && name == selectedPreset)
                newPresets->setProperty (newName, property.value);
            else
                newPresets->setProperty (property.name, property.value);
        }

        newRoot->setProperty ("presets", juce::var (newPresets));
        saveExportRoot (juce::var (newRoot));
        return;
    }

    auto* formatBox = dialog.getComboBoxComponent ("format");
    auto* depthBox = dialog.getComboBoxComponent ("depth");
    auto* rateBox = dialog.getComboBoxComponent ("rate");
    auto* masterBox = dialog.getComboBoxComponent ("master");
    auto* tracksBox = dialog.getComboBoxComponent ("tracks");

    const auto formatIndex = formatBox != nullptr ? formatBox->getSelectedItemIndex() : 0;
    const auto format = formatIndex == 2
                            ? EditExporter::Format::Midi
                            : (formatIndex == 1 ? EditExporter::Format::Flac
                                                : EditExporter::Format::Wav);

    const auto depthIndex = depthBox != nullptr ? depthBox->getSelectedItemIndex() : 1;
    const auto bitDepth = depthIndex == 0 ? 16 : (depthIndex == 2 ? 32 : 24);
    const auto rateIndex = rateBox != nullptr ? rateBox->getSelectedItemIndex() : 0;
    const auto sampleRate = rateIndex == 1 ? 48000.0 : (rateIndex == 2 ? 96000.0 : 44100.0);

    const auto start = dialog.getTextEditorContents ("start").getDoubleValue();
    const auto endText = dialog.getTextEditorContents ("end").trim();
    const auto end = endText.isEmpty() ? -1.0 : endText.getDoubleValue();

    auto* savedObject = new juce::DynamicObject();
    savedObject->setProperty ("format", formatIndex);
    savedObject->setProperty ("depth", depthIndex);
    savedObject->setProperty ("rate", rateIndex);
    savedObject->setProperty ("master", masterBox != nullptr ? masterBox->getSelectedItemIndex() : 0);
    savedObject->setProperty ("tracks", tracksBox != nullptr ? tracksBox->getSelectedItemIndex() : 0);
    savedObject->setProperty ("start", dialog.getTextEditorContents ("start"));
    savedObject->setProperty ("end", dialog.getTextEditorContents ("end"));
    savedObject->setProperty ("trackList", dialog.getTextEditorContents ("trackList"));

    auto* newRoot = new juce::DynamicObject();
    newRoot->setProperty ("last", juce::var (savedObject));

    auto* newPresets = new juce::DynamicObject();

    if (presetsObject != nullptr)
        for (const auto& property : presetsObject->getProperties())
            newPresets->setProperty (property.name, property.value);

    const auto presetName = dialog.getTextEditorContents ("presetName").trim();

    if (presetName.isNotEmpty())
        newPresets->setProperty (presetName, juce::var (savedObject));

    newRoot->setProperty ("presets", juce::var (newPresets));
    saveExportRoot (juce::var (newRoot));

    const char* extension = format == EditExporter::Format::Wav
                                ? "*.wav"
                                : (format == EditExporter::Format::Flac ? "*.flac" : "*.mid");
    juce::FileChooser chooser (tr ("Export"),
                               juce::File::getSpecialLocation (juce::File::userDocumentsDirectory),
                               extension);

    if (! chooser.browseForFileToSave (true))
        return;

    auto file = chooser.getResult();

    if (format == EditExporter::Format::Wav && ! file.hasFileExtension ("wav"))
        file = file.withFileExtension ("wav");
    else if (format == EditExporter::Format::Flac && ! file.hasFileExtension ("flac"))
        file = file.withFileExtension ("flac");
    else if (format == EditExporter::Format::Midi && ! file.hasFileExtension ("mid"))
        file = file.withFileExtension ("mid");

    EditExporter::Options options;
    options.format = format;
    options.file = file;
    options.bitDepth = bitDepth;
    options.sampleRate = sampleRate;
    options.startSeconds = start;
    options.endSeconds = end;
    options.useMasterPlugins = masterBox == nullptr || masterBox->getSelectedItemIndex() == 0;

    const auto customTracks = dialog.getTextEditorContents ("trackList").trim();

    if (customTracks.isNotEmpty())
    {
        const auto tokens = juce::StringArray::fromTokens (customTracks, ",; ", "");

        for (const auto& token : tokens)
        {
            const auto number = token.trim().getIntValue();

            if (number <= 0)
                continue;

            const auto bit = runtime.renderTrackBitIndex (number - 1);

            if (bit >= 0)
                options.tracksToDo.setBit (bit);
        }
    }
    else if (tracksBox != nullptr && tracksBox->getSelectedItemIndex() > 0)
    {
        const auto bit = runtime.renderTrackBitIndex (tracksBox->getSelectedItemIndex() - 1);

        if (bit >= 0)
            options.tracksToDo.setBit (bit);
    }

    ExportTask task (runtime, options);

    if (! task.runThread())
        return;

    if (task.succeeded())
        juce::AlertWindow::showMessageBoxAsync (juce::MessageBoxIconType::InfoIcon,
                                                tr ("Export complete"),
                                                tr ("Saved to:\n") + file.getFullPathName());
    else
        juce::AlertWindow::showMessageBoxAsync (juce::MessageBoxIconType::WarningIcon,
                                                tr ("Export failed"),
                                                task.error().isNotEmpty() ? task.error()
                                                                          : tr ("Unknown error"));
}

} // namespace prw
