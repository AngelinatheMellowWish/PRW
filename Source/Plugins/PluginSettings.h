// SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include <vector>

#include <juce_core/juce_core.h>

namespace prw {

/**
    Persists VST3 search folders and provides a per-user install location.
    The defaults cover the Windows shared folder, per-user Local/Roaming
    folders and an optional portable vst3/ folder next to the executable.
*/
class PluginSettings {
public:
    PluginSettings();
    explicit PluginSettings (juce::File settingsFile);

    static juce::File defaultSettingsFile();
    static juce::File commonSettingsFile();
    static juce::File userVst3Directory();
    static std::vector<juce::File> defaultDirectories();

    const std::vector<juce::File>& directories() const;
    void setDirectories (std::vector<juce::File> directories);
    void addDirectory (const juce::File& directory);

    bool autoScanOnStartup() const;
    void setAutoScanOnStartup (bool enabled);

    bool load (juce::String& error);
    bool save (juce::String& error) const;

    bool installBundle (const juce::File& source, juce::File& installed,
                        juce::String& error);
    bool installBundle (const juce::File& source, const juce::File& destinationRoot,
                        juce::File& installed, juce::String& error);

private:
    juce::File settingsFile_;
    std::vector<juce::File> directories_;
    bool autoScanOnStartup_ = true;
};

} // namespace prw
