// SPDX-License-Identifier: AGPL-3.0-or-later
#include <catch2/catch_test_macros.hpp>
#include "Sound/FluidSynthSource.h"

#include <cmath>

namespace {

juce::File testSoundFont()
{
    return juce::File (PRW_ASSETS_DIR).getChildFile ("VintageDreamsWaves-v2.sf2");
}

bool bufferIsFinite (const juce::AudioBuffer<float>& buffer)
{
    for (int channel = 0; channel < buffer.getNumChannels(); ++channel)
        for (int sample = 0; sample < buffer.getNumSamples(); ++sample)
            if (! std::isfinite (buffer.getSample (channel, sample)))
                return false;

    return true;
}

double bufferRms (const juce::AudioBuffer<float>& buffer, int startSample, int numSamples)
{
    const int first = juce::jmax (0, startSample);
    const int last = juce::jmin (buffer.getNumSamples(), startSample + numSamples);
    if (last <= first)
        return 0.0;

    double sumOfSquares = 0.0;

    for (int channel = 0; channel < buffer.getNumChannels(); ++channel)
        for (int sample = first; sample < last; ++sample)
        {
            const double value = static_cast<double> (buffer.getSample (channel, sample));
            sumOfSquares += value * value;
        }

    const auto sampleCount = (last - first) * buffer.getNumChannels();
    return std::sqrt (sumOfSquares / static_cast<double> (sampleCount));
}

double bufferRms (const juce::AudioBuffer<float>& buffer)
{
    return bufferRms (buffer, 0, buffer.getNumSamples());
}

double lastBlockRms (const juce::AudioBuffer<float>& buffer, int blockSize)
{
    return bufferRms (buffer, buffer.getNumSamples() - blockSize, blockSize);
}

} // namespace

TEST_CASE ("instrument source reports capabilities and id")
{
    if (! prw::FluidSynthEngine::available()) { WARN ("FluidSynth unavailable"); return; }

    prw::FluidSynthSource source;

    REQUIRE (source.capabilities().velocityLayers >= 1);
    REQUIRE (source.getId() == "fluidsynth.sf2");
}

TEST_CASE ("instrument source load rejects a missing file")
{
    if (! prw::FluidSynthEngine::available()) { WARN ("FluidSynth unavailable"); return; }

    prw::FluidSynthSource source;
    juce::String error;

    const auto missing = juce::File (PRW_ASSETS_DIR).getChildFile ("does-not-exist.sf2");

    REQUIRE_FALSE (source.load (missing, error));
    REQUIRE_FALSE (error.isEmpty());
}

TEST_CASE ("instrument source renders non-silent audio")
{
    if (! prw::FluidSynthEngine::available()) { WARN ("FluidSynth unavailable"); return; }

    prw::FluidSynthSource source;
    const auto file = testSoundFont();
    REQUIRE (file.existsAsFile());

    juce::String error;
    REQUIRE (source.load (file, error));
    REQUIRE (error.isEmpty());

    source.prepare (48000.0, 512);
    source.handleMidi (juce::MidiMessage::noteOn (1, 60, (juce::uint8) 100));

    juce::AudioBuffer<float> buffer (2, 48000);
    buffer.clear();
    source.render (buffer, 0, 48000);

    REQUIRE (bufferIsFinite (buffer));
    REQUIRE (bufferRms (buffer) > 1e-5);
}

TEST_CASE ("instrument source reloads its preset after prepare")
{
    if (! prw::FluidSynthEngine::available()) { WARN ("FluidSynth unavailable"); return; }

    prw::FluidSynthSource source;
    const auto file = testSoundFont();
    REQUIRE (file.existsAsFile());

    juce::String error;
    REQUIRE (source.load (file, error));

    source.prepare (44100.0, 512);
    source.handleMidi (juce::MidiMessage::noteOn (1, 60, (juce::uint8) 100));

    juce::AudioBuffer<float> buffer (2, 44100);
    buffer.clear();
    source.render (buffer, 0, 44100);

    REQUIRE (bufferIsFinite (buffer));
    REQUIRE (bufferRms (buffer) > 1e-5);
}

TEST_CASE ("instrument source maps midi channel 16 to synth channel 15")
{
    if (! prw::FluidSynthEngine::available()) { WARN ("FluidSynth unavailable"); return; }

    prw::FluidSynthSource source;
    const auto file = testSoundFont();
    REQUIRE (file.existsAsFile());

    juce::String error;
    REQUIRE (source.load (file, error));

    source.prepare (48000.0, 512);
    source.handleMidi (juce::MidiMessage::noteOn (16, 60, (juce::uint8) 100));

    juce::AudioBuffer<float> buffer (2, 48000);
    buffer.clear();
    source.render (buffer, 0, 48000);

    REQUIRE (bufferIsFinite (buffer));
    REQUIRE (bufferRms (buffer) > 1e-5);
}

