// SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include <optional>

#include <juce_core/juce_core.h>

namespace prw {

enum class InstrumentEngine {
    FluidSynth,
    Sfizz,
    Sampler
};

juce::String instrumentEngineName (InstrumentEngine engine);
std::optional<InstrumentEngine> instrumentEngineFromName (const juce::String& name);

struct InstrumentDescriptor {
    juce::String id;
    juce::String name;
    InstrumentEngine engine = InstrumentEngine::FluidSynth;
    int bank = 0;
    int preset = 0;
    juce::String sfzPath;
    int midiChannel = 1;
    juce::StringArray articulations;

    [[nodiscard]] juce::var toJson() const;
    static std::optional<InstrumentDescriptor> fromJson (const juce::var& json);
};

} // namespace prw
