// SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once
#include <juce_audio_basics/juce_audio_basics.h>
#include <juce_core/juce_core.h>

namespace prw {
class ISoundFontEngine {
public:
    virtual ~ISoundFontEngine() = default;
    virtual void prepare (double sampleRate, int maxBlockSize) = 0;
    virtual double getSampleRate() const = 0;
    virtual bool openBank (const juce::File& file, juce::String& error) = 0;
    virtual bool selectPreset (int midiChannel, int bank, int preset, juce::String& error) = 0;
    virtual void noteOn (int midiChannel, int note, int velocity) = 0;
    virtual void noteOff (int midiChannel, int note) = 0;
    virtual void render (juce::AudioBuffer<float>& buffer, int startSample, int numSamples) = 0;
};
}