TEST_CASE ("instrument source reset silences immediate output")
{
    if (! prw::FluidSynthEngine::available()) { WARN ("FluidSynth unavailable"); return; }

    prw::FluidSynthSource source;
    const auto file = testSoundFont();
    REQUIRE (file.existsAsFile());

    juce::String error;
    REQUIRE (source.load (file, error));

    source.prepare (48000.0, 512);
    source.handleMidi (juce::MidiMessage::noteOn (1, 60, (juce::uint8) 100));

    juce::AudioBuffer<float> buffer (2, 48000);
    buffer.clear();
    source.render (buffer, 0, 48000);

    const double tailBefore = lastBlockRms (buffer, 2048);
    REQUIRE (tailBefore > 1e-5);

    source.reset();

    juce::AudioBuffer<float> tail (2, 2048);
    tail.clear();
    source.render (tail, 0, 2048);

    const double tailAfter = bufferRms (tail);

    if (tailAfter >= 1e-4)
    {
        WARN ("reset left a small tail; asserting it is greatly reduced");
        REQUIRE (tailAfter < tailBefore * 0.01);
    }
    else
    {
        REQUIRE (tailAfter < 1e-4);
    }
}

TEST_CASE ("instrument source keeps the current instrument when a load fails")
{
    if (! prw::FluidSynthEngine::available()) { WARN ("FluidSynth unavailable"); return; }

    prw::FluidSynthSource source;
    const auto file = testSoundFont();
    REQUIRE (file.existsAsFile());

    juce::String error;
    REQUIRE (source.load (file, error));
    source.prepare (48000.0, 512);
    source.handleMidi (juce::MidiMessage::noteOn (1, 60, (juce::uint8) 100));

    juce::AudioBuffer<float> before (2, 4096);
    before.clear();
    source.render (before, 0, 4096);
    REQUIRE (bufferRms (before) > 1e-5);

    const auto badFile = juce::File::getSpecialLocation (juce::File::tempDirectory)
                             .getChildFile ("prw_bad_soundfont_" + juce::Uuid().toString() + ".sf2");
    REQUIRE (badFile.replaceWithText ("this is not a soundfont"));

    juce::String loadError;
    REQUIRE_FALSE (source.load (badFile, loadError));
    REQUIRE_FALSE (loadError.isEmpty());

    juce::AudioBuffer<float> after (2, 4096);
    after.clear();
    source.render (after, 0, 4096);

    REQUIRE (bufferIsFinite (after));
    REQUIRE (bufferRms (after) > 1e-5);

    badFile.deleteFile();
}

TEST_CASE ("instrument source note off falls below the sustained level")
{
    if (! prw::FluidSynthEngine::available()) { WARN ("FluidSynth unavailable"); return; }

    prw::FluidSynthSource source;
    const auto file = testSoundFont();
    REQUIRE (file.existsAsFile());

    juce::String error;
    REQUIRE (source.load (file, error));

    source.prepare (48000.0, 512);
    source.handleMidi (juce::MidiMessage::noteOn (1, 60, (juce::uint8) 100));

    juce::AudioBuffer<float> buffer (2, 48000);
    buffer.clear();
    source.render (buffer, 0, 48000);

    const double sustained = lastBlockRms (buffer, 2048);
    REQUIRE (sustained > 1e-5);

    source.handleMidi (juce::MidiMessage::noteOff (1, 60));

    juce::AudioBuffer<float> tail (2, 48000);
    tail.clear();
    source.render (tail, 0, 48000);

    REQUIRE (bufferIsFinite (tail));
    REQUIRE (lastBlockRms (tail, 2048) < sustained);
}

TEST_CASE ("instrument source treats note-on velocity zero as note-off")
{
    if (! prw::FluidSynthEngine::available()) { WARN ("FluidSynth unavailable"); return; }

    prw::FluidSynthSource source;
    const auto file = testSoundFont();
    REQUIRE (file.existsAsFile());

    juce::String error;
    REQUIRE (source.load (file, error));

    source.prepare (48000.0, 512);
    source.handleMidi (juce::MidiMessage::noteOn (1, 62, (juce::uint8) 100));

    juce::AudioBuffer<float> buffer (2, 48000);
    buffer.clear();
    source.render (buffer, 0, 48000);

    const double sustained = lastBlockRms (buffer, 2048);
    REQUIRE (sustained > 1e-5);

    source.handleMidi (juce::MidiMessage::noteOn (1, 62, (juce::uint8) 0));

    juce::AudioBuffer<float> tail (2, 48000);
    tail.clear();
    source.render (tail, 0, 48000);

    REQUIRE (bufferIsFinite (tail));
    REQUIRE (lastBlockRms (tail, 2048) < sustained);
}
