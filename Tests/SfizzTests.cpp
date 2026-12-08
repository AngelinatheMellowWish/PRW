// SPDX-License-Identifier: AGPL-3.0-or-later
#include <catch2/catch_test_macros.hpp>

#include "Sound/SfizzSource.h"

#if PRW_HAS_SFIZZ

#include <cmath>

using namespace prw;

namespace {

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

bool bufferIsFinite (const juce::AudioBuffer<float>& buffer)
{
    for (int channel = 0; channel < buffer.getNumChannels(); ++channel)
        for (int sample = 0; sample < buffer.getNumSamples(); ++sample)
            if (! std::isfinite (buffer.getSample (channel, sample)))
                return false;

    return true;
}

} // namespace

TEST_CASE ("sfizz source renders a minimal sfz instrument")
{
    const auto file = juce::File (PRW_ASSETS_DIR).getChildFile ("minimal.sfz");
    REQUIRE (file.existsAsFile());

    SfizzSource source;
    juce::String error;

    REQUIRE (source.load (file, error));
    REQUIRE (error.isEmpty());
    REQUIRE (source.isLoaded());

    source.prepare (48000.0, 512);
    source.handleMidi (juce::MidiMessage::noteOn (1, 60, (juce::uint8) 100));

    juce::AudioBuffer<float> buffer (2, 48000);
    buffer.clear();
    source.render (buffer, 0, 48000);

    REQUIRE (bufferIsFinite (buffer));
    REQUIRE (bufferRms (buffer) > 1.0e-5);
}

TEST_CASE ("sfizz source rejects a missing file")
{
    SfizzSource source;
    juce::String error;

    REQUIRE_FALSE (source.load (
        juce::File::getSpecialLocation (juce::File::tempDirectory)
            .getChildFile ("prw_missing.sfz"),
        error));
    REQUIRE (error.isNotEmpty());
    REQUIRE_FALSE (source.isLoaded());
}

TEST_CASE ("sfizz source loads the optional erhu instrument")
{
    const auto base = juce::File (PRW_ASSETS_DIR).getParentDirectory()
                          .getChildFile ("soundfonts").getChildFile ("erhu");
    auto file = base.getChildFile ("Programs").getChildFile ("02-erhu_long.sfz");

    if (! file.existsAsFile())
        file = base.getChildFile ("erhu.sfz");

    if (! file.existsAsFile())
    {
        WARN ("Optional erhu resource not installed; run scripts/fetch-soundfonts.ps1 -IncludeErhu");
        return;
    }

    SfizzSource source;
    juce::String error;

    REQUIRE (source.load (file, error));
    REQUIRE (error.isEmpty());
    REQUIRE (source.isLoaded());

    source.prepare (48000.0, 512);
    source.handleMidi (juce::MidiMessage::controllerEvent (1, 1, 127));
    source.handleMidi (juce::MidiMessage::controllerEvent (1, 105, 0));
    source.handleMidi (juce::MidiMessage::noteOn (1, 62, (juce::uint8) 100));

    juce::AudioBuffer<float> buffer (2, 48000);
    buffer.clear();
    source.render (buffer, 0, 48000);

    REQUIRE (bufferIsFinite (buffer));
    REQUIRE (bufferRms (buffer) > 1.0e-5);
}

TEST_CASE ("sfizz source loads the optional erhu keyswitch program")
{
    const auto file = juce::File (PRW_ASSETS_DIR).getParentDirectory()
                          .getChildFile ("soundfonts")
                          .getChildFile ("erhu")
                          .getChildFile ("Programs")
                          .getChildFile ("01-erhu_keyswitch.sfz");

    if (! file.existsAsFile())
    {
        WARN ("Optional erhu resource not installed; run scripts/fetch-soundfonts.ps1 -IncludeErhu");
        return;
    }

    SfizzSource source;
    juce::String error;

    REQUIRE (source.load (file, error));
    REQUIRE (error.isEmpty());

    source.prepare (48000.0, 512);
    source.handleMidi (juce::MidiMessage::controllerEvent (1, 1, 127));
    source.handleMidi (juce::MidiMessage::controllerEvent (1, 105, 0));
    source.handleMidi (juce::MidiMessage::noteOn (1, 48, (juce::uint8) 100));
    source.handleMidi (juce::MidiMessage::noteOn (1, 62, (juce::uint8) 100));

    juce::AudioBuffer<float> buffer (2, 48000);
    buffer.clear();
    source.render (buffer, 0, 48000);

    REQUIRE (bufferIsFinite (buffer));
    REQUIRE (bufferRms (buffer) > 1.0e-5);
}

#endif
