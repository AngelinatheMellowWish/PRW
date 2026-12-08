// SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once
#include <juce_audio_basics/juce_audio_basics.h>
#include <juce_core/juce_core.h>

namespace prw {
struct InstrumentCapabilities {
    /** Number of exposed velocity layers available for selection. */
    int velocityLayers = 1;
    juce::StringArray articulations;
    bool supportsKeySwitches = false;
};

class InstrumentSource {
public:
    InstrumentSource() = default;
    virtual ~InstrumentSource() = default;

    InstrumentSource (const InstrumentSource&) = delete;
    InstrumentSource& operator= (const InstrumentSource&) = delete;
    InstrumentSource (InstrumentSource&&) = delete;
    InstrumentSource& operator= (InstrumentSource&&) = delete;

    [[nodiscard]] virtual juce::String getId() const = 0;
    [[nodiscard]] virtual bool load (const juce::File& file, juce::String& error) = 0;
    virtual void prepare (double sampleRate, int maxBlockSize) = 0;
    virtual void reset() = 0;
    virtual void handleMidi (const juce::MidiMessage& message) = 0;
    virtual void render (juce::AudioBuffer<float>& buffer, int startSample, int numSamples) = 0;

    /** Describes the source. Not safe to call from the audio thread. */
    [[nodiscard]] virtual InstrumentCapabilities capabilities() const = 0;
};
} // namespace prw
