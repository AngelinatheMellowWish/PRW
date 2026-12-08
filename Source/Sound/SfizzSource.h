// SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include "Sound/InstrumentSource.h"

#if PRW_HAS_SFIZZ

namespace prw {

class SfizzSource final : public InstrumentSource {
public:
    SfizzSource();
    ~SfizzSource() override;

    SfizzSource (const SfizzSource&) = delete;
    SfizzSource& operator= (const SfizzSource&) = delete;

    [[nodiscard]] juce::String getId() const override;
    [[nodiscard]] bool load (const juce::File& file, juce::String& error) override;
    void prepare (double sampleRate, int maxBlockSize) override;
    void reset() override;
    void handleMidi (const juce::MidiMessage& message) override;
    void render (juce::AudioBuffer<float>& buffer, int startSample, int numSamples) override;
    [[nodiscard]] InstrumentCapabilities capabilities() const override;

    bool isLoaded() const { return loaded_; }

private:
    void* synth_ = nullptr;
    bool loaded_ = false;
    int maxBlockSize_ = 512;
};

} // namespace prw

#endif
