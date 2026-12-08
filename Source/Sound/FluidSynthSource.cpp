// SPDX-License-Identifier: AGPL-3.0-or-later
#include "Sound/FluidSynthSource.h"

#include <fluidsynth.h>

#include <cmath>
#include <utility>

namespace prw {

namespace {

std::pair<int, int> firstAvailablePreset (const juce::File& file)
{
    auto* settings = new_fluid_settings();
    if (settings == nullptr)
        return { -1, -1 };

    auto* synth = new_fluid_synth (settings);
    if (synth == nullptr)
    {
        delete_fluid_settings (settings);
        return { -1, -1 };
    }

    std::pair<int, int> result { -1, -1 };
    const int soundFontId = fluid_synth_sfload (synth, file.getFullPathName().toRawUTF8(), 1);

    if (soundFontId >= 0)
    {
        if (auto* sfont = fluid_synth_get_sfont (synth, 0))
        {
            fluid_sfont_iteration_start (sfont);
            if (auto* preset = fluid_sfont_iteration_next (sfont))
                result = { fluid_preset_get_banknum (preset), fluid_preset_get_num (preset) };
        }
    }

    delete_fluid_synth (synth);
    delete_fluid_settings (settings);
    return result;
}

int midiChannelIndex (const juce::MidiMessage& message)
{
    return juce::jlimit (0, 15, message.getChannel() - 1);
}

} // namespace

std::vector<SoundFontPreset> FluidSynthSource::listPresets (const juce::File& file)
{
    std::vector<SoundFontPreset> presets;

    if (! file.existsAsFile())
        return presets;

    auto* settings = new_fluid_settings();
    if (settings == nullptr)
        return presets;

    auto* synth = new_fluid_synth (settings);
    if (synth == nullptr)
    {
        delete_fluid_settings (settings);
        return presets;
    }

    if (fluid_synth_sfload (synth, file.getFullPathName().toRawUTF8(), 1) >= 0)
    {
        for (int sfontIndex = 0;; ++sfontIndex)
        {
            auto* sfont = fluid_synth_get_sfont (synth, sfontIndex);

            if (sfont == nullptr)
                break;

            fluid_sfont_iteration_start (sfont);

            while (auto* preset = fluid_sfont_iteration_next (sfont))
                presets.push_back ({ fluid_preset_get_banknum (preset),
                                     fluid_preset_get_num (preset),
                                     juce::String (fluid_preset_get_name (preset)) });
        }
    }

    delete_fluid_synth (synth);
    delete_fluid_settings (settings);
    return presets;
}

juce::String FluidSynthSource::getId() const
{
    return "fluidsynth.sf2";
}

bool FluidSynthSource::load (const juce::File& file, juce::String& error)
{
    return load (file, 0, 0, error);
}

bool FluidSynthSource::load (const juce::File& file, int bank, int preset, juce::String& error)
{
    // Load into a staging engine first so a failure never discards the
    // instrument that is currently loaded (transactional load).
    FluidSynthEngine staging;

    if (! staging.openBank (file, error))
        return false;

    int chosenBank = bank;
    int chosenPreset = preset;

    if (! staging.selectPreset (0, bank, preset, error))
    {
        const juce::String originalError = error;
        const auto [fallbackBank, fallbackPreset] = firstAvailablePreset (file);

        if (fallbackBank < 0)
        {
            error = originalError + "; no fallback preset available";
            return false;
        }

        juce::String fallbackError;

        if (! staging.selectPreset (0, fallbackBank, fallbackPreset, fallbackError))
        {
            error = originalError + "; fallback failed: " + fallbackError;
            return false;
        }

        chosenBank = fallbackBank;
        chosenPreset = fallbackPreset;
    }

    // Commit: only now replace the live engine.
    engine_ = std::move (staging);
    selectedChannel_ = 0;
    selectedBank_ = chosenBank;
    selectedPreset_ = chosenPreset;

    if (preparedSampleRate_ > 0.0)
    {
        engine_.prepare (preparedSampleRate_, preparedMaxBlockSize_);

        juce::String reselectError;
        engine_.selectPreset (selectedChannel_, selectedBank_, selectedPreset_, reselectError);
    }

    error.clear();
    return true;
}

void FluidSynthSource::prepare (double sampleRate, int maxBlockSize)
{
    if (std::isfinite (sampleRate) && sampleRate > 0.0)
        preparedSampleRate_ = sampleRate;

    preparedMaxBlockSize_ = maxBlockSize;

    engine_.prepare (sampleRate, maxBlockSize);

    if (! engine_.isBankLoaded())
        return;

    juce::String error;
    engine_.selectPreset (selectedChannel_, selectedBank_, selectedPreset_, error);
}

void FluidSynthSource::reset()
{
    engine_.reset();
}

void FluidSynthSource::handleMidi (const juce::MidiMessage& message)
{
    if (message.isNoteOn())
    {
        engine_.noteOn (midiChannelIndex (message), message.getNoteNumber(),
                        static_cast<int> (message.getVelocity()));
    }
    else if (message.isNoteOff())
    {
        engine_.noteOff (midiChannelIndex (message), message.getNoteNumber());
    }
    else if (message.isAllNotesOff())
    {
        engine_.allNotesOff (midiChannelIndex (message));
    }
    else if (message.isAllSoundOff())
    {
        engine_.allSoundsOff (midiChannelIndex (message));
    }
}

void FluidSynthSource::render (juce::AudioBuffer<float>& buffer, int startSample, int numSamples)
{
    engine_.render (buffer, startSample, numSamples);
}

InstrumentCapabilities FluidSynthSource::capabilities() const
{
    return { 1, {}, false };
}

} // namespace prw
