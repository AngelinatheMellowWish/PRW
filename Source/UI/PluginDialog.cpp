// SPDX-License-Identifier: AGPL-3.0-or-later
#include "UI/PluginDialog.h"

#include "Core/AppLog.h"
#include "Plugins/PluginBlacklist.h"
#include "Plugins/PluginScanner.h"
#include "Plugins/PluginSettings.h"
#include "UI/AppRuntime.h"
#include "UI/Localisation.h"
#include "UI/Theme.h"

namespace prw {

namespace {

class PluginEditorWindow final : public juce::DocumentWindow {
public:
    PluginEditorWindow (const juce::String& name, std::unique_ptr<juce::Component> editor,
                        std::function<void()> onClose)
        : juce::DocumentWindow (name, Theme::background(),
                                juce::DocumentWindow::closeButton),
          onClose_ (std::move (onClose))
    {
        setUsingNativeTitleBar (true);
        setContentOwned (editor.release(), true);
        setResizable (true, false);
        centreWithSize (getWidth(), getHeight());
        setVisible (true);
    }

    void closeButtonPressed() override
    {
        if (onClose_)
            onClose_();

        delete this;
    }

private:
    std::function<void()> onClose_;
};

class PluginScanThread final : public juce::ThreadWithProgressWindow {
public:
    PluginScanThread (const std::vector<juce::File>& directories, juce::Component* centreAround)
        : juce::ThreadWithProgressWindow (tr ("Scanning VST3 plugins"), true, true, 20000, {},
                                          centreAround),
          directories_ (directories)
    {
    }

    void run() override
    {
        plugins = PluginScanner::scanDirectoriesCached (
            directories_, [this] (double progress, const juce::String& message)
            {
                setProgress (progress);
                setStatusMessage (message);
                return ! threadShouldExit();
            });
    }

