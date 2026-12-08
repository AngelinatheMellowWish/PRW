// SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include <optional>
#include <vector>

#include <juce_audio_basics/juce_audio_basics.h>
#include <juce_core/juce_core.h>

namespace prw {

struct ImportedMidiNote {
    int pitch = 60;
    double startBeat = 0.0;
    double lengthBeats = 1.0;
    int velocity = 100;
};

struct ImportedMidiTrack {
    juce::String name;
    int channel = 1;
    int program = 0;
    bool isDrum = false;
    std::vector<ImportedMidiNote> notes;
};

struct ImportedMidi {
    double tempoBpm = 120.0;
    double lengthBeats = 0.0;
    std::vector<ImportedMidiTrack> tracks;
};

class MidiImporter {
public:
    static std::optional<ImportedMidi> parse (const juce::File& file, juce::String& error);
};

} // namespace prw
