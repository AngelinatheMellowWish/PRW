// SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include <juce_core/juce_core.h>

namespace prw {

/** Persists VST3 bundles that crashed the app during scan/load.

    A pending marker is written before instantiating a plugin and removed on a
    clean return. If the app dies mid-load the marker survives, and the next
    startup promotes it into the blacklist so the same bundle is skipped.
*/
class PluginBlacklist {
public:
    PluginBlacklist();
    PluginBlacklist (juce::File blacklistFile, juce::File pendingFile);

    static PluginBlacklist& instance();
    static juce::File defaultFile();
    static juce::File defaultPendingFile();

    juce::StringArray entries() const;
    bool isBlacklisted (const juce::String& fileOrIdentifier) const;
    bool add (const juce::String& fileOrIdentifier, const juce::String& reason = {});
    void clear();

    void beginPending (const juce::String& fileOrIdentifier);
    void endPending();
    bool hasPending() const;
    bool promotePending();

    static bool matches (const juce::String& entry, const juce::String& fileOrIdentifier);
    static bool matchesAny (const juce::StringArray& entries,
                            const juce::String& fileOrIdentifier);

private:
    juce::File blacklistFile_;
    juce::File pendingFile_;
};

} // namespace prw
