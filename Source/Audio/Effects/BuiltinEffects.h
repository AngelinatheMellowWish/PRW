// SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include <atomic>
#include <cmath>
#include <memory>
#include <vector>

#include <juce_audio_basics/juce_audio_basics.h>
#include <juce_core/juce_core.h>

namespace prw {

struct EffectParameter {
    juce::String id;
    juce::String name;
    float minValue = 0.0f;
    float maxValue = 1.0f;
    float defaultValue = 0.0f;
    float step = 0.0f;
    juce::String suffix;
    juce::StringArray choices;

    float clamp (float value) const
    {
        return juce::jlimit (minValue, maxValue, value);
    }
};

struct EffectSetting {
    juce::String kind;
    juce::NamedValueSet params;
};

struct Biquad {
    float b0 = 1.0f, b1 = 0.0f, b2 = 0.0f, a1 = 0.0f, a2 = 0.0f;
    float z1[2] {}, z2[2] {};

    void reset();
    float processSample (int channel, float input);
    void configure (bool highPass, double sampleRate, double frequency, double q);
};

class AudioEffect {
public:
    virtual ~AudioEffect() = default;

    void setBypass (bool bypass) { bypass_ = bypass; }
    bool isBypass() const { return bypass_; }

    void process (juce::AudioBuffer<float>& buffer, int startSample, int numSamples)
    {
        if (! bypass_)
            processActive (buffer, startSample, numSamples);
    }

    virtual void prepare (double sampleRate, int maxBlockSize) = 0;
    virtual void reset() = 0;
    virtual juce::String getName() const = 0;

    virtual juce::Array<EffectParameter> getParameters() const = 0;
    virtual float getParameterValue (const juce::String& id) const = 0;
    virtual bool setParameterValue (const juce::String& id, float value) = 0;

protected:
    virtual void processActive (juce::AudioBuffer<float>& buffer, int startSample, int numSamples) = 0;

private:
    bool bypass_ = false;
};

class EqEffect final : public AudioEffect {
public:
    void setCutoffHz (double hz);
    double getCutoffHz() const { return cutoffHz_.load(); }
    void setGainDb (double db);
    double getGainDb() const { return gainDb_.load(); }

    juce::Array<EffectParameter> getParameters() const override;
    float getParameterValue (const juce::String& id) const override;
    bool setParameterValue (const juce::String& id, float value) override;

    void prepare (double sampleRate, int maxBlockSize) override;
    void reset() override;
    juce::String getName() const override { return "EQ"; }

protected:
    void processActive (juce::AudioBuffer<float>& buffer, int startSample, int numSamples) override;

private:
    void updateCoefficients();

    Biquad filter_;
    double sampleRate_ = 48000.0;
    std::atomic<double> cutoffHz_ { 8000.0 };
    std::atomic<double> gainDb_ { 0.0 };
    std::atomic<bool> dirty_ { true };
    float gain_ = 1.0f;
};

class FilterEffect final : public AudioEffect {
public:
    void setCutoffHz (double hz);
    double getCutoffHz() const { return cutoffHz_.load(); }
    void setResonance (double q);
    double getResonance() const { return resonance_.load(); }
    void setHighPass (bool highPass);
    bool isHighPass() const { return highPass_.load(); }

    juce::Array<EffectParameter> getParameters() const override;
    float getParameterValue (const juce::String& id) const override;
    bool setParameterValue (const juce::String& id, float value) override;

    void prepare (double sampleRate, int maxBlockSize) override;
    void reset() override;
    juce::String getName() const override { return highPass_.load() ? "High-pass" : "Low-pass"; }

protected:
    void processActive (juce::AudioBuffer<float>& buffer, int startSample, int numSamples) override;

private:
    void updateCoefficients();

    Biquad filter_;
    double sampleRate_ = 48000.0;
    std::atomic<double> cutoffHz_ { 4000.0 };
    std::atomic<double> resonance_ { 0.707 };
    std::atomic<bool> highPass_ { false };
    std::atomic<bool> dirty_ { true };
};

class CompressorEffect final : public AudioEffect {
public:
    void setThresholdDb (double db);
    double getThresholdDb() const { return thresholdDb_.load(); }
    void setRatio (double ratio);
    double getRatio() const { return ratio_.load(); }
    void setAttackMs (double ms);
    double getAttackMs() const { return attackMs_.load(); }
    void setReleaseMs (double ms);
    double getReleaseMs() const { return releaseMs_.load(); }

    juce::Array<EffectParameter> getParameters() const override;
    float getParameterValue (const juce::String& id) const override;
    bool setParameterValue (const juce::String& id, float value) override;

