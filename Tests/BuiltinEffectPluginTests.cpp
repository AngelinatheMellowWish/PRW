// SPDX-License-Identifier: AGPL-3.0-or-later
#include <catch2/catch_test_macros.hpp>

#include <cmath>

#include <tracktion_engine/tracktion_engine.h>

#include "Core/EngineContext.h"
#include "Plugins/BuiltinEffectPlugin.h"

using namespace prw;

TEST_CASE ("built-in effect plugin is created and processes audio")
{
    EngineContext context;
    auto edit = context.createEdit ("fx");
    REQUIRE (edit != nullptr);

    const auto state = BuiltinEffectPlugin::create ("delay");
    auto plugin = edit->getPluginCache().createNewPlugin (state);

    REQUIRE (plugin != nullptr);
    REQUIRE (plugin->getPluginType() == juce::String (BuiltinEffectPlugin::xmlTypeName));
    REQUIRE (plugin->getName().contains ("Delay"));

    juce::AudioBuffer<float> buffer (2, 2048);

    for (int channel = 0; channel < 2; ++channel)
        for (int sample = 0; sample < buffer.getNumSamples(); ++sample)
            buffer.setSample (channel, sample,
                              static_cast<float> (0.5 * std::sin (
                                  2.0 * 3.141592653589793 * 440.0 * sample / 48000.0)));

    tracktion::engine::MidiMessageArray midi;
    tracktion::engine::PluginRenderContext renderContext (
        &buffer, juce::AudioChannelSet::stereo(), 0, buffer.getNumSamples(),
        &midi, 0.0, tracktion::TimeRange(), false, false, true, true);

    plugin->applyToBuffer (renderContext);

    bool finite = true;

    for (int channel = 0; channel < buffer.getNumChannels(); ++channel)
        for (int sample = 0; sample < buffer.getNumSamples(); ++sample)
            if (! std::isfinite (buffer.getSample (channel, sample)))
                finite = false;

    REQUIRE (finite);
}

TEST_CASE ("built-in effect plugin maps every effect kind")
{
    for (const auto kind : { "eq", "filter", "compressor", "delay",
                              "reverb", "saturation", "tremolo" })
    {
        const auto effect = BuiltinEffectPlugin::createEffect (kind);
        REQUIRE (effect != nullptr);
        REQUIRE (effect->getName().isNotEmpty());
    }
}

TEST_CASE ("built-in effect plugin applies stored parameters")
{
    auto setting = makeDefaultEffectSetting ("delay");
    setting.params.set ("delayMs", 100.0);
    setting.params.set ("mix", 0.5);

    EngineContext context;
    auto edit = context.createEdit ("fx-params");
    const auto state = BuiltinEffectPlugin::create (setting);
    auto plugin = edit->getPluginCache().createNewPlugin (state);
    REQUIRE (plugin != nullptr);

    auto* builtin = dynamic_cast<BuiltinEffectPlugin*> (plugin.get());
    REQUIRE (builtin != nullptr);
    REQUIRE (builtin->getParameterValue ("delayMs") == 100.0f);
    REQUIRE (builtin->getParameterValue ("mix") == 0.5f);

    REQUIRE (builtin->setParameterValue ("mix", 0.75f));
    REQUIRE (builtin->getParameterValue ("mix") == 0.75f);
    REQUIRE_FALSE (builtin->setParameterValue ("nope", 0.0f));
}
