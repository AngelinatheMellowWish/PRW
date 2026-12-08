// SPDX-License-Identifier: AGPL-3.0-or-later
#include <catch2/catch_test_macros.hpp>
#include <catch2/catch_approx.hpp>
#include <fluidsynth.h>
#include "Sound/FluidSynthEngine.h"

#include <cmath>
#include <utility>

namespace {

juce::File testSoundFont()
{
    return juce::File (PRW_ASSETS_DIR).getChildFile ("VintageDreamsWaves-v2.sf2");
}

bool bufferIsSilent (const juce::AudioBuffer<float>& buffer)
{
    for (int channel = 0; channel < buffer.getNumChannels(); ++channel)
        for (int sample = 0; sample < buffer.getNumSamples(); ++sample)
            if (buffer.getSample (channel, sample) != 0.0f)
                return false;

    return true;
}

bool bufferIsFinite (const juce::AudioBuffer<float>& buffer)
{
    for (int channel = 0; channel < buffer.getNumChannels(); ++channel)
        for (int sample = 0; sample < buffer.getNumSamples(); ++sample)
            if (! std::isfinite (buffer.getSample (channel, sample)))
                return false;

    return true;
}

double bufferRms (const juce::AudioBuffer<float>& buffer)
{
    double sumOfSquares = 0.0;

    for (int channel = 0; channel < buffer.getNumChannels(); ++channel)
        for (int sample = 0; sample < buffer.getNumSamples(); ++sample)
        {
            const double value = static_cast<double> (buffer.getSample (channel, sample));
            sumOfSquares += value * value;
        }

    const auto sampleCount = buffer.getNumChannels() * buffer.getNumSamples();
    return sampleCount > 0 ? std::sqrt (sumOfSquares / static_cast<double> (sampleCount)) : 0.0;
}

// Enumerates the first preset in the SF2 using a throwaway synth. Only used as
// a fallback if the bank does not contain the conventional GM preset (0, 0).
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
        // fluid_synth_get_sfont() takes a list index, not the sfload id.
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

bool selectAnyPreset (prw::FluidSynthEngine& engine, const juce::File& file, juce::String& error)
{
    if (engine.selectPreset (0, 0, 0, error))
        return true;

    const auto [bank, preset] = firstAvailablePreset (file);
    if (bank < 0)
        return false;

    return engine.selectPreset (0, bank, preset, error);
}

std::pair<int, int> lastAvailablePreset (const juce::File& file)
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

            while (auto* preset = fluid_sfont_iteration_next (sfont))
                result = { fluid_preset_get_banknum (preset), fluid_preset_get_num (preset) };
        }
    }

    delete_fluid_synth (synth);
    delete_fluid_settings (settings);
    return result;
}

} // namespace

TEST_CASE ("fluidsynth openBank rejects a missing file")
{
    if (! prw::FluidSynthEngine::available()) { WARN ("FluidSynth unavailable"); return; }

    prw::FluidSynthEngine engine;
    juce::String error;

    const auto missing = juce::File (PRW_ASSETS_DIR).getChildFile ("does-not-exist.sf2");

    REQUIRE_FALSE (engine.openBank (missing, error));
    REQUIRE_FALSE (error.isEmpty());
    REQUIRE_FALSE (engine.isBankLoaded());
}

TEST_CASE ("fluidsynth openBank rejects a non-SoundFont file")
{
    if (! prw::FluidSynthEngine::available()) { WARN ("FluidSynth unavailable"); return; }

    juce::TemporaryFile junk (juce::File::getSpecialLocation (juce::File::tempDirectory)
                                  .getChildFile ("prw-not-a-soundfont.sf2"));
    REQUIRE (junk.getFile().replaceWithText ("this is definitely not a SoundFont"));

    prw::FluidSynthEngine engine;
    juce::String error;

    REQUIRE_FALSE (engine.openBank (junk.getFile(), error));
    REQUIRE_FALSE (error.isEmpty());
    REQUIRE_FALSE (engine.isBankLoaded());
}