    std::vector<juce::PluginDescription> plugins;

private:
    std::vector<juce::File> directories_;
};

juce::StringArray trackNamesFor (AppRuntime& runtime)
{
    juce::StringArray items;

    for (const auto& name : runtime.trackNames())
        items.add (name.isNotEmpty() ? name : juce::String (tr ("Track")));

    return items;
}

} // namespace

void showPluginLoadDialog (juce::Component* parent, AppRuntime& runtime,
                           std::function<void()> onChanged)
{
    juce::ignoreUnused (parent);

    const auto trackItems = trackNamesFor (runtime);

    if (trackItems.isEmpty())
    {
        juce::AlertWindow::showMessageBoxAsync (juce::MessageBoxIconType::InfoIcon,
                                                "VST3", tr ("No tracks available."));
        return;
    }

    PluginSettings settings;
    std::vector<juce::PluginDescription> plugins;

    if (PluginScanner::isCacheValid (settings.directories()))
    {
        plugins = PluginScanner::scanDirectoriesCached (settings.directories());
    }
    else
    {
        PluginScanThread scanThread (settings.directories(), parent);

        if (! scanThread.runThread())
        {
            AppLog::write ("VST3 scan cancelled");
            return;
        }

        plugins = std::move (scanThread.plugins);
    }

    AppLog::write ("VST3 scan: " + juce::String (plugins.size()) + " plugin(s) in "
                   + juce::String (settings.directories().size()) + " folder(s)");

    juce::StringArray pluginItems;

    for (const auto& plugin : plugins)
    {
        juce::String label = plugin.name;

        if (plugin.manufacturerName.isNotEmpty())
            label += "  " + plugin.manufacturerName;

        label += "  [" + plugin.pluginFormatName + "]";
        pluginItems.add (label);
    }

    const auto blacklisted = PluginBlacklist::instance().entries();
    auto status = juce::String (plugins.size()) + tr (" plugin(s) in ")
                + juce::String (settings.directories().size()) + tr (" folder(s).");

    if (! blacklisted.isEmpty())
        status += juce::String (blacklisted.size()) + tr (" blacklisted after a crash.");

    juce::AlertWindow dialog (tr ("Load VST3"), status, juce::MessageBoxIconType::NoIcon);
    dialog.addComboBox ("track", trackItems, tr ("Track"));
    dialog.addComboBox ("plugin", pluginItems, tr ("Plugin"));
    dialog.addButton (tr ("Load"), 1, juce::KeyPress (juce::KeyPress::returnKey));
    dialog.addButton (tr ("Install..."), 2);
    dialog.addButton (tr ("Folders..."), 3);
    dialog.addButton (tr ("Blacklist..."), 4);
    dialog.addButton (tr ("Cancel"), 0, juce::KeyPress (juce::KeyPress::escapeKey));

    const auto result = dialog.runModalLoop();

    if (result == 2)
    {
        juce::FileChooser chooser (tr ("Select the .vst3 bundle folder"),
                                   juce::File::getSpecialLocation (
                                       juce::File::userDocumentsDirectory));

        if (! chooser.browseForDirectory())
            return;

        juce::File installed;
        juce::String error;

        if (! settings.installBundle (chooser.getResult(), installed, error))
        {
            juce::AlertWindow::showMessageBoxAsync (
                juce::MessageBoxIconType::WarningIcon, "VST3",
                error.isNotEmpty() ? error : tr ("Could not install plugin."));
            return;
        }

        AppLog::write ("VST3 installed: " + installed.getFullPathName());
        PluginScanner::clearCache();
        juce::AlertWindow::showMessageBoxAsync (
            juce::MessageBoxIconType::InfoIcon, "VST3",
            tr ("Installed to:\n") + installed.getFullPathName());
        showPluginLoadDialog (parent, runtime, onChanged);
        return;
    }

    if (result == 3)
    {
        juce::FileChooser chooser (tr ("Add a VST3 search folder"),
                                   juce::File::getSpecialLocation (
                                       juce::File::userDocumentsDirectory),
                                   {}, true, true);

        if (! chooser.browseForDirectory())
            return;

        settings.addDirectory (chooser.getResult());
        juce::String error;
        settings.save (error);

        if (error.isNotEmpty())
            juce::AlertWindow::showMessageBoxAsync (juce::MessageBoxIconType::WarningIcon,
                                                    "VST3", error);
        else
            juce::AlertWindow::showMessageBoxAsync (juce::MessageBoxIconType::InfoIcon,
                                                    "VST3", tr ("Search folder added."));

        showPluginLoadDialog (parent, runtime, onChanged);
        return;
    }

    if (result == 4)
    {
        const auto blocked = PluginBlacklist::instance().entries();

        if (blocked.isEmpty())
        {
            juce::AlertWindow::showMessageBoxAsync (juce::MessageBoxIconType::InfoIcon,
                                                    tr ("VST3 Blacklist"),
                                                    tr ("No blacklisted plugins."));
        }
        else
        {
            const auto cleared = juce::AlertWindow::showOkCancelBox (
                juce::MessageBoxIconType::QuestionIcon, tr ("VST3 Blacklist"),
                tr ("Blacklisted after a previous crash:\n\n")
                    + blocked.joinIntoString ("\n") + tr ("\n\nClear the blacklist?"),
                tr ("Clear All"), tr ("Close"));

            if (cleared)
            {
                PluginBlacklist::instance().clear();
                PluginScanner::clearCache();
                AppLog::write ("VST3 blacklist cleared");
            }
        }

        showPluginLoadDialog (parent, runtime, onChanged);
        return;
    }

    if (result != 1)
        return;

    auto* trackBox = dialog.getComboBoxComponent ("track");
    auto* pluginBox = dialog.getComboBoxComponent ("plugin");
    const auto trackIndex = trackBox != nullptr ? trackBox->getSelectedItemIndex() : -1;
    const auto pluginIndex = pluginBox != nullptr ? pluginBox->getSelectedItemIndex() : -1;

    if (trackIndex < 0 || pluginIndex < 0
        || pluginIndex >= static_cast<int> (plugins.size()))
        return;

    juce::String error;

    if (! runtime.addExternalPlugin (trackIndex, plugins[static_cast<std::size_t> (pluginIndex)],
                                     error))
    {
        juce::AlertWindow::showMessageBoxAsync (juce::MessageBoxIconType::WarningIcon,
                                                "VST3",
                                                error.isNotEmpty() ? error
                                                                   : tr ("Could not load plugin."));
    }
    else
    {
        AppLog::write ("VST3 loaded: "
                       + plugins[static_cast<std::size_t> (pluginIndex)].name
                       + " -> track " + juce::String (trackIndex));

        if (onChanged)
            onChanged();
    }
}

void showPluginManagerDialog (juce::Component* parent, AppRuntime& runtime,
                              std::function<void()> onChanged)
{
    juce::ignoreUnused (parent);

    const auto trackItems = trackNamesFor (runtime);

    if (trackItems.isEmpty())
        return;

    juce::AlertWindow dialog (tr ("Track Plugins"), tr ("External plugins on the selected track"),
                              juce::MessageBoxIconType::NoIcon);
    dialog.addComboBox ("track", trackItems, tr ("Track"));
    dialog.addComboBox ("plugin", {}, tr ("Plugin"));
    dialog.addButton (tr ("Editor"), 1);
    dialog.addButton (tr ("Bypass"), 2);
    dialog.addButton (tr ("Remove"), 3);
    dialog.addButton (tr ("Save Preset..."), 4);
    dialog.addButton (tr ("Load Preset..."), 5);
    dialog.addButton (tr ("Close"), 0, juce::KeyPress (juce::KeyPress::escapeKey));

    std::vector<AppRuntime::ExternalPluginInfo> loaded;

    const auto rebuild = [&dialog, &runtime, &loaded]
    {
        auto* trackBox = dialog.getComboBoxComponent ("track");
        auto* pluginBox = dialog.getComboBoxComponent ("plugin");

        if (trackBox == nullptr || pluginBox == nullptr)
            return;

        const auto trackIndex = trackBox->getSelectedItemIndex();
        pluginBox->clear (juce::dontSendNotification);
        loaded = runtime.externalPlugins (trackIndex);

        for (const auto& plugin : loaded)
        {
            auto label = plugin.name + "  [" + plugin.format + "]";

            if (plugin.bypassed)
                label += tr ("  (bypassed)");

            pluginBox->addItem (label, pluginBox->getNumItems() + 1);
        }

        if (pluginBox->getNumItems() > 0)
            pluginBox->setSelectedItemIndex (0, juce::dontSendNotification);
    };

    if (auto* trackBox = dialog.getComboBoxComponent ("track"))
        trackBox->onChange = [&rebuild] { rebuild(); };

    rebuild();

    if (loaded.empty())
    {
        juce::AlertWindow::showMessageBoxAsync (
            juce::MessageBoxIconType::InfoIcon,
            tr ("Track Plugins"),
            tr ("No external plugins on this track. Use VST3 to load one."));
        return;
    }

    const auto result = dialog.runModalLoop();

    if (result == 0)
        return;

    auto* trackBox = dialog.getComboBoxComponent ("track");
    auto* pluginBox = dialog.getComboBoxComponent ("plugin");
    const auto trackIndex = trackBox != nullptr ? trackBox->getSelectedItemIndex() : -1;
    const auto pluginIndex = pluginBox != nullptr ? pluginBox->getSelectedItemIndex() : -1;

    if (trackIndex < 0 || pluginIndex < 0
        || pluginIndex >= static_cast<int> (loaded.size()))
        return;

    if (result == 1)
    {
        auto editor = runtime.createExternalPluginEditor (trackIndex, pluginIndex);

        if (editor == nullptr)
        {
            juce::AlertWindow::showMessageBoxAsync (juce::MessageBoxIconType::InfoIcon,
                                                    "VST3",
                                                    tr ("This plugin has no editor."));
            return;
        }

        const auto name = loaded[static_cast<std::size_t> (pluginIndex)].name;
        new PluginEditorWindow (name, std::move (editor), onChanged);
    }
    else if (result == 2)
    {
        const auto bypassed = loaded[static_cast<std::size_t> (pluginIndex)].bypassed;
        runtime.setExternalPluginBypass (trackIndex, pluginIndex, ! bypassed);

        if (onChanged)
            onChanged();
    }
    else if (result == 3)
    {
        runtime.removeExternalPlugin (trackIndex, pluginIndex);

        if (onChanged)
            onChanged();
    }
    else if (result == 4)
    {
        juce::FileChooser chooser (
            tr ("Save VST3 preset"),
            juce::File::getSpecialLocation (juce::File::userDocumentsDirectory),
            "*.prwvstpreset;*.xml");

        if (! chooser.browseForFileToSave (true))
            return;

        const auto state = loaded[static_cast<std::size_t> (pluginIndex)].stateXml;

        if (state.isEmpty()
            || ! chooser.getResult().replaceWithText (state))
        {
            juce::AlertWindow::showMessageBoxAsync (juce::MessageBoxIconType::WarningIcon,
                                                    tr ("VST3 Preset"),
                                                    tr ("Could not save the plugin state."));
        }
    }
    else if (result == 5)
    {
        juce::FileChooser chooser (
            tr ("Load VST3 preset"),
            juce::File::getSpecialLocation (juce::File::userDocumentsDirectory),
            "*.prwvstpreset;*.xml");

        if (! chooser.browseForFileToOpen())
            return;

        juce::String error;

        if (! runtime.setExternalPluginState (
                trackIndex, pluginIndex, chooser.getResult().loadFileAsString(), error))
        {
            juce::AlertWindow::showMessageBoxAsync (juce::MessageBoxIconType::WarningIcon,
                                                    tr ("VST3 Preset"),
                                                    error.isNotEmpty() ? error
                                                                       : tr ("Could not load the preset."));
            return;
        }

        if (onChanged)
            onChanged();
    }
}

} // namespace prw
