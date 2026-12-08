// SPDX-License-Identifier: AGPL-3.0-or-later
#include <catch2/catch_approx.hpp>
#include <catch2/catch_test_macros.hpp>

#include <cmath>
#include <memory>

#include <juce_audio_formats/juce_audio_formats.h>

#include "Audio/Exporter.h"

using namespace prw;
using Catch::Approx;

namespace {

juce::File tempFile (const juce::String& extension)
{
    return juce::File::getSpecialLocation (juce::File::tempDirectory)
        .getChildFile ("prw_export_" + juce::Uuid().toString() + extension);
}

juce::AudioBuffer<float> makeSine (int numSamples, double sampleRate)
{
    juce::AudioBuffer<float> buffer (2, numSamples);

    for (int channel = 0; channel < buffer.getNumChannels(); ++channel)
        for (int sample = 0; sample < numSamples; ++sample)
            buffer.setSample (channel, sample,
                              static_cast<float> (0.5 * std::sin (
                                  2.0 * 3.141592653589793 * 440.0 * sample / sampleRate)));

    return buffer;
}

} // namespace

TEST_CASE ("exporter writes a 24-bit wav that reads back within tolerance")
{
    const auto file = tempFile (".wav");
    const auto buffer = makeSine (44100, 44100.0);

    WavExportOptions options;
    options.bitDepth = 24;

    juce::String error;
    REQUIRE (Exporter::exportWav (buffer, 44100.0, file, options, error));
    REQUIRE (error.isEmpty());
    REQUIRE (file.existsAsFile());

    juce::AudioFormatManager formats;
    formats.registerBasicFormats();
    std::unique_ptr<juce::AudioFormatReader> reader (formats.createReaderFor (file));

    REQUIRE (reader != nullptr);
    REQUIRE (reader->sampleRate == Approx (44100.0));
    REQUIRE (reader->bitsPerSample == 24);
    REQUIRE (reader->lengthInSamples == 44100);

    juce::AudioBuffer<float> read (2, 44100);
    reader->read (&read, 0, 44100, 0, true, true);

    double maxDifference = 0.0;

    for (int sample = 0; sample < 44100; sample += 97)
        maxDifference = juce::jmax (maxDifference,
                                    std::abs (static_cast<double> (read.getSample (0, sample)
                                                                   - buffer.getSample (0, sample))));

    REQUIRE (maxDifference < 1.0e-4);
    file.deleteFile();
}

TEST_CASE ("exporter respects the selected wav range")
{
    const auto file = tempFile (".wav");
    const auto buffer = makeSine (44100, 44100.0);

    WavExportOptions options;
    options.bitDepth = 16;
    options.startSeconds = 0.25;
    options.lengthSeconds = 0.5;

    juce::String error;
    REQUIRE (Exporter::exportWav (buffer, 44100.0, file, options, error));

    juce::AudioFormatManager formats;
    formats.registerBasicFormats();
    std::unique_ptr<juce::AudioFormatReader> reader (formats.createReaderFor (file));

    REQUIRE (reader != nullptr);
    REQUIRE (reader->lengthInSamples == 22050);
    file.deleteFile();
}

TEST_CASE ("exporter writes a multi-track smf")
{
    const auto file = tempFile (".mid");

    std::vector<MidiExportTrack> tracks (2);
    tracks[0].name = "drums";
    tracks[0].events.push_back ({ 0.0, 36, 100 });
    tracks[0].events.push_back ({ 1.0, 38, 90 });
    tracks[1].name = "bass";
    tracks[1].events.push_back ({ 0.5, 42, 80 });

    juce::String error;
    REQUIRE (Exporter::exportMidi (tracks, 120.0, file, error));
    REQUIRE (error.isEmpty());

    juce::MidiFile midi;
    juce::FileInputStream input (file);
    REQUIRE (midi.readFrom (input));
    REQUIRE (midi.getNumTracks() == 2);

    int noteOns = 0;

    if (const auto* sequence = midi.getTrack (0))
    {
        for (int i = 0; i < sequence->getNumEvents(); ++i)
            if (sequence->getEventPointer (i)->message.isNoteOn())
                ++noteOns;
    }

    REQUIRE (noteOns == 2);
    file.deleteFile();
}

TEST_CASE ("exporter reports progress and honours cancellation")
{
    const auto file = tempFile (".wav");
    const auto buffer = makeSine (44100, 44100.0);

    WavExportOptions options;
    options.bitDepth = 16;

    int calls = 0;
    juce::String error;

    const auto progress = [&calls] (double) { ++calls; return true; };
    REQUIRE (Exporter::exportWav (buffer, 44100.0, file, options, error, progress));
    REQUIRE (calls > 0);

    error.clear();
    calls = 0;
    const auto cancel = [&calls] (double) { ++calls; return false; };

    REQUIRE_FALSE (Exporter::exportWav (buffer, 44100.0, file, options, error, cancel));
    REQUIRE (calls == 1);
    REQUIRE (error.isNotEmpty());

    file.deleteFile();
}
