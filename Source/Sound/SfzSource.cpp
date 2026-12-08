// SPDX-License-Identifier: AGPL-3.0-or-later
#include "Sound/SfzSource.h"

#include <cmath>
#include <memory>
#include <utility>

#include <juce_audio_formats/juce_audio_formats.h>

namespace prw {

namespace {

juce::String sectionTag (const juce::String& line)
{
    const auto trimmed = line.trim();

    if (! trimmed.startsWithChar ('<'))
        return {};

    auto tag = trimmed.fromFirstOccurrenceOf ("<", false, false)
                    .upToFirstOccurrenceOf (">", false, false)
                    .trim()
                    .toLowerCase();

    if (tag.startsWithChar ('/'))
        tag = tag.substring (1);

    return tag;
}

} // namespace

juce::String SfzSource::getId() const
{
    return "sfz.sample";
}

bool SfzSource::load (const juce::File& file, juce::String& error)
{
    error.clear();
    reset();
    regions_.clear();

    if (! file.existsAsFile())
    {
        error = "SFZ file not found: " + file.getFullPathName();
        return false;
    }

    juce::AudioFormatManager formats;
    formats.registerBasicFormats();

    const auto lines = juce::StringArray::fromLines (file.loadFileAsString());

    juce::String currentSection;
    juce::String defaultPath;
    std::vector<std::pair<juce::String, juce::String>> opcodes;
    bool failed = false;
    juce::String failure;

    const auto stringValue = [&opcodes] (const juce::String& key) -> juce::String
    {
        for (const auto& entry : opcodes)
            if (entry.first == key)
                return entry.second;

        return {};
    };

    const auto intValue = [&stringValue] (const juce::String& key, int fallback) -> int
    {
        const auto value = stringValue (key);

        if (value.isNotEmpty())
            return value.getIntValue();

        return fallback;
    };

    const auto finalizeRegion = [&]
    {
        if (currentSection == "region" && ! opcodes.empty() && ! failed)
        {
            auto sampleName = stringValue ("sample");

            if (sampleName.isNotEmpty())
            {
                while (sampleName.startsWith ("./") || sampleName.startsWith (".\\"))
                    sampleName = sampleName.substring (2);

                auto baseDirectory = file.getParentDirectory();

                if (defaultPath.isNotEmpty() && defaultPath != "." && defaultPath != ".\\")
                    baseDirectory = baseDirectory.getChildFile (defaultPath);

                const auto sampleFile = baseDirectory.getChildFile (sampleName);

                if (! sampleFile.existsAsFile())
                {
                    failed = true;
                    failure = "SFZ sample not found: " + sampleFile.getFullPathName();
                }
                else if (auto reader = std::unique_ptr<juce::AudioFormatReader> (
                             formats.createReaderFor (sampleFile)))
                {
                    if (reader->lengthInSamples <= 0)
                    {
                        failed = true;
                        failure = "Empty sample: " + sampleFile.getFullPathName();
                    }
                    else
                    {
                        Region region;
                        const auto numSamples = static_cast<int> (
                            juce::jmin<juce::int64> (reader->lengthInSamples, (juce::int64) 1 << 24));
                        const auto numChannels = juce::jmax (1, static_cast<int> (reader->numChannels));

                        region.sample.setSize (numChannels, numSamples);
                        reader->read (&region.sample, 0, numSamples, 0, true, numChannels > 1);
                        region.sampleRate = reader->sampleRate > 0.0 ? reader->sampleRate
                                                                     : outputSampleRate_;
                        region.keyCenter = intValue ("pitch_keycenter", 60);
                        region.lowKey = intValue ("lokey", 0);
                        region.highKey = intValue ("hikey", 127);
                        region.lowVelocity = intValue ("lovel", 0);
                        region.highVelocity = intValue ("hivel", 127);
                        regions_.push_back (std::move (region));
                    }
                }
                else
                {
                    failed = true;
                    failure = "Could not read sample: " + sampleFile.getFullPathName();
                }
            }
        }

        opcodes.clear();
    };

    for (const auto& rawLine : lines)
    {
        const auto trimmed = rawLine.trim();

        if (trimmed.isEmpty() || trimmed.startsWith ("//"))
            continue;

        if (trimmed.startsWithChar ('<'))
        {
            finalizeRegion();
            currentSection = sectionTag (trimmed);
            continue;
        }

        const auto equals = trimmed.indexOfChar ('=');

        if (equals <= 0)
            continue;

        const auto key = trimmed.substring (0, equals).trim().toLowerCase();
        const auto value = trimmed.substring (equals + 1).trim();

        if (currentSection == "region")
            opcodes.emplace_back (key, value);
        else if (currentSection == "control" && key == "default_path")
            defaultPath = value;
    }

    finalizeRegion();

    if (failed)
    {
        error = failure;
        regions_.clear();
        return false;
    }

    if (regions_.empty())
    {
        error = "No playable <region> found in " + file.getFileName();
        return false;
    }

    return true;
}

void SfzSource::prepare (double sampleRate, int maxBlockSize)
{
    juce::ignoreUnused (maxBlockSize);

    if (std::isfinite (sampleRate) && sampleRate > 0.0)
        outputSampleRate_ = sampleRate;

    reset();
}

void SfzSource::reset()
{
    for (auto& voice : voices_)
    {
        voice.active = false;
        voice.position = 0.0;
    }
}

void SfzSource::startVoice (int note, int velocity)
{
    if (velocity <= 0 || regions_.empty())
        return;

    int regionIndex = -1;

    for (std::size_t i = 0; i < regions_.size(); ++i)
    {
        const auto& region = regions_[i];

        if (note >= region.lowKey && note <= region.highKey
            && velocity >= region.lowVelocity && velocity <= region.highVelocity)
        {
            regionIndex = static_cast<int> (i);
            break;
        }
    }

    if (regionIndex < 0)
        regionIndex = 0;

    Voice* voice = nullptr;

    for (auto& candidate : voices_)
    {
        if (! candidate.active)
        {
            voice = &candidate;
            break;
        }
    }

    if (voice == nullptr)
        voice = &voices_[0];

    const auto& region = regions_[static_cast<std::size_t> (regionIndex)];

    voice->active = true;
    voice->note = note;
    voice->region = regionIndex;
    voice->position = 0.0;
    voice->gain = static_cast<float> (velocity) / 127.0f;
    voice->increment = std::pow (2.0, (note - region.keyCenter) / 12.0)
                       * region.sampleRate / outputSampleRate_;
}

void SfzSource::stopVoice (int note)
{
    for (auto& voice : voices_)
        if (voice.active && voice.note == note)
            voice.active = false;
}

void SfzSource::handleMidi (const juce::MidiMessage& message)
{
    if (message.isNoteOn())
        startVoice (message.getNoteNumber(), message.getVelocity());
    else if (message.isNoteOff())
        stopVoice (message.getNoteNumber());
    else if (message.isAllNotesOff() || message.isAllSoundOff())
        reset();
}

void SfzSource::render (juce::AudioBuffer<float>& buffer, int startSample, int numSamples)
{
    if (regions_.empty() || numSamples <= 0 || startSample < 0
        || numSamples > buffer.getNumSamples() - startSample
        || buffer.getNumChannels() < 1)
        return;

    for (int i = 0; i < numSamples; ++i)
    {
        float mix = 0.0f;

        for (auto& voice : voices_)
        {
            if (! voice.active)
                continue;

            const auto& region = regions_[static_cast<std::size_t> (voice.region)];
            const auto length = region.sample.getNumSamples();

            if (length < 2 || voice.position >= static_cast<double> (length - 1))
            {
                voice.active = false;
                continue;
            }

            const auto index = static_cast<int> (std::floor (voice.position));
            const auto fraction = voice.position - static_cast<double> (index);
            const auto s0 = region.sample.getSample (0, index);
            const auto s1 = region.sample.getSample (0, index + 1 < length ? index + 1 : index);

            mix += static_cast<float> (static_cast<double> (s0)
                                       + (static_cast<double> (s1) - static_cast<double> (s0)) * fraction)
                   * voice.gain;

            voice.position += voice.increment;
        }

        for (int channel = 0; channel < buffer.getNumChannels(); ++channel)
            buffer.addSample (channel, startSample + i, mix);
    }
}

InstrumentCapabilities SfzSource::capabilities() const
{
    return { 1, {}, false };
}

} // namespace prw
