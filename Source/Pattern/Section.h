// SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include <optional>
#include <vector>

#include <juce_core/juce_core.h>

namespace prw {

enum class SectionType {
    Intro,
    Verse,
    Chorus,
    Bridge,
    Fill,
    Outro,
    Custom
};

juce::String sectionTypeName (SectionType type);
std::optional<SectionType> sectionTypeFromName (const juce::String& name);

struct Section {
    juce::String id;
    juce::String name;
    SectionType type = SectionType::Custom;
    double startBeat = 0.0;
    double endBeat = 0.0;
    double intensity = 0.7;
    juce::StringArray tags;

    [[nodiscard]] bool isValid() const;
    [[nodiscard]] double lengthBeats() const;
    [[nodiscard]] juce::var toJson() const;
    static std::optional<Section> fromJson (const juce::var& json);
};

} // namespace prw