TEST_CASE ("fluidsynth selectPreset requires a loaded bank")
{
    if (! prw::FluidSynthEngine::available()) { WARN ("FluidSynth unavailable"); return; }

    prw::FluidSynthEngine engine;
    juce::String error;

    REQUIRE_FALSE (engine.selectPreset (0, 0, 0, error));
    REQUIRE (error == "No SoundFont bank is loaded");
}

TEST_CASE ("fluidsynth loads the Vintage Dreams Waves bank")
{
    if (! prw::FluidSynthEngine::available()) { WARN ("FluidSynth unavailable"); return; }

    prw::FluidSynthEngine engine;
    const auto file = testSoundFont();
    REQUIRE (file.existsAsFile());

    juce::String error;
    REQUIRE (engine.openBank (file, error));
    REQUIRE (engine.isBankLoaded());
    REQUIRE (engine.soundFontId() >= 0);
}

TEST_CASE ("fluidsynth openBank can reload the same bank")
{
    if (! prw::FluidSynthEngine::available()) { WARN ("FluidSynth unavailable"); return; }

    prw::FluidSynthEngine engine;
    const auto file = testSoundFont();

    juce::String error;
    REQUIRE (engine.openBank (file, error));
    REQUIRE (engine.openBank (file, error));

    juce::TemporaryFile junk (juce::File::getSpecialLocation (juce::File::tempDirectory)
                                  .getChildFile ("prw-reload-junk.sf2"));
    REQUIRE (junk.getFile().replaceWithText ("not a SoundFont"));
    REQUIRE_FALSE (engine.openBank (junk.getFile(), error));
    REQUIRE (engine.isBankLoaded());

    REQUIRE (selectAnyPreset (engine, file, error));

    engine.noteOn (0, 60, 100);

    juce::AudioBuffer<float> buffer (2, 48000);
    buffer.clear();
    engine.render (buffer, 0, 48000);

    REQUIRE (bufferIsFinite (buffer));
    REQUIRE (bufferRms (buffer) > 1e-5f);
}

TEST_CASE ("fluidsynth selects a preset")
{
    if (! prw::FluidSynthEngine::available()) { WARN ("FluidSynth unavailable"); return; }

    prw::FluidSynthEngine engine;
    const auto file = testSoundFont();

    juce::String error;
    REQUIRE (engine.openBank (file, error));
    REQUIRE (selectAnyPreset (engine, file, error));
}

TEST_CASE ("fluidsynth renders non-silent audio")
{
    if (! prw::FluidSynthEngine::available()) { WARN ("FluidSynth unavailable"); return; }

    prw::FluidSynthEngine engine;
    const auto file = testSoundFont();

    juce::String error;
    REQUIRE (engine.openBank (file, error));
    REQUIRE (selectAnyPreset (engine, file, error));

    engine.noteOn (0, 60, 100);

    juce::AudioBuffer<float> buffer (2, 48000);
    buffer.clear();
    engine.render (buffer, 0, 48000);

    REQUIRE (bufferIsFinite (buffer));
    REQUIRE (bufferRms (buffer) > 1e-5f);
}

TEST_CASE ("fluidsynth render ignores out-of-range requests")
{
    if (! prw::FluidSynthEngine::available()) { WARN ("FluidSynth unavailable"); return; }

    prw::FluidSynthEngine engine;
    const auto file = testSoundFont();

    juce::String error;
    REQUIRE (engine.openBank (file, error));
    REQUIRE (selectAnyPreset (engine, file, error));
    engine.noteOn (0, 60, 100);

    juce::AudioBuffer<float> buffer (2, 256);
    buffer.clear();

    engine.render (buffer, buffer.getNumSamples() - 1, 512);
    engine.render (buffer, -1, 16);

    REQUIRE (bufferIsSilent (buffer));

    juce::AudioBuffer<float> mono (1, 256);
    mono.clear();
    mono.setSample (0, 0, 0.5f);
    engine.render (mono, 0, 256);

    REQUIRE (mono.getSample (0, 0) == 0.5f);
    for (int sample = 1; sample < mono.getNumSamples(); ++sample)
        REQUIRE (mono.getSample (0, sample) == 0.0f);
}

