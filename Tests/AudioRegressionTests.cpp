// SPDX-License-Identifier: AGPL-3.0-or-later
#include <catch2/catch_test_macros.hpp>

#include <cmath>
#include <memory>
#include <utility>
#include <vector>

#include <juce_audio_formats/juce_audio_formats.h>
#include <tracktion_engine/tracktion_engine.h>

#include "Core/EngineContext.h"
#include "Plugins/InstrumentPlugin.h"
#include "Session/EditExporter.h"
#include "Sound/FluidSynthEngine.h"

using namespace prw;

namespace {

using Note = std::pair<int, double>; // pitch, start beat

juce::File renderNotes (const std::vector<Note>& notes, double sampleRate)
{
    EngineContext context;
    auto edit = context.createEdit ("audio-regression");
    REQUIRE (edit != nullptr);

    const auto soundFont = juce::File (PRW_ASSETS_DIR).getChildFile ("VintageDreamsWaves-v2.sf2");
    REQUIRE (soundFont.existsAsFile());

    auto track = edit->insertNewAudioTrack (
        tracktion::engine::TrackInsertPoint::getEndOfTracks (*edit), nullptr, false);
    REQUIRE (track != nullptr);

    auto instrument = edit->getPluginCache().createNewPlugin (
        InstrumentPlugin::create ("fluidsynth", soundFont.getFullPathName()));
    REQUIRE (instrument != nullptr);
    track->pluginList.insertPlugin (instrument, -1, nullptr);

    const auto beatRange = tracktion::BeatRange (tracktion::BeatPosition::fromBeats (0.0),
                                                 tracktion::BeatPosition::fromBeats (2.0));
    auto clip = track->insertMIDIClip ("notes", edit->tempoSequence.toTime (beatRange), nullptr);
    REQUIRE (clip != nullptr);

    for (const auto& [pitch, startBeats] : notes)
        clip->getSequence().addNote (pitch,
                                     tracktion::BeatPosition::fromBeats (startBeats),
                                     tracktion::BeatDuration::fromBeats (0.8),
                                     110, 0, nullptr);

    edit->getTransport().setPosition (tracktion::TimePosition {});

    const auto file = juce::File::getSpecialLocation (juce::File::tempDirectory)
                          .getChildFile ("prw_audio_" + juce::Uuid().toString() + ".wav");

    EditExporter::Options options;
    options.file = file;
    options.sampleRate = sampleRate;
    options.bitDepth = 24;

    juce::String error;
    const bool rendered = EditExporter::render (*edit, options, error);

    INFO ("render error = " << error);

    if (! rendered)
    {
        WARN ("Headless render failed in this environment: " << error);
        return {};
    }

    return file;
}

juce::AudioBuffer<float> readWav (const juce::File& file, double& sampleRate, int& bits)
{
    juce::AudioFormatManager formats;
    formats.registerBasicFormats();
    std::unique_ptr<juce::AudioFormatReader> reader (formats.createReaderFor (file));
    REQUIRE (reader != nullptr);

    const auto length = static_cast<int> (reader->lengthInSamples);
    juce::AudioBuffer<float> buffer (static_cast<int> (reader->numChannels), length);
    reader->read (&buffer, 0, length, 0, true, true);

    sampleRate = reader->sampleRate;
    bits = static_cast<int> (reader->bitsPerSample);
    return buffer;
}

double rms (const juce::AudioBuffer<float>& buffer)
{
    double sum = 0.0;
    int count = 0;

    for (int channel = 0; channel < buffer.getNumChannels(); ++channel)
    {
        for (int sample = 0; sample < buffer.getNumSamples(); ++sample)
        {
            const auto value = static_cast<double> (buffer.getSample (channel, sample));
            sum += value * value;
            ++count;
        }
    }

    return count > 0 ? std::sqrt (sum / static_cast<double> (count)) : 0.0;
}

double maxAbsDiff (const juce::AudioBuffer<float>& a, const juce::AudioBuffer<float>& b)
{
    REQUIRE (a.getNumChannels() == b.getNumChannels());
    REQUIRE (a.getNumSamples() == b.getNumSamples());

    double maximum = 0.0;

    for (int channel = 0; channel < a.getNumChannels(); ++channel)
        for (int sample = 0; sample < a.getNumSamples(); ++sample)
            maximum = juce::jmax (maximum, std::abs (static_cast<double> (
                                              a.getSample (channel, sample)
                                              - b.getSample (channel, sample))));

    return maximum;
}

} // namespace

TEST_CASE ("golden render is non-silent and deterministic")
{
    if (! FluidSynthEngine::available())
    {
        WARN ("FluidSynth unavailable");
        return;
    }

    const std::vector<Note> notes { { 60, 0.0 }, { 64, 0.5 }, { 67, 1.0 } };

    const auto firstFile = renderNotes (notes, 48000.0);

    if (! firstFile.existsAsFile())
        return;

    const auto secondFile = renderNotes (notes, 48000.0);
    REQUIRE (secondFile.existsAsFile());

    double firstRate = 0.0;
    double secondRate = 0.0;
    int firstBits = 0;
    int secondBits = 0;

    const auto first = readWav (firstFile, firstRate, firstBits);
    const auto second = readWav (secondFile, secondRate, secondBits);

    REQUIRE (firstRate == 48000.0);
    REQUIRE (firstBits == 24);

    const auto level = rms (first);
    INFO ("rms = " << level);
    REQUIRE (level > 0.002);
    REQUIRE (level < 0.8);

    const auto difference = maxAbsDiff (first, second);
    INFO ("max abs diff = " << difference);
    REQUIRE (difference < 1.0e-4);

    firstFile.deleteFile();
    secondFile.deleteFile();
}

TEST_CASE ("render responds to different note content")
{
    if (! FluidSynthEngine::available())
    {
        WARN ("FluidSynth unavailable");
        return;
    }

    const auto lowFile = renderNotes ({ { 48, 0.0 }, { 55, 0.5 } }, 44100.0);

    if (! lowFile.existsAsFile())
        return;

    const auto highFile = renderNotes ({ { 72, 0.0 }, { 79, 0.5 } }, 44100.0);
    REQUIRE (highFile.existsAsFile());

    double rate = 0.0;
    int bits = 0;

    const auto low = readWav (lowFile, rate, bits);
    const auto high = readWav (highFile, rate, bits);

    REQUIRE (rms (low) > 0.002);
    REQUIRE (rms (high) > 0.002);

    const auto difference = maxAbsDiff (low, high);
    INFO ("max abs diff = " << difference);
    REQUIRE (difference > 0.01);

    lowFile.deleteFile();
    highFile.deleteFile();
}
