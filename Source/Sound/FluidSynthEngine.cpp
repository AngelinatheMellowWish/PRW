// SPDX-License-Identifier: AGPL-3.0-or-later
#include "Sound/FluidSynthEngine.h"

#include <fluidsynth.h>

#include <cmath>
#include <utility>

namespace prw {

namespace {

juce::String lastSynthError (_fluid_synth_t* synth)
{
    const char* message = synth != nullptr ? fluid_synth_error (synth) : nullptr;
    return (message != nullptr && *message != '\0')
               ? juce::String (message)
               : juce::String ("unknown FluidSynth error");
}

struct RenderScope
{
    explicit RenderScope (std::atomic<bool>& active) : active_ (active) { active_.store (true); }
    ~RenderScope() { active_.store (false); }

    std::atomic<bool>& active_;
};

} // namespace

FluidSynthEngine::FluidSynthEngine (double sampleRate)
{
    if (std::isfinite (sampleRate) && sampleRate > 0.0)
        sampleRate_ = sampleRate;

    programs_.fill ({ -1, -1 });
    createSynth();
}

FluidSynthEngine::FluidSynthEngine (FluidSynthEngine&& other) noexcept
    : settings_ (other.settings_),
      synth_ (other.synth_),
      bankFile_ (std::move (other.bankFile_)),
      sampleRate_ (other.sampleRate_),
      maxBlockSize_ (other.maxBlockSize_),
      soundFontId_ (other.soundFontId_),
      programs_ (other.programs_),
      renderActive_ (other.renderActive_.load())
{
    jassert (! renderActive_.load());

    other.settings_ = nullptr;
    other.synth_ = nullptr;
    other.soundFontId_ = -1;
    other.renderActive_.store (false);
}

FluidSynthEngine& FluidSynthEngine::operator= (FluidSynthEngine&& other) noexcept
{
    if (this != &other)
    {
        jassert (! renderActive_.load());
        jassert (! other.renderActive_.load());

        destroySynth();

        settings_ = other.settings_;
        synth_ = other.synth_;
        bankFile_ = std::move (other.bankFile_);
        sampleRate_ = other.sampleRate_;
        maxBlockSize_ = other.maxBlockSize_;
        soundFontId_ = other.soundFontId_;
        programs_ = other.programs_;
        renderActive_.store (other.renderActive_.load());

        other.settings_ = nullptr;
        other.synth_ = nullptr;
        other.soundFontId_ = -1;
        other.renderActive_.store (false);
    }

    return *this;
}

FluidSynthEngine::~FluidSynthEngine()
{
    destroySynth();
}

bool FluidSynthEngine::available()
{
    auto* settings = new_fluid_settings();
    if (settings == nullptr)
        return false;

    auto* synth = new_fluid_synth (settings);
    const bool created = synth != nullptr;

    if (synth != nullptr)
        delete_fluid_synth (synth);

    delete_fluid_settings (settings);
    return created;
}

void FluidSynthEngine::destroySynth()
{
    if (synth_ != nullptr)
    {
        delete_fluid_synth (synth_);
        synth_ = nullptr;
    }

    if (settings_ != nullptr)
    {
        delete_fluid_settings (settings_);
        settings_ = nullptr;
    }

    soundFontId_ = -1;
}

bool FluidSynthEngine::createSynth()
{
    destroySynth();
    programs_.fill ({ -1, -1 });

    settings_ = new_fluid_settings();
    if (settings_ == nullptr)
        return false;

    fluid_settings_setnum (settings_, "synth.sample-rate", sampleRate_);
    synth_ = new_fluid_synth (settings_);
    return synth_ != nullptr;
}

void FluidSynthEngine::prepare (double sampleRate, int maxBlockSize)
{
    jassert (! renderActive_.load());

    maxBlockSize_ = maxBlockSize;

    if (! std::isfinite (sampleRate) || sampleRate <= 0.0)
        return;

    if (sampleRate == sampleRate_ && synth_ != nullptr)
        return;

    const bool hadBank = isBankLoaded();
    const auto bankFile = bankFile_;

    sampleRate_ = sampleRate;

    if (! createSynth())
        return;

    if (hadBank && bankFile.existsAsFile())
    {
        juce::String reloadError;
        openBank (bankFile, reloadError);
    }
}

double FluidSynthEngine::getSampleRate() const
{
    return sampleRate_;
}

bool FluidSynthEngine::openBank (const juce::File& file, juce::String& error)
{
    jassert (! renderActive_.load());

    error.clear();

    if (synth_ == nullptr)
    {
        error = "FluidSynth synthesizer was not created";
        return false;
    }

    if (! file.existsAsFile())
    {
        error = "SoundFont file not found: " + file.getFullPathName();
        return false;
    }

    const int newSoundFontId = fluid_synth_sfload (synth_, file.getFullPathName().toRawUTF8(), 1);
    if (newSoundFontId < 0)
    {
        error = "Failed to load SoundFont: " + lastSynthError (synth_);
        return false;
    }

    if (soundFontId_ >= 0)
        fluid_synth_sfunload (synth_, soundFontId_, 1);

    soundFontId_ = newSoundFontId;
    bankFile_ = file;
    programs_.fill ({ -1, -1 });
    return true;
}

bool FluidSynthEngine::selectPreset (int midiChannel, int bank, int preset, juce::String& error)
{
    error.clear();

    if (synth_ == nullptr)
    {
        error = "FluidSynth synthesizer was not created";
        return false;
    }

    if (! isBankLoaded())
    {
        error = "No SoundFont bank is loaded";
        return false;
    }

    if (fluid_synth_program_select (synth_, midiChannel, soundFontId_, bank, preset) != FLUID_OK)
    {
        error = "Failed to select bank " + juce::String (bank) + " preset " + juce::String (preset)
                + ": " + lastSynthError (synth_);
        return false;
    }

    if (midiChannel >= 0 && midiChannel < static_cast<int> (programs_.size()))
        programs_[static_cast<std::size_t> (midiChannel)] = { bank, preset };

    return true;
}

void FluidSynthEngine::noteOn (int midiChannel, int note, int velocity)
{
    if (synth_ != nullptr)
        fluid_synth_noteon (synth_, midiChannel, note, velocity);
}

void FluidSynthEngine::noteOff (int midiChannel, int note)
{
    if (synth_ != nullptr)
        fluid_synth_noteoff (synth_, midiChannel, note);
}

void FluidSynthEngine::allNotesOff (int channel)
{
    if (synth_ != nullptr)
        fluid_synth_all_notes_off (synth_, channel);
}

void FluidSynthEngine::allSoundsOff (int channel)
{
    if (synth_ != nullptr)
        fluid_synth_all_sounds_off (synth_, channel);
}

void FluidSynthEngine::reset()
{
    if (synth_ == nullptr)
        return;

    fluid_synth_system_reset (synth_);
    fluid_synth_all_notes_off (synth_, -1);
    fluid_synth_all_sounds_off (synth_, -1);

    if (! isBankLoaded())
        return;

    for (int channel = 0; channel < static_cast<int> (programs_.size()); ++channel)
    {
        const auto& program = programs_[static_cast<std::size_t> (channel)];

        if (program.first >= 0)
            fluid_synth_program_select (synth_, channel, soundFontId_,
                                        program.first, program.second);
    }
}

bool FluidSynthEngine::getProgram (int midiChannel, int& bank, int& preset) const
{
    bank = -1;
    preset = -1;

    if (synth_ == nullptr)
        return false;

    int soundFontId = -1;
    return fluid_synth_get_program (synth_, juce::jlimit (0, 15, midiChannel),
                                    &soundFontId, &bank, &preset) == FLUID_OK;
}

void FluidSynthEngine::render (juce::AudioBuffer<float>& buffer, int startSample, int numSamples)
{
    if (synth_ == nullptr || numSamples <= 0 || startSample < 0
        || numSamples > buffer.getNumSamples() - startSample
        || buffer.getNumChannels() < 2)
        return;

    const RenderScope renderScope (renderActive_);

    fluid_synth_write_float (synth_,
                             numSamples,
                             buffer.getWritePointer (0, startSample), 0, 1,
                             buffer.getWritePointer (1, startSample), 0, 1);
}

} // namespace prw