    void prepare (double sampleRate, int maxBlockSize) override;
    void reset() override;
    juce::String getName() const override { return "Compressor"; }

protected:
    void processActive (juce::AudioBuffer<float>& buffer, int startSample, int numSamples) override;

private:
    void updateCoefficients();

    double sampleRate_ = 48000.0;
    std::atomic<double> thresholdDb_ { -18.0 };
    std::atomic<double> ratio_ { 4.0 };
    std::atomic<double> attackMs_ { 5.0 };
    std::atomic<double> releaseMs_ { 80.0 };
    std::atomic<bool> dirty_ { true };
    float attackCoefficient_ = 0.0f;
    float releaseCoefficient_ = 0.0f;
    float envelope_ = 0.0f;
};

class DelayEffect final : public AudioEffect {
public:
    void setDelayMs (double ms);
    double getDelayMs() const { return delayMs_.load(); }
    void setFeedback (double feedback);
    double getFeedback() const { return feedback_.load(); }
    void setMix (double mix);
    double getMix() const { return mix_.load(); }

    juce::Array<EffectParameter> getParameters() const override;
    float getParameterValue (const juce::String& id) const override;
    bool setParameterValue (const juce::String& id, float value) override;

    void prepare (double sampleRate, int maxBlockSize) override;
    void reset() override;
    juce::String getName() const override { return "Delay"; }

protected:
    void processActive (juce::AudioBuffer<float>& buffer, int startSample, int numSamples) override;

private:
    void updateDelayLength();

    std::vector<float> delay_[2];
    int writeIndex_ = 0;
    int delaySamples_ = 1;
    double sampleRate_ = 48000.0;
    std::atomic<double> delayMs_ { 250.0 };
    std::atomic<double> feedback_ { 0.35 };
    std::atomic<double> mix_ { 0.3 };
    std::atomic<bool> dirty_ { true };
};

class ReverbEffect final : public AudioEffect {
public:
    void setRoomSize (double size);
    double getRoomSize() const { return roomSize_.load(); }
    void setDamping (double damping);
    double getDamping() const { return damping_.load(); }
    void setMix (double mix);
    double getMix() const { return mix_.load(); }

    juce::Array<EffectParameter> getParameters() const override;
    float getParameterValue (const juce::String& id) const override;
    bool setParameterValue (const juce::String& id, float value) override;

    void prepare (double sampleRate, int maxBlockSize) override;
    void reset() override;
    juce::String getName() const override { return "Reverb"; }

protected:
    void processActive (juce::AudioBuffer<float>& buffer, int startSample, int numSamples) override;

private:
    void updateParameters();

    juce::Reverb reverb_;
    std::atomic<double> roomSize_ { 0.5 };
    std::atomic<double> damping_ { 0.4 };
    std::atomic<double> mix_ { 0.25 };
    std::atomic<bool> dirty_ { true };
};

class SaturationEffect final : public AudioEffect {
public:
    void setDrive (double drive);
    double getDrive() const { return drive_.load(); }
    void setMix (double mix);
    double getMix() const { return mix_.load(); }

    juce::Array<EffectParameter> getParameters() const override;
    float getParameterValue (const juce::String& id) const override;
    bool setParameterValue (const juce::String& id, float value) override;

    void prepare (double sampleRate, int maxBlockSize) override;
    void reset() override;
    juce::String getName() const override { return "Saturation"; }

protected:
    void processActive (juce::AudioBuffer<float>& buffer, int startSample, int numSamples) override;

private:
    std::atomic<double> drive_ { 3.0 };
    std::atomic<double> mix_ { 1.0 };
};

class ModulationEffect final : public AudioEffect {
public:
    void setRateHz (double hz);
    double getRateHz() const { return rateHz_.load(); }
    void setDepth (double depth);
    double getDepth() const { return depth_.load(); }

    juce::Array<EffectParameter> getParameters() const override;
    float getParameterValue (const juce::String& id) const override;
    bool setParameterValue (const juce::String& id, float value) override;

    void prepare (double sampleRate, int maxBlockSize) override;
    void reset() override;
    juce::String getName() const override { return "Tremolo"; }

protected:
    void processActive (juce::AudioBuffer<float>& buffer, int startSample, int numSamples) override;

private:
    double sampleRate_ = 48000.0;
    std::atomic<double> rateHz_ { 4.0 };
    std::atomic<double> depth_ { 0.5 };
    double phase_ = 0.0;
};

std::unique_ptr<AudioEffect> createBuiltinEffect (const juce::String& effectKind);
EffectSetting makeDefaultEffectSetting (const juce::String& effectKind);

} // namespace prw
