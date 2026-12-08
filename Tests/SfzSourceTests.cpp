// SPDX-License-Identifier: AGPL-3.0-or-later
#include <catch2/catch_test_macros.hpp>

#include <cmath>

#include "Sound/SfzSource.h"

using namespace prw;

namespace {

juce::File minimalSfz()
{
    return juce::File (PRW_ASSETS_DIR).getChildFile ("minimal.sfz");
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
            const auto value = static_cast<double> (buffer.getSample (channel, sample));
            sumOfSquares += value * value;
        }

    const auto count = buffer.getNumSamples() * buffer.getNumChannels();
    return count > 0 ? std::sqrt (sumOfSquares / static_cast<double> (count)) : 0.0;
}

} // namespace

TEST_CASE ("sfz source renders a minimal instrument non-silent")
{
    const auto file = minimalSfz();
    REQUIRE (file.existsAsFile());

    SfzSource source;
    juce::String error;

    REQUIRE (source.load (file, error));
    REQUIRE (error.isEmpty());

    source.prepare (48000.0, 512);
    source.handleMidi (juce::MidiMessage::noteOn (1, 60, (juce::uint8) 100));

    juce::AudioBuffer<float> buffer (2, 48000);
    buffer.clear();
    source.render (buffer, 0, 48000);

    REQUIRE (bufferIsFinite (buffer));
    REQUIRE (bufferRms (buffer) > 1e-4);
}

TEST_CASE ("sfz source reset silences output")
{
    SfzSource source;
    juce::String error;
    REQUIRE (source.load (minimalSfz(), error));

    source.prepare (48000.0, 512);
    source.handleMidi (juce::MidiMessage::noteOn (1, 60, (juce::uint8) 100));

    juce::AudioBuffer<float> buffer (2, 4096);
    buffer.clear();
    source.render (buffer, 0, 4096);
    REQUIRE (bufferRms (buffer) > 1e-4);

    source.reset();
    buffer.clear();
    source.render (buffer, 0, 4096);
    REQUIRE (bufferRms (buffer) == 0.0);
}

TEST_CASE ("sfz source rejects a missing sample")
{
    const auto directory = juce::File::getSpecialLocation (juce::File::tempDirectory)
                               .getChildFile ("prw_sfz_test_" + juce::Uuid().toString());
    REQUIRE (directory.createDirectory());

    const auto sfzFile = directory.getChildFile ("broken.sfz");
    REQUIRE (sfzFile.replaceWithText ("<region>\nsample=missing.wav\npitch_keycenter=60\n</region>\n"));

    SfzSource source;
    juce::String error;

    REQUIRE_FALSE (source.load (sfzFile, error));
    REQUIRE (error.isNotEmpty());

    directory.deleteRecursively();
}

TEST_CASE ("sfz source rejects a missing file")
{
    SfzSource source;
    juce::String error;

    REQUIRE_FALSE (source.load (
        juce::File::getSpecialLocation (juce::File::tempDirectory)
            .getChildFile ("prw_missing.sfz"),
        error));
    REQUIRE (error.isNotEmpty());
}
