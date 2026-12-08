// SPDX-License-Identifier: AGPL-3.0-or-later
#include "Sound/SfizzSource.h"

#if PRW_HAS_SFIZZ

#include <cmath>

#include <sfizz.h>

namespace prw {

SfizzSource::SfizzSource()
{
    synth_ = sfizz_create_synth();
}

SfizzSource::~SfizzSource()
{
    if (synth_ != nullptr)
        sfizz_free (static_cast<sfizz_synth_t*> (synth_));
}

juce::String SfizzSource::getId() const
{
    return "sfizz.sfz";
}

bool SfizzSource::load (const juce::File& file, juce::String& error)
{
    error.clear();

    if (synth_ == nullptr)
    {
        error = "sfizz synthesizer was not created";
        return false;
    }

    if (! file.existsAsFile())
    {
        error = "SFZ file not found: " + file.getFullPathName();
        return false;
    }

    if (! sfizz_load_file (static_cast<sfizz_synth_t*> (synth_), file.getFullPathName().toRawUTF8()))
    {
        error = "Failed to load SFZ: " + file.getFullPathName();
        loaded_ = false;
        return false;
    }

    loaded_ = true;
    return true;
}

void SfizzSource::prepare (double sampleRate, int maxBlockSize)
{
    if (synth_ == nullptr)
        return;

    if (std::isfinite (sampleRate) && sampleRate > 0.0)
        sfizz_set_sample_rate (static_cast<sfizz_synth_t*> (synth_), static_cast<float> (sampleRate));

    maxBlockSize_ = juce::jmax (1, maxBlockSize);
    sfizz_set_samples_per_block (static_cast<sfizz_synth_t*> (synth_), maxBlockSize_);

    reset();
}

void SfizzSource::reset()
{
    if (synth_ != nullptr)
        sfizz_all_sound_off (static_cast<sfizz_synth_t*> (synth_));
}

void SfizzSource::handleMidi (const juce::MidiMessage& message)
{
    if (synth_ == nullptr)
        return;

    auto* synth = static_cast<sfizz_synth_t*> (synth_);

    if (message.isNoteOn())
        sfizz_send_note_on (synth, 0, message.getNoteNumber(), message.getVelocity());
    else if (message.isNoteOff())
        sfizz_send_note_off (synth, 0, message.getNoteNumber(), 0);
    else if (message.isAllNotesOff() || message.isAllSoundOff())
        sfizz_all_sound_off (synth);
}

void SfizzSource::render (juce::AudioBuffer<float>& buffer, int startSample, int numSamples)
{
    if (synth_ == nullptr || ! loaded_ || numSamples <= 0 || startSample < 0
        || buffer.getNumChannels() < 2
        || numSamples > buffer.getNumSamples() - startSample)
        return;

    int done = 0;

    while (done < numSamples)
    {
        const auto chunk = juce::jmin (maxBlockSize_, numSamples - done);
        float* channels[2] = {
            buffer.getWritePointer (0, startSample + done),
            buffer.getWritePointer (1, startSample + done)
        };

        sfizz_render_block (static_cast<sfizz_synth_t*> (synth_), channels, 2, chunk);
        done += chunk;
    }
}

InstrumentCapabilities SfizzSource::capabilities() const
{
    return { 1, {}, false };
}

} // namespace prw

#endif
