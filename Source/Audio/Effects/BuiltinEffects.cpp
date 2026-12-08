// SPDX-License-Identifier: AGPL-3.0-or-later
#include "Audio/Effects/BuiltinEffects.h"

#include <algorithm>

namespace prw {

namespace {

constexpr double twoPi = 6.28318530717958647692;

double clampSampleRate (double sampleRate)
{
    return (std::isfinite (sampleRate) && sampleRate > 0.0) ? sampleRate : 48000.0;
}

double dbToGain (double db)
{
    return std::pow (10.0, db / 20.0);
}

EffectParameter makeParameter (const char* id, const char* name, float minValue, float maxValue,
                               float defaultValue, float step, const char* suffix)
{
    EffectParameter parameter;
    parameter.id = id;
    parameter.name = name;
    parameter.minValue = minValue;
    parameter.maxValue = maxValue;
    parameter.defaultValue = defaultValue;
    parameter.step = step;
    parameter.suffix = suffix;
    return parameter;
}

} // namespace

void Biquad::reset()
{
    z1[0] = z1[1] = z2[0] = z2[1] = 0.0f;
}

float Biquad::processSample (int channel, float input)
{
    const auto output = b0 * input + z1[channel];
    z1[channel] = b1 * input - a1 * output + z2[channel];
    z2[channel] = b2 * input - a2 * output;
    return output;
}

void Biquad::configure (bool highPass, double sampleRate, double frequency, double q)
{
    if (! std::isfinite (sampleRate) || sampleRate <= 0.0)
        return;

    const auto clampedFrequency = juce::jlimit (10.0, sampleRate * 0.45, frequency);
    const auto clampedQ = juce::jmax (0.05, q);
    const auto w0 = twoPi * clampedFrequency / sampleRate;
    const auto cosW = std::cos (w0);
    const auto sinW = std::sin (w0);
    const auto alpha = sinW / (2.0 * clampedQ);
    const auto a0 = 1.0 + alpha;

    if (highPass)
    {
        b0 = static_cast<float> ((1.0 + cosW) * 0.5 / a0);
        b1 = static_cast<float> (-(1.0 + cosW) / a0);
        b2 = b0;
    }
    else
    {
        b0 = static_cast<float> ((1.0 - cosW) * 0.5 / a0);
        b1 = static_cast<float> ((1.0 - cosW) / a0);
        b2 = b0;
    }

    a1 = static_cast<float> (-2.0 * cosW / a0);
    a2 = static_cast<float> ((1.0 - alpha) / a0);
}

void EqEffect::setCutoffHz (double hz)
{
    cutoffHz_.store (juce::jlimit (20.0, 20000.0, hz));
    dirty_.store (true);
}

void EqEffect::setGainDb (double db)
{
    gainDb_.store (juce::jlimit (-24.0, 24.0, db));
    dirty_.store (true);
}

juce::Array<EffectParameter> EqEffect::getParameters() const
{
    juce::Array<EffectParameter> parameters;
    parameters.add (makeParameter ("cutoff", "Cutoff", 20.0f, 20000.0f, 8000.0f, 1.0f, "Hz"));
    parameters.add (makeParameter ("gainDb", "Gain", -24.0f, 24.0f, 0.0f, 0.1f, "dB"));
    return parameters;
}

float EqEffect::getParameterValue (const juce::String& id) const
{
    if (id == "cutoff")
        return static_cast<float> (cutoffHz_.load());

    if (id == "gainDb")
        return static_cast<float> (gainDb_.load());

    return 0.0f;
}

bool EqEffect::setParameterValue (const juce::String& id, float value)
{
    const auto parameters = getParameters();

    for (const auto& parameter : parameters)
    {
        if (parameter.id != id)
            continue;

        const auto clamped = parameter.clamp (value);

        if (id == "cutoff")
            setCutoffHz (clamped);
        else if (id == "gainDb")
            setGainDb (clamped);

        return true;
    }

    return false;
}

void EqEffect::updateCoefficients()
{
    filter_.configure (false, sampleRate_, cutoffHz_.load(), 0.707);
}

void EqEffect::prepare (double sampleRate, int maxBlockSize)
{
    juce::ignoreUnused (maxBlockSize);
    sampleRate_ = clampSampleRate (sampleRate);
    updateCoefficients();
    gain_ = static_cast<float> (dbToGain (gainDb_.load()));
    dirty_.store (false);
    reset();
}

void EqEffect::reset()
{
    filter_.reset();
}

void EqEffect::processActive (juce::AudioBuffer<float>& buffer, int startSample, int numSamples)
{
    if (dirty_.exchange (false))
    {
        updateCoefficients();
        gain_ = static_cast<float> (dbToGain (gainDb_.load()));
    }

    for (int channel = 0; channel < buffer.getNumChannels(); ++channel)
        for (int i = 0; i < numSamples; ++i)
        {
            const auto x = buffer.getSample (channel, startSample + i);
            buffer.setSample (channel, startSample + i, filter_.processSample (channel, x) * gain_);
        }
}

void FilterEffect::setCutoffHz (double hz)
{
    cutoffHz_.store (juce::jlimit (20.0, 20000.0, hz));
    dirty_.store (true);
}

void FilterEffect::setResonance (double q)
{
    resonance_.store (juce::jlimit (0.1, 10.0, q));
    dirty_.store (true);
}

void FilterEffect::setHighPass (bool highPass)
{
    highPass_.store (highPass);
    dirty_.store (true);
}

juce::Array<EffectParameter> FilterEffect::getParameters() const
{
    juce::Array<EffectParameter> parameters;
    parameters.add (makeParameter ("cutoff", "Cutoff", 20.0f, 20000.0f, 4000.0f, 1.0f, "Hz"));
    parameters.add (makeParameter ("resonance", "Resonance", 0.1f, 10.0f, 0.707f, 0.001f, ""));

    auto mode = makeParameter ("mode", "Mode", 0.0f, 1.0f, 0.0f, 1.0f, "");
    mode.choices = { "Low-pass", "High-pass" };
    parameters.add (mode);
    return parameters;
}

float FilterEffect::getParameterValue (const juce::String& id) const
{
    if (id == "cutoff")
        return static_cast<float> (cutoffHz_.load());

    if (id == "resonance")
        return static_cast<float> (resonance_.load());

    if (id == "mode")
        return highPass_.load() ? 1.0f : 0.0f;

    return 0.0f;
}

bool FilterEffect::setParameterValue (const juce::String& id, float value)
{
    if (id == "cutoff")
    {
        setCutoffHz (value);
        return true;
    }

    if (id == "resonance")
    {
        setResonance (value);
        return true;
    }

    if (id == "mode")
    {
        setHighPass (value >= 0.5f);
        return true;
    }

    return false;
}

void FilterEffect::updateCoefficients()
{
    filter_.configure (highPass_.load(), sampleRate_, cutoffHz_.load(), resonance_.load());
}

void FilterEffect::prepare (double sampleRate, int maxBlockSize)
{
    juce::ignoreUnused (maxBlockSize);
    sampleRate_ = clampSampleRate (sampleRate);
    updateCoefficients();
    dirty_.store (false);
    reset();
}

void FilterEffect::reset()
{
    filter_.reset();
}

void FilterEffect::processActive (juce::AudioBuffer<float>& buffer, int startSample, int numSamples)
{
    if (dirty_.exchange (false))
        updateCoefficients();

    for (int channel = 0; channel < buffer.getNumChannels(); ++channel)
        for (int i = 0; i < numSamples; ++i)
            buffer.setSample (channel, startSample + i,
                              filter_.processSample (channel, buffer.getSample (channel, startSample + i)));
}

void CompressorEffect::setThresholdDb (double db)
{
    thresholdDb_.store (juce::jlimit (-60.0, 0.0, db));
}

void CompressorEffect::setRatio (double ratio)
{
    ratio_.store (juce::jlimit (1.0, 20.0, ratio));
}

void CompressorEffect::setAttackMs (double ms)
{
    attackMs_.store (juce::jlimit (0.1, 100.0, ms));
    dirty_.store (true);
}

void CompressorEffect::setReleaseMs (double ms)
{
    releaseMs_.store (juce::jlimit (1.0, 1000.0, ms));
    dirty_.store (true);
}

juce::Array<EffectParameter> CompressorEffect::getParameters() const
{
    juce::Array<EffectParameter> parameters;
    parameters.add (makeParameter ("thresholdDb", "Threshold", -60.0f, 0.0f, -18.0f, 0.1f, "dB"));
    parameters.add (makeParameter ("ratio", "Ratio", 1.0f, 20.0f, 4.0f, 0.1f, ":1"));
    parameters.add (makeParameter ("attackMs", "Attack", 0.1f, 100.0f, 5.0f, 0.1f, "ms"));
    parameters.add (makeParameter ("releaseMs", "Release", 1.0f, 1000.0f, 80.0f, 1.0f, "ms"));
    return parameters;
}

float CompressorEffect::getParameterValue (const juce::String& id) const
{
    if (id == "thresholdDb")
        return static_cast<float> (thresholdDb_.load());

    if (id == "ratio")
        return static_cast<float> (ratio_.load());

    if (id == "attackMs")
        return static_cast<float> (attackMs_.load());

    if (id == "releaseMs")
        return static_cast<float> (releaseMs_.load());

    return 0.0f;
}

bool CompressorEffect::setParameterValue (const juce::String& id, float value)
{
    const auto parameters = getParameters();

    for (const auto& parameter : parameters)
    {
        if (parameter.id != id)
            continue;

        const auto clamped = parameter.clamp (value);

        if (id == "thresholdDb")
            setThresholdDb (clamped);
        else if (id == "ratio")
            setRatio (clamped);
        else if (id == "attackMs")
            setAttackMs (clamped);
        else if (id == "releaseMs")
            setReleaseMs (clamped);

        return true;
    }

    return false;
}

void CompressorEffect::updateCoefficients()
{
    attackCoefficient_ = static_cast<float> (
        std::exp (-1.0 / (sampleRate_ * attackMs_.load() / 1000.0)));
    releaseCoefficient_ = static_cast<float> (
        std::exp (-1.0 / (sampleRate_ * releaseMs_.load() / 1000.0)));
}

void CompressorEffect::prepare (double sampleRate, int maxBlockSize)
{
    juce::ignoreUnused (maxBlockSize);
    sampleRate_ = clampSampleRate (sampleRate);
    updateCoefficients();
    dirty_.store (false);
    reset();
}

void CompressorEffect::reset()
{
    envelope_ = 0.0f;
}

void CompressorEffect::processActive (juce::AudioBuffer<float>& buffer, int startSample, int numSamples)
{
    if (dirty_.exchange (false))
        updateCoefficients();

    const auto threshold = static_cast<float> (dbToGain (thresholdDb_.load()));
    const auto ratio = static_cast<float> (ratio_.load());

    for (int i = 0; i < numSamples; ++i)
    {
        float level = 0.0f;

        for (int channel = 0; channel < buffer.getNumChannels(); ++channel)
            level = juce::jmax (level, std::abs (buffer.getSample (channel, startSample + i)));

        const auto coefficient = level > envelope_ ? attackCoefficient_ : releaseCoefficient_;
        envelope_ = coefficient * envelope_ + (1.0f - coefficient) * level;

        auto gain = 1.0f;

        if (envelope_ > threshold && threshold > 0.0f)
            gain = (threshold + (envelope_ - threshold) / ratio) / envelope_;

        for (int channel = 0; channel < buffer.getNumChannels(); ++channel)
            buffer.setSample (channel, startSample + i,
                              buffer.getSample (channel, startSample + i) * gain);
    }
}

void DelayEffect::setDelayMs (double ms)
{
    delayMs_.store (juce::jlimit (1.0, 2000.0, ms));
    dirty_.store (true);
}

void DelayEffect::setFeedback (double feedback)
{
    feedback_.store (juce::jlimit (0.0, 0.95, feedback));
}

void DelayEffect::setMix (double mix)
{
    mix_.store (juce::jlimit (0.0, 1.0, mix));
}

juce::Array<EffectParameter> DelayEffect::getParameters() const
{
    juce::Array<EffectParameter> parameters;
    parameters.add (makeParameter ("delayMs", "Delay", 1.0f, 2000.0f, 250.0f, 1.0f, "ms"));
    parameters.add (makeParameter ("feedback", "Feedback", 0.0f, 0.95f, 0.35f, 0.01f, ""));
    parameters.add (makeParameter ("mix", "Mix", 0.0f, 1.0f, 0.3f, 0.01f, ""));
    return parameters;
}

float DelayEffect::getParameterValue (const juce::String& id) const
{
    if (id == "delayMs")
        return static_cast<float> (delayMs_.load());

    if (id == "feedback")
        return static_cast<float> (feedback_.load());

    if (id == "mix")
        return static_cast<float> (mix_.load());

    return 0.0f;
}

bool DelayEffect::setParameterValue (const juce::String& id, float value)
{
    const auto parameters = getParameters();

    for (const auto& parameter : parameters)
    {
        if (parameter.id != id)
            continue;

        const auto clamped = parameter.clamp (value);

        if (id == "delayMs")
            setDelayMs (clamped);
        else if (id == "feedback")
            setFeedback (clamped);
        else if (id == "mix")
            setMix (clamped);

        return true;
    }

    return false;
}

void DelayEffect::prepare (double sampleRate, int maxBlockSize)
{
    juce::ignoreUnused (maxBlockSize);
    sampleRate_ = clampSampleRate (sampleRate);
    const auto maxSamples = static_cast<int> (std::ceil (sampleRate_ * 2.0)) + 2;
    delay_[0].assign (static_cast<std::size_t> (maxSamples), 0.0f);
    delay_[1].assign (static_cast<std::size_t> (maxSamples), 0.0f);
    writeIndex_ = 0;
    updateDelayLength();
    dirty_.store (false);
}

void DelayEffect::updateDelayLength()
{
    const auto maxSamples = static_cast<int> (delay_[0].size());

    if (maxSamples <= 1)
        return;

    delaySamples_ = juce::jlimit (1, maxSamples - 1,
                                  static_cast<int> (std::lround (delayMs_.load() / 1000.0 * sampleRate_)));
}

void DelayEffect::reset()
{
    std::fill (delay_[0].begin(), delay_[0].end(), 0.0f);
    std::fill (delay_[1].begin(), delay_[1].end(), 0.0f);
    writeIndex_ = 0;
}

void DelayEffect::processActive (juce::AudioBuffer<float>& buffer, int startSample, int numSamples)
{
    if (dirty_.exchange (false))
        updateDelayLength();

    const auto size = static_cast<int> (delay_[0].size());

    if (size <= 1)
        return;

    const auto channels = juce::jmin (2, buffer.getNumChannels());
    const auto feedback = static_cast<float> (feedback_.load());
    const auto mix = static_cast<float> (mix_.load());

    for (int i = 0; i < numSamples; ++i)
    {
        auto readIndex = writeIndex_ - delaySamples_;

        if (readIndex < 0)
            readIndex += size;

        for (int channel = 0; channel < channels; ++channel)
        {
            const auto input = buffer.getSample (channel, startSample + i);
            const auto delayed = delay_[channel][static_cast<std::size_t> (readIndex)];

            delay_[channel][static_cast<std::size_t> (writeIndex_)] =
                input + delayed * feedback;

            const auto output = input * (1.0f - mix) + delayed * mix;

            buffer.setSample (channel, startSample + i, output);
        }

        if (++writeIndex_ >= size)
            writeIndex_ = 0;
    }
}

void ReverbEffect::setRoomSize (double size)
{
    roomSize_.store (juce::jlimit (0.0, 1.0, size));
    dirty_.store (true);
}

void ReverbEffect::setDamping (double damping)
{
    damping_.store (juce::jlimit (0.0, 1.0, damping));
    dirty_.store (true);
}

void ReverbEffect::setMix (double mix)
{
    mix_.store (juce::jlimit (0.0, 1.0, mix));
    dirty_.store (true);
}

juce::Array<EffectParameter> ReverbEffect::getParameters() const
{
    juce::Array<EffectParameter> parameters;
    parameters.add (makeParameter ("roomSize", "Room", 0.0f, 1.0f, 0.5f, 0.01f, ""));
    parameters.add (makeParameter ("damping", "Damping", 0.0f, 1.0f, 0.4f, 0.01f, ""));
    parameters.add (makeParameter ("mix", "Mix", 0.0f, 1.0f, 0.25f, 0.01f, ""));
    return parameters;
}

float ReverbEffect::getParameterValue (const juce::String& id) const
{
    if (id == "roomSize")
        return static_cast<float> (roomSize_.load());

    if (id == "damping")
        return static_cast<float> (damping_.load());

    if (id == "mix")
        return static_cast<float> (mix_.load());

    return 0.0f;
}

bool ReverbEffect::setParameterValue (const juce::String& id, float value)
{
    const auto parameters = getParameters();

    for (const auto& parameter : parameters)
    {
        if (parameter.id != id)
            continue;

        const auto clamped = parameter.clamp (value);

        if (id == "roomSize")
            setRoomSize (clamped);
        else if (id == "damping")
            setDamping (clamped);
        else if (id == "mix")
            setMix (clamped);

        return true;
    }

    return false;
}

void ReverbEffect::updateParameters()
{
    juce::Reverb::Parameters parameters;
    parameters.roomSize = static_cast<float> (roomSize_.load());
    parameters.damping = static_cast<float> (damping_.load());
    parameters.wetLevel = static_cast<float> (mix_.load());
    parameters.dryLevel = static_cast<float> (1.0 - mix_.load());
    parameters.width = 1.0f;
    parameters.freezeMode = 0.0f;
    reverb_.setParameters (parameters);
}

void ReverbEffect::prepare (double sampleRate, int maxBlockSize)
{
    juce::ignoreUnused (maxBlockSize);
    reverb_.setSampleRate (clampSampleRate (sampleRate));
    updateParameters();
    dirty_.store (false);
    reset();
}

void ReverbEffect::reset()
{
    reverb_.reset();
}

void ReverbEffect::processActive (juce::AudioBuffer<float>& buffer, int startSample, int numSamples)
{
    if (dirty_.exchange (false))
        updateParameters();

    if (buffer.getNumChannels() < 2)
        return;

    reverb_.processStereo (buffer.getWritePointer (0, startSample),
                           buffer.getWritePointer (1, startSample),
                           numSamples);
}

void SaturationEffect::setDrive (double drive)
{
    drive_.store (juce::jlimit (1.0, 20.0, drive));
}

void SaturationEffect::setMix (double mix)
{
    mix_.store (juce::jlimit (0.0, 1.0, mix));
}

juce::Array<EffectParameter> SaturationEffect::getParameters() const
{
    juce::Array<EffectParameter> parameters;
    parameters.add (makeParameter ("drive", "Drive", 1.0f, 20.0f, 3.0f, 0.1f, ""));
    parameters.add (makeParameter ("mix", "Mix", 0.0f, 1.0f, 1.0f, 0.01f, ""));
    return parameters;
}

float SaturationEffect::getParameterValue (const juce::String& id) const
{
    if (id == "drive")
        return static_cast<float> (drive_.load());

    if (id == "mix")
        return static_cast<float> (mix_.load());

    return 0.0f;
}

bool SaturationEffect::setParameterValue (const juce::String& id, float value)
{
    const auto parameters = getParameters();

    for (const auto& parameter : parameters)
    {
        if (parameter.id != id)
            continue;

        const auto clamped = parameter.clamp (value);

        if (id == "drive")
            setDrive (clamped);
        else if (id == "mix")
            setMix (clamped);

        return true;
    }

    return false;
}

void SaturationEffect::prepare (double sampleRate, int maxBlockSize)
{
    juce::ignoreUnused (sampleRate, maxBlockSize);
}

void SaturationEffect::reset()
{
}

void SaturationEffect::processActive (juce::AudioBuffer<float>& buffer, int startSample, int numSamples)
{
    const auto drive = static_cast<float> (drive_.load());
    const auto mix = static_cast<float> (mix_.load());

    for (int channel = 0; channel < buffer.getNumChannels(); ++channel)
        for (int i = 0; i < numSamples; ++i)
        {
            const auto input = buffer.getSample (channel, startSample + i);
            const auto saturated = std::tanh (input * drive);
            buffer.setSample (channel, startSample + i, input * (1.0f - mix) + saturated * mix);
        }
}

void ModulationEffect::setRateHz (double hz)
{
    rateHz_.store (juce::jlimit (0.1, 20.0, hz));
}

void ModulationEffect::setDepth (double depth)
{
    depth_.store (juce::jlimit (0.0, 1.0, depth));
}

juce::Array<EffectParameter> ModulationEffect::getParameters() const
{
    juce::Array<EffectParameter> parameters;
    parameters.add (makeParameter ("rateHz", "Rate", 0.1f, 20.0f, 4.0f, 0.1f, "Hz"));
    parameters.add (makeParameter ("depth", "Depth", 0.0f, 1.0f, 0.5f, 0.01f, ""));
    return parameters;
}

float ModulationEffect::getParameterValue (const juce::String& id) const
{
    if (id == "rateHz")
        return static_cast<float> (rateHz_.load());

    if (id == "depth")
        return static_cast<float> (depth_.load());

    return 0.0f;
}

bool ModulationEffect::setParameterValue (const juce::String& id, float value)
{
    const auto parameters = getParameters();

    for (const auto& parameter : parameters)
    {
        if (parameter.id != id)
            continue;

        const auto clamped = parameter.clamp (value);

        if (id == "rateHz")
            setRateHz (clamped);
        else if (id == "depth")
            setDepth (clamped);

        return true;
    }

    return false;
}

void ModulationEffect::prepare (double sampleRate, int maxBlockSize)
{
    juce::ignoreUnused (maxBlockSize);
    sampleRate_ = clampSampleRate (sampleRate);
    phase_ = 0.0;
}

void ModulationEffect::reset()
{
    phase_ = 0.0;
}

void ModulationEffect::processActive (juce::AudioBuffer<float>& buffer, int startSample, int numSamples)
{
    const auto rateHz = rateHz_.load();
    const auto depth = depth_.load();
    const auto increment = twoPi * rateHz / sampleRate_;

    for (int i = 0; i < numSamples; ++i)
    {
        const auto lfo = 0.5 + 0.5 * std::sin (phase_);
        const auto gain = static_cast<float> ((1.0 - depth) + depth * lfo);

        for (int channel = 0; channel < buffer.getNumChannels(); ++channel)
            buffer.setSample (channel, startSample + i,
                              buffer.getSample (channel, startSample + i) * gain);

        phase_ += increment;

        if (phase_ >= twoPi)
            phase_ -= twoPi;
    }
}

std::unique_ptr<AudioEffect> createBuiltinEffect (const juce::String& effectKind)
{
    const auto kind = effectKind.trim().toLowerCase();

    if (kind == "filter")
        return std::make_unique<FilterEffect>();

    if (kind == "compressor")
        return std::make_unique<CompressorEffect>();

    if (kind == "delay")
        return std::make_unique<DelayEffect>();

    if (kind == "reverb")
        return std::make_unique<ReverbEffect>();

    if (kind == "saturation")
        return std::make_unique<SaturationEffect>();

    if (kind == "tremolo")
        return std::make_unique<ModulationEffect>();

    return std::make_unique<EqEffect>();
}

EffectSetting makeDefaultEffectSetting (const juce::String& effectKind)
{
    EffectSetting setting;
    setting.kind = effectKind.trim().toLowerCase();

    if (auto effect = createBuiltinEffect (setting.kind))
        for (const auto& parameter : effect->getParameters())
            setting.params.set (parameter.id, static_cast<double> (parameter.defaultValue));

    return setting;
}

} // namespace prw
