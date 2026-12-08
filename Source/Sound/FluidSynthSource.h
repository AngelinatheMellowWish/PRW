// SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include <vector>

#include "Sound/FluidSynthEngine.h"
#include "Sound/InstrumentSource.h"

namespace prw {

struct SoundFontPreset {
    int bank = 0;
    int preset = 0;
    juce::String name;
};

class FluidSynthSource final : public InstrumentSource {
public:
    FluidSynthSource() = default;
    ~FluidSynthSource() override = default;

    static std::vector<SoundFontPreset> listPresets (const juce::File& file);

    FluidSynthSource (const FluidSynthSource&) = delete;
    FluidSynthSource& operator= (const FluidSynthSource&) = delete;

    [[nodiscard]] juce::String getId() const override;
    [[nodiscard]] bool load (const juce::File& file, juce::String& error) override;
    [[nodiscard]] bool load (const juce::File& file, int bank, int preset, juce::String& error);
    void prepare (double sampleRate, int maxBlockSize) override;
    void reset() override;
    void handleMidi (const juce::MidiMessage& message) override;
    void render (juce::AudioBuffer<float>& buffer, int startSample, int numSamples) override;
    [[nodiscard]] InstrumentCapabilities capabilities() const override;

private:
    FluidSynthEngine engine_;
    int selectedChannel_ = 0;
    int selectedBank_ = 0;
    int selectedPreset_ = 0;
    double preparedSampleRate_ = 0.0;
    int preparedMaxBlockSize_ = 0;
};

} // namespace prw
