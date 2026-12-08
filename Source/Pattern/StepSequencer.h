// SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include <juce_audio_basics/juce_audio_basics.h>
#include <random>
#include <vector>

#include "Pattern/Pattern.h"

namespace prw {

/**
    Pattern-relative render window. The half-open range is [startBeat, endBeat).
*/
struct StepRenderContext {
    double startBeat = 0.0;
    double endBeat = 0.0;
    double sampleRate = 48000.0;
    double bpm = 120.0;
};

class StepSequencer {
public:
    /**
        Convenience path for control-thread use: returns the pattern events whose
        beat lies in the half-open range [startBeat, endBeat), with probability
        evaluated against `rng`. Allocates; do not call from the audio thread.
    */
    static std::vector<PatternMidiEvent> eventsInRange (const Pattern& pattern,
                                                        const DrumKitMap& map,
                                                        double startBeat,
                                                        double endBeat,
                                                        std::mt19937& rng);

    /**
        Audio-thread renderer. The caller must pre-allocate `out`
        (e.g. `out.ensureSize (pattern.notes().size())`); this function does not
        allocate and does not clear `out`. Events are added at sample offsets
        derived from `context` (120 BPM / 48 kHz => one beat is 24000 samples).
        Invalid contexts (bpm/sampleRate <= 0 or endBeat <= startBeat) write
        nothing.
    */
    static void render (const Pattern& pattern,
                        const DrumKitMap& map,
                        const StepRenderContext& context,
                        std::mt19937& rng,
                        juce::MidiBuffer& out);
};

} // namespace prw