TEST_CASE ("fluidsynth note off remains finite")
{
    if (! prw::FluidSynthEngine::available()) { WARN ("FluidSynth unavailable"); return; }

    prw::FluidSynthEngine engine;
    const auto file = testSoundFont();

    juce::String error;
    REQUIRE (engine.openBank (file, error));
    REQUIRE (selectAnyPreset (engine, file, error));

    engine.noteOn (0, 60, 100);

    juce::AudioBuffer<float> buffer (2, 48000);
    buffer.clear();
    engine.render (buffer, 0, 48000);

    engine.noteOff (0, 60);

    juce::AudioBuffer<float> tail (2, 512);
    tail.clear();
    engine.render (tail, 0, 512);

    REQUIRE (bufferIsFinite (tail));
}

TEST_CASE ("fluidsynth prepare updates sample rate and reloads the bank")
{
    if (! prw::FluidSynthEngine::available()) { WARN ("FluidSynth unavailable"); return; }

    prw::FluidSynthEngine engine;
    const auto file = testSoundFont();

    juce::String error;

    engine.prepare (44100.0, 512);
    REQUIRE (engine.getSampleRate() == Catch::Approx (44100.0));
    REQUIRE (engine.openBank (file, error));
    REQUIRE (selectAnyPreset (engine, file, error));

    engine.noteOn (0, 60, 100);

    juce::AudioBuffer<float> buffer (2, 44100);
    buffer.clear();
    engine.render (buffer, 0, 44100);

    REQUIRE (bufferIsFinite (buffer));
    REQUIRE (bufferRms (buffer) > 1e-5f);

    engine.prepare (48000.0, 512);
    REQUIRE (engine.getSampleRate() == Catch::Approx (48000.0));
    REQUIRE (engine.isBankLoaded());
    REQUIRE (selectAnyPreset (engine, file, error));

    engine.noteOn (0, 60, 100);

    juce::AudioBuffer<float> reloaded (2, 48000);
    reloaded.clear();
    engine.render (reloaded, 0, 48000);

    REQUIRE (bufferIsFinite (reloaded));
    REQUIRE (bufferRms (reloaded) > 1e-5f);
}

TEST_CASE ("fluidsynth reset keeps the selected preset")
{
    if (! prw::FluidSynthEngine::available()) { WARN ("FluidSynth unavailable"); return; }

    prw::FluidSynthEngine engine;
    const auto file = testSoundFont();
    REQUIRE (file.existsAsFile());

    juce::String error;
    REQUIRE (engine.openBank (file, error));

    const auto [bank, preset] = lastAvailablePreset (file);
    REQUIRE (bank >= 0);
    REQUIRE (engine.selectPreset (0, bank, preset, error));

    int selectedBank = -1;
    int selectedPreset = -1;
    REQUIRE (engine.getProgram (0, selectedBank, selectedPreset));
    REQUIRE (selectedBank == bank);
    REQUIRE (selectedPreset == preset);

    engine.noteOn (0, 60, 100);

    juce::AudioBuffer<float> warmup (2, 1024);
    warmup.clear();
    engine.render (warmup, 0, 1024);

    engine.reset();

    int bankAfter = -1;
    int presetAfter = -1;
    REQUIRE (engine.getProgram (0, bankAfter, presetAfter));
    REQUIRE (bankAfter == bank);
    REQUIRE (presetAfter == preset);
}

TEST_CASE ("fluidsynth reset silences held notes")
{
    if (! prw::FluidSynthEngine::available()) { WARN ("FluidSynth unavailable"); return; }

    prw::FluidSynthEngine engine;
    const auto file = testSoundFont();

    juce::String error;
    REQUIRE (engine.openBank (file, error));
    REQUIRE (selectAnyPreset (engine, file, error));

    engine.noteOn (0, 60, 100);

    juce::AudioBuffer<float> warmup (2, 1024);
    warmup.clear();
    engine.render (warmup, 0, 1024);
    REQUIRE (bufferRms (warmup) > 1.0e-5);

    engine.reset();

    juce::AudioBuffer<float> buffer (2, 48000);
    buffer.clear();
    engine.render (buffer, 0, 48000);

    REQUIRE (bufferIsFinite (buffer));
    REQUIRE (bufferRms (buffer) < 1.0e-5);
}
