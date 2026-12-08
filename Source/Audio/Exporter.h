// SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include <functional>
#include <vector>

#include <juce_audio_basics/juce_audio_basics.h>
#include <juce_core/juce_core.h>

#include "Pattern/Pattern.h"

namespace prw {

struct WavExportOptions {
    int bitDepth = 24;
    double startSeconds = 0.0;
    double lengthSeconds = -1.0;
};

struct MidiExportTrack {
    juce::String name;
    std::vector<PatternMidiEvent> events;
    int channel = 1;
};

class Exporter {
public:
    using Progress = std::function<bool (double)>;

    static bool exportWav (const juce::AudioBuffer<float>& buffer,
                           double sampleRate,
                           const juce::File& file,
                           const WavExportOptions& options,
                           juce::String& error,
                           const Progress& progress = {});

    static bool exportMidi (const std::vector<MidiExportTrack>& tracks,
                            double bpm,
                            const juce::File& file,
                            juce::String& error,
                            const Progress& progress = {});
};

} // namespace prw
