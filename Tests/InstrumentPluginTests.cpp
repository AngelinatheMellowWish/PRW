// SPDX-License-Identifier: AGPL-3.0-or-later
#include <catch2/catch_test_macros.hpp>

#include <cmath>

#include <tracktion_engine/tracktion_engine.h>

#include "Core/EngineContext.h"
#include "Plugins/InstrumentPlugin.h"
#include "Sound/FluidSynthEngine.h"
#include "Sound/FluidSynthSource.h"

using namespace prw;

TEST_CASE ("instrument plugin renders a soundfont note")
{
    if (! FluidSynthEngine::available())
    {
        WARN ("FluidSynth unavailable");
        return;
    }

    EngineContext context;
    auto edit = context.createEdit ("instruments");
    REQUIRE (edit != nullptr);

    const auto soundFont = juce::File (PRW_ASSETS_DIR).getChildFile ("VintageDreamsWaves-v2.sf2");
    REQUIRE (soundFont.existsAsFile());

    const auto state = InstrumentPlugin::create ("fluidsynth", soundFont.getFullPathName());
    auto plugin = edit->getPluginCache().createNewPlugin (state);

    REQUIRE (plugin != nullptr);

    auto* instrument = dynamic_cast<InstrumentPlugin*> (plugin.get());
    REQUIRE (instrument != nullptr);
    REQUIRE (instrument->isLoaded());

    juce::AudioBuffer<float> buffer (2, 48000);
    buffer.clear();

    tracktion::engine::MidiMessageArray midi;
    midi.addMidiMessage (juce::MidiMessage::noteOn (1, 60, (juce::uint8) 100), 0.0, 0);

    tracktion::engine::PluginRenderContext renderContext (
        &buffer, juce::AudioChannelSet::stereo(), 0, buffer.getNumSamples(),
        &midi, 0.0, tracktion::TimeRange(), false, false, true, true);

    plugin->applyToBuffer (renderContext);

    double sumOfSquares = 0.0;

    for (int channel = 0; channel < buffer.getNumChannels(); ++channel)
        for (int sample = 0; sample < buffer.getNumSamples(); ++sample)
        {
            const auto value = static_cast<double> (buffer.getSample (channel, sample));
            sumOfSquares += value * value;
        }

    const auto rms = std::sqrt (sumOfSquares / (buffer.getNumSamples() * buffer.getNumChannels()));

    REQUIRE (std::isfinite (rms));
    REQUIRE (rms > 1.0e-5);
}

TEST_CASE ("instrument plugin reports a failed load")
{
    EngineContext context;
    auto edit = context.createEdit ("instruments");

    const auto state = InstrumentPlugin::create (
        "fluidsynth",
        juce::File::getSpecialLocation (juce::File::tempDirectory)
            .getChildFile ("missing-soundfont.sf2").getFullPathName());

    auto plugin = edit->getPluginCache().createNewPlugin (state);
    REQUIRE (plugin != nullptr);

    auto* instrument = dynamic_cast<InstrumentPlugin*> (plugin.get());
    REQUIRE (instrument != nullptr);
    REQUIRE_FALSE (instrument->isLoaded());
    REQUIRE (instrument->getLoadError().isNotEmpty());
}

TEST_CASE ("instrument plugin loads a selected soundfont preset")
{
    if (! FluidSynthEngine::available())
    {
        WARN ("FluidSynth unavailable");
        return;
    }

    const auto soundFont = juce::File (PRW_ASSETS_DIR).getChildFile ("VintageDreamsWaves-v2.sf2");
    REQUIRE (soundFont.existsAsFile());

    const auto presets = FluidSynthSource::listPresets (soundFont);
    REQUIRE (! presets.empty());

    EngineContext context;
    auto edit = context.createEdit ("instrument-presets");
    REQUIRE (edit != nullptr);

    const auto& preset = presets.front();
    const auto state = InstrumentPlugin::create ("fluidsynth", soundFont.getFullPathName(),
                                                 preset.bank, preset.preset);
    auto plugin = edit->getPluginCache().createNewPlugin (state);
    REQUIRE (plugin != nullptr);

    auto* instrument = dynamic_cast<InstrumentPlugin*> (plugin.get());
    REQUIRE (instrument != nullptr);
    REQUIRE (instrument->isLoaded());
}


TEST_CASE ("windows gm dls provides a piano preset")
{
    if (! FluidSynthEngine::available())
    {
        WARN ("FluidSynth unavailable");
        return;
    }

    const auto dls = juce::File ("C:/Windows/System32/drivers/gm.dls");

    if (! dls.existsAsFile())
    {
        WARN ("Windows gm.dls not available");
        return;
    }

    const auto presets = FluidSynthSource::listPresets (dls);
    REQUIRE (! presets.empty());

    bool hasPiano = false;

    for (const auto& preset : presets)
        if (preset.name.containsIgnoreCase ("piano"))
            hasPiano = true;

    REQUIRE (hasPiano);

    EngineContext context;
    auto edit = context.createEdit ("gm-piano");
    REQUIRE (edit != nullptr);

    const auto state = InstrumentPlugin::create ("fluidsynth", dls.getFullPathName(), 0, 0);
    auto plugin = edit->getPluginCache().createNewPlugin (state);
    REQUIRE (plugin != nullptr);

    auto* instrument = dynamic_cast<InstrumentPlugin*> (plugin.get());
    REQUIRE (instrument != nullptr);
    REQUIRE (instrument->isLoaded());
}

TEST_CASE ("generaluser gs provides strings winds and ethnic presets")
{
    if (! FluidSynthEngine::available())
    {
        WARN ("FluidSynth unavailable");
        return;
    }

    const auto soundFont = juce::File (PRW_ASSETS_DIR)
                               .getParentDirectory()
                               .getChildFile ("soundfonts")
                               .getChildFile ("GeneralUser-GS.sf2");

    if (! soundFont.existsAsFile())
    {
        WARN ("GeneralUser GS asset not installed");
        return;
    }

    const auto presets = FluidSynthSource::listPresets (soundFont);
    REQUIRE (! presets.empty());

    bool hasStrings = false;
    bool hasWinds = false;
    bool hasEthnic = false;

    for (const auto& preset : presets)
    {
        if (preset.name.containsIgnoreCase ("string")) hasStrings = true;
        if (preset.name.containsIgnoreCase ("flute")
            || preset.name.containsIgnoreCase ("trumpet")
            || preset.name.containsIgnoreCase ("clarinet")) hasWinds = true;
        if (preset.name.containsIgnoreCase ("sitar")
            || preset.name.containsIgnoreCase ("koto")
            || preset.name.containsIgnoreCase ("fiddle")) hasEthnic = true;
    }

    REQUIRE (hasStrings);
    REQUIRE (hasWinds);
    REQUIRE (hasEthnic);

    EngineContext context;
    auto edit = context.createEdit ("generaluser-preset");
    REQUIRE (edit != nullptr);

    const auto state = InstrumentPlugin::create ("fluidsynth", soundFont.getFullPathName(),
                                                 0, 48);
    auto plugin = edit->getPluginCache().createNewPlugin (state);
    REQUIRE (plugin != nullptr);

    auto* instrument = dynamic_cast<InstrumentPlugin*> (plugin.get());
    REQUIRE (instrument != nullptr);
    REQUIRE (instrument->isLoaded());
}
