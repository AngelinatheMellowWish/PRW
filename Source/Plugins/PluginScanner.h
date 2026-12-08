// SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include <functional>
#include <vector>

#include <juce_audio_processors/juce_audio_processors.h>

namespace prw {

class PluginScanner {
public:
    /** Reports progress in [0, 1] with a status line; return false to cancel. */
    using ScanProgress = std::function<bool (double progress, const juce::String& message)>;

    static std::vector<juce::PluginDescription>
        scanDirectory (const juce::File& directory, const ScanProgress& progress = {});

    static std::vector<juce::PluginDescription>
        scanDirectories (const std::vector<juce::File>& directories,
                         const ScanProgress& progress = {});

    /** Like scanDirectories(), but reuses the previous result until a folder changes. */
    static std::vector<juce::PluginDescription>
        scanDirectoriesCached (const std::vector<juce::File>& directories,
                               const ScanProgress& progress = {});

    /** True when the cached scan matches the current folder paths/timestamps. */
    static bool isCacheValid (const std::vector<juce::File>& directories);

    /** Drops the cached scan (e.g. after installing a new plugin). */
    static void clearCache();

    static std::vector<juce::PluginDescription> scanDefaultLocations();
};

} // namespace prw
