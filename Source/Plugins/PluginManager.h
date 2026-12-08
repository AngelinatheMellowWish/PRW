// SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include <vector>

#include <juce_core/juce_core.h>

namespace prw {

struct PluginSlot {
    juce::String id;
    juce::String name;
    juce::String manufacturer;
    juce::String fileOrIdentifier;
    juce::String format;
    bool bypassed = false;
    bool blacklisted = false;
};

class PluginManager {
public:
    bool addPlugin (const PluginSlot& slot, juce::String& error);
    bool removePlugin (const juce::String& id);
    const PluginSlot* findPlugin (const juce::String& id) const;
    PluginSlot* findPlugin (const juce::String& id);
    int size() const;
    const std::vector<PluginSlot>& plugins() const;

    bool setBypass (const juce::String& id, bool bypass);
    bool setBlacklisted (const juce::String& id, bool blacklisted);
    bool markCrashed (const juce::String& id);

    juce::var toJson() const;
    static PluginManager fromJson (const juce::var& json);

private:
    std::vector<PluginSlot> plugins_;
};

} // namespace prw
