// SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include <optional>
#include <vector>

#include "Sound/InstrumentDescriptor.h"

namespace prw {

struct StringInstrumentEntry {
    juce::String id;
    juce::String name;
    juce::String family;
    InstrumentEngine engine = InstrumentEngine::FluidSynth;
    juce::String path;
    int bank = 0;
    int preset = 0;
    juce::String license;
    bool redistributable = false;
    juce::String sourceUrl;
    juce::String sha256;
    bool optional = false;

    juce::var toJson() const;
    static std::optional<StringInstrumentEntry> fromJson (const juce::var& json);
};

/**
    License-gated string instrument catalog. In release builds only entries
    marked redistributable are offered for loading; unverified or local-only
    entries remain listed for development but are excluded.
*/
class StringCatalog {
public:
    static StringCatalog fromJson (const juce::var& json);
    static StringCatalog fromFile (const juce::File& jsonFile, juce::String& error);

    const std::vector<StringInstrumentEntry>& entries() const;
    std::vector<StringInstrumentEntry> entriesInFamily (const juce::String& family) const;
    std::vector<StringInstrumentEntry> availableForLoading (bool releaseBuild) const;

    const StringInstrumentEntry* find (const juce::String& id) const;
    bool hasAllFamilies() const;

    static juce::StringArray families();

private:
    std::vector<StringInstrumentEntry> entries_;
};

} // namespace prw
