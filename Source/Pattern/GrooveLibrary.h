// SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include <optional>
#include <vector>

#include "Pattern/FaderRhythm.h"

namespace prw {

struct GroovePreset {
    juce::String name;
    juce::StringArray tags;
    FaderRhythm rhythm;

    juce::var toJson() const;
    static std::optional<GroovePreset> fromJson (const juce::var& json);
};

/**
    File-backed groove preset library. Presets are stored as
    "<legal-name>.json" inside one directory (defaults to
    %APPDATA%/PRW/Grooves). All methods are synchronous and intended for the
    message/background thread, never the audio thread.
*/
class GrooveLibrary {
public:
    explicit GrooveLibrary (juce::File directory);

    static juce::File defaultDirectory();

    const juce::File& getDirectory() const;
    juce::File getFileForName (const juce::String& name) const;

    /** Rejects empty names and existing presets with the same name. */
    bool save (const GroovePreset& preset, juce::String& error);

    std::optional<GroovePreset> load (const juce::String& name, juce::String& error) const;

    bool remove (const juce::String& name);

    /** Valid presets only; corrupt files are skipped. Sorted by name. */
    std::vector<GroovePreset> list() const;
    std::vector<GroovePreset> listByTag (const juce::String& tag) const;

    bool exportPreset (const GroovePreset& preset, const juce::File& jsonFile, juce::String& error) const;
    std::optional<GroovePreset> importPreset (const juce::File& jsonFile, juce::String& error) const;

private:
    juce::File directory_;
};

} // namespace prw
