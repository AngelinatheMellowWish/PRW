// SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include <array>
#include <vector>

#include "Sound/InstrumentSource.h"

namespace prw {

/**
    Lightweight, self-contained SFZ region player.

    It supports a practical subset of SFZ for sampled instruments: <control>
    default_path, <region> sample/pitch_keycenter/lokey/hikey/lovel/hivel, and
    WAV samples. It is the built-in SFZ backend used until the optional sfizz
    dependency is wired in; rich opcodes (filters, SFZ EGs, keyswitches beyond
    simple regions) are not implemented.
*/
class SfzSource final : public InstrumentSource {
public:
    SfzSource() = default;
    ~SfzSource() override = default;

    SfzSource (const SfzSource&) = delete;
    SfzSource& operator= (const SfzSource&) = delete;

    [[nodiscard]] juce::String getId() const override;
    [[nodiscard]] bool load (const juce::File& file, juce::String& error) override;
    void prepare (double sampleRate, int maxBlockSize) override;
    void reset() override;
    void handleMidi (const juce::MidiMessage& message) override;
    void render (juce::AudioBuffer<float>& buffer, int startSample, int numSamples) override;
    [[nodiscard]] InstrumentCapabilities capabilities() const override;

private:
    struct Region {
        juce::AudioBuffer<float> sample;
        double sampleRate = 44100.0;
        int keyCenter = 60;
        int lowKey = 0;
        int highKey = 127;
        int lowVelocity = 0;
        int highVelocity = 127;
    };

    struct Voice {
        bool active = false;
        int note = 0;
        int region = -1;
        double position = 0.0;
        double increment = 1.0;
        float gain = 0.0f;
    };

    static constexpr int maxVoices = 32;

    void startVoice (int note, int velocity);
    void stopVoice (int note);

    std::vector<Region> regions_;
    std::array<Voice, (size_t) maxVoices> voices_{};
    double outputSampleRate_ = 48000.0;
};

} // namespace prw
