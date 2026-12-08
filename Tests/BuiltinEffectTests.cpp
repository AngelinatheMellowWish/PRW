// SPDX-License-Identifier: AGPL-3.0-or-later
#include <catch2/catch_test_macros.hpp>

#include <cmath>

#include "Audio/Effects/BuiltinEffects.h"

using namespace prw;

namespace {

juce::AudioBuffer<float> makeSine (int numSamples = 48000, double sampleRate = 48000.0)
{
    juce::AudioBuffer<float> buffer (2, numSamples);

    for (int channel = 0; channel < 2; ++channel)
        for (int sample = 0; sample < numSamples; ++sample)
            buffer.setSample (channel, sample,
                              static_cast<float> (0.5 * std::sin (
                                  2.0 * 3.141592653589793 * 440.0 * sample / sampleRate)));

    return buffer;
}

bool isFinite (const juce::AudioBuffer<float>& buffer)
{
    for (int channel = 0; channel < buffer.getNumChannels(); ++channel)
        for (int sample = 0; sample < buffer.getNumSamples(); ++sample)
            if (! std::isfinite (buffer.getSample (channel, sample)))
                return false;

    return true;
}

float maxAbsolute (const juce::AudioBuffer<float>& buffer)
{
    float maximum = 0.0f;

    for (int channel = 0; channel < buffer.getNumChannels(); ++channel)
        for (int sample = 0; sample < buffer.getNumSamples(); ++sample)
            maximum = juce::jmax (maximum, std::abs (buffer.getSample (channel, sample)));

    return maximum;
}

template <typename Effect>
void checkStableAndTransparentBypass (Effect& effect)
{
    const auto original = makeSine();
    auto processed = original;

    effect.prepare (48000.0, 512);
    effect.reset();
    effect.process (processed, 0, processed.getNumSamples());

    REQUIRE (isFinite (processed));
    REQUIRE (maxAbsolute (processed) < 8.0f);

    effect.setBypass (true);
    auto bypassed = original;
    effect.process (bypassed, 0, bypassed.getNumSamples());

    for (int channel = 0; channel < bypassed.getNumChannels(); ++channel)
        for (int sample = 0; sample < bypassed.getNumSamples(); ++sample)
            REQUIRE (bypassed.getSample (channel, sample)
                     == original.getSample (channel, sample));
}

} // namespace

TEST_CASE ("built-in effects are stable and bypass is bit-transparent")
{
    EqEffect eq;
    checkStableAndTransparentBypass (eq);

    FilterEffect filter;
    checkStableAndTransparentBypass (filter);

    CompressorEffect compressor;
    checkStableAndTransparentBypass (compressor);

    DelayEffect delay;
    checkStableAndTransparentBypass (delay);

    ReverbEffect reverb;
    checkStableAndTransparentBypass (reverb);

    SaturationEffect saturation;
    checkStableAndTransparentBypass (saturation);

    ModulationEffect modulation;
    checkStableAndTransparentBypass (modulation);
}

TEST_CASE ("effect parameters are clamped")
{
    EqEffect eq;
    eq.setCutoffHz (0.0);
    REQUIRE (eq.getCutoffHz() == 20.0);
    eq.setGainDb (999.0);
    REQUIRE (eq.getGainDb() == 24.0);

    FilterEffect filter;
    filter.setResonance (0.0);
    REQUIRE (filter.getResonance() == 0.1);

    CompressorEffect compressor;
    compressor.setRatio (0.1);
    REQUIRE (compressor.getRatio() == 1.0);
    compressor.setThresholdDb (-200.0);
    REQUIRE (compressor.getThresholdDb() == -60.0);

    DelayEffect delay;
    delay.setFeedback (5.0);
    REQUIRE (delay.getFeedback() == 0.95);
    delay.setMix (-1.0);
    REQUIRE (delay.getMix() == 0.0);

    SaturationEffect saturation;
    saturation.setDrive (0.0);
    REQUIRE (saturation.getDrive() == 1.0);

    ModulationEffect modulation;
    modulation.setDepth (2.0);
    REQUIRE (modulation.getDepth() == 1.0);
    modulation.setRateHz (0.0);
    REQUIRE (modulation.getRateHz() == 0.1);
}

TEST_CASE ("audio effects expose parameter descriptors")
{
    EqEffect eq;
    const auto params = eq.getParameters();
    REQUIRE (params.size() == 2);
    REQUIRE (params[0].id == "cutoff");
    REQUIRE (params[0].minValue == 20.0f);
    REQUIRE (params[0].maxValue == 20000.0f);

    REQUIRE (eq.setParameterValue ("cutoff", 1000.0f));
    REQUIRE (eq.getParameterValue ("cutoff") == 1000.0f);
    REQUIRE (eq.getCutoffHz() == 1000.0);

    REQUIRE (eq.setParameterValue ("cutoff", 0.0f));
    REQUIRE (eq.getParameterValue ("cutoff") == 20.0f);
    REQUIRE_FALSE (eq.setParameterValue ("unknown", 1.0f));
}

TEST_CASE ("every built-in effect supports parameter round-trip")
{
    const auto check = [] (AudioEffect& effect)
    {
        const auto parameters = effect.getParameters();
        REQUIRE (! parameters.isEmpty());

        for (const auto& parameter : parameters)
        {
            const auto mid = (parameter.minValue + parameter.maxValue) * 0.5f;
            REQUIRE (effect.setParameterValue (parameter.id, mid));
            REQUIRE (std::abs (effect.getParameterValue (parameter.id) - mid)
                     <= juce::jmax (parameter.step, 0.001f));
        }

        REQUIRE_FALSE (effect.setParameterValue ("nope", 0.0f));
    };

    EqEffect eq; check (eq);
    FilterEffect filter; check (filter);
    CompressorEffect comp; check (comp);
    DelayEffect delay; check (delay);
    ReverbEffect reverb; check (reverb);
    SaturationEffect sat; check (sat);
    ModulationEffect trem; check (trem);
}
