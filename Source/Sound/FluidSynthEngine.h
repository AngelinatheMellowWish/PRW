// SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include "Sound/ISoundFontEngine.h"

#include <array>
#include <atomic>
#include <utility>

// Keep the FluidSynth C API out of the public wrapper header. The concrete
// pointer types are defined by <fluidsynth.h> in FluidSynthEngine.cpp.
struct _fluid_hashtable_t; // fluid_settings_t
struct _fluid_synth_t;

namespace prw {

/** Thin wrapper around a FluidSynth synthesizer.

    render() must be called on the audio thread. openBank(), selectPreset() and
    prepare() must be called from a non-audio thread, and must NOT be called
    while render() is running (stop or suspend audio first). FluidSynth's
    thread-safe API is enabled (the default), so noteOn()/noteOff() are safe
    against a concurrent render(). render() never allocates.
*/
class FluidSynthEngine final : public ISoundFontEngine {
public:
    explicit FluidSynthEngine (double sampleRate = 48000.0);
    ~FluidSynthEngine() override;

    FluidSynthEngine (const FluidSynthEngine&) = delete;
    FluidSynthEngine& operator= (const FluidSynthEngine&) = delete;

    /** Transfers ownership of the synth; used for transactional bank loading.
        Must not be called while render() is active on either instance. */
    FluidSynthEngine (FluidSynthEngine&& other) noexcept;
    FluidSynthEngine& operator= (FluidSynthEngine&& other) noexcept;

    /** True if the FluidSynth runtime can create a synthesizer. */
    static bool available();

    void prepare (double sampleRate, int maxBlockSize) override;
    [[nodiscard]] double getSampleRate() const override;

    bool openBank (const juce::File& file, juce::String& error) override;
    bool selectPreset (int midiChannel, int bank, int preset, juce::String& error) override;
    void noteOn (int midiChannel, int note, int velocity) override;
    void noteOff (int midiChannel, int note) override;
    void render (juce::AudioBuffer<float>& buffer, int startSample, int numSamples) override;

    /** Sends all-notes-off to a channel (0-15), or -1 for all channels. */
    void allNotesOff (int channel);

    /** Sends all-sounds-off to a channel (0-15), or -1 for all channels. */
    void allSoundsOff (int channel);

    /** Panic/teardown: immediately stops all sound while keeping the selected
        preset. Not for MIDI all-notes-off; use allNotesOff()/allSoundsOff(). */
    void reset();

    bool getProgram (int midiChannel, int& bank, int& preset) const;

    [[nodiscard]] bool isBankLoaded() const noexcept { return soundFontId_ >= 0; }
    [[nodiscard]] int soundFontId() const noexcept { return soundFontId_; }

private:
    void destroySynth();
    bool createSynth();

    _fluid_hashtable_t* settings_ = nullptr;
    _fluid_synth_t* synth_ = nullptr;
    juce::File bankFile_;
    double sampleRate_ = 48000.0;
    int maxBlockSize_ = 0;
    int soundFontId_ = -1;
    std::array<std::pair<int, int>, 16> programs_ {};
    std::atomic<bool> renderActive_ { false };
};

} // namespace prw
