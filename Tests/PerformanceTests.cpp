// SPDX-License-Identifier: AGPL-3.0-or-later
#include <catch2/catch_test_macros.hpp>

#include <cmath>
#include <random>

#include <juce_core/juce_core.h>

#include "Audio/Exporter.h"
#include "Pattern/Pattern.h"
#include "Pattern/StepSequencer.h"

using namespace prw;

TEST_CASE ("step sequencer renders well above realtime")
{
    Pattern pattern (4, 480, 4);

    for (int step = 0; step < pattern.getTotalSteps(); ++step)
        pattern.addNote (step, LogicalDrum::Kick, 0.8f, 1.0f);

    StepRenderContext context;
    context.startBeat = 0.0;
    context.endBeat = 4.0;
    context.sampleRate = 48000.0;
    context.bpm = 120.0;

    juce::MidiBuffer buffer;
    buffer.ensureSize (128);
    std::mt19937 rng (1);

    const auto start = juce::Time::getMillisecondCounterHiRes();
    int events = 0;

    for (int block = 0; block < 1000; ++block)
    {
        buffer.clear();
        StepSequencer::render (pattern, DrumKitMap{}, context, rng, buffer);
        events += buffer.getNumEvents();
    }

    const auto elapsed = juce::Time::getMillisecondCounterHiRes() - start;

    INFO ("rendered " << events << " events in " << elapsed << " ms");
    REQUIRE (events > 0);
    REQUIRE (elapsed < 5000.0);
}

TEST_CASE ("offline wav export beats realtime")
{
    juce::AudioBuffer<float> buffer (2, 48000);

    for (int channel = 0; channel < 2; ++channel)
        for (int sample = 0; sample < buffer.getNumSamples(); ++sample)
            buffer.setSample (channel, sample,
                              static_cast<float> (0.5 * std::sin (
                                  2.0 * 3.141592653589793 * 440.0 * sample / 48000.0)));

    const auto file = juce::File::getSpecialLocation (juce::File::tempDirectory)
                          .getChildFile ("prw_perf_" + juce::Uuid().toString() + ".wav");

    WavExportOptions options;
    options.bitDepth = 16;

    juce::String error;
    const auto start = juce::Time::getMillisecondCounterHiRes();
    REQUIRE (Exporter::exportWav (buffer, 48000.0, file, options, error));
    const auto elapsed = juce::Time::getMillisecondCounterHiRes() - start;

    INFO ("exported 1s of audio in " << elapsed << " ms");
    REQUIRE (elapsed < 2000.0);

    file.deleteFile();
}
