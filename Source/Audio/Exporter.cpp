// SPDX-License-Identifier: AGPL-3.0-or-later
#include "Audio/Exporter.h"

#include <algorithm>
#include <cmath>
#include <memory>

#include <juce_audio_formats/juce_audio_formats.h>

namespace prw {

bool Exporter::exportWav (const juce::AudioBuffer<float>& buffer,
                          double sampleRate,
                          const juce::File& file,
                          const WavExportOptions& options,
                          juce::String& error,
                          const Progress& progress)
{
    error.clear();

    if (! std::isfinite (sampleRate) || sampleRate <= 0.0 || buffer.getNumChannels() <= 0)
    {
        error = "Invalid audio buffer or sample rate";
        return false;
    }

    const auto bitDepth = (options.bitDepth == 16 || options.bitDepth == 24 || options.bitDepth == 32)
                              ? options.bitDepth
                              : 24;

    auto stream = std::unique_ptr<juce::FileOutputStream> (file.createOutputStream());

    if (stream == nullptr)
    {
        error = "Could not create file: " + file.getFullPathName();
        return false;
    }

    juce::WavAudioFormat format;
    std::unique_ptr<juce::AudioFormatWriter> writer (
        format.createWriterFor (stream.get(), sampleRate, buffer.getNumChannels(), bitDepth, {}, 0));

    if (writer == nullptr)
    {
        error = "Could not create WAV writer";
        return false;
    }

    stream.release();

    const auto totalSamples = buffer.getNumSamples();
    const auto startSample = juce::jlimit (0, totalSamples,
                                           static_cast<int> (std::lround (juce::jmax (0.0, options.startSeconds)
                                                                          * sampleRate)));
    const auto available = totalSamples - startSample;
    const auto numSamples = options.lengthSeconds < 0.0
                                ? available
                                : juce::jlimit (0, available,
                                                static_cast<int> (std::lround (options.lengthSeconds * sampleRate)));

    constexpr int chunkSize = 8192;
    int written = 0;

    while (written < numSamples)
    {
        const auto chunk = juce::jmin (chunkSize, numSamples - written);

        if (! writer->writeFromAudioSampleBuffer (buffer, startSample + written, chunk))
        {
            error = "Failed to write WAV data";
            writer.reset();
            file.deleteFile();
            return false;
        }

        written += chunk;

        if (progress && ! progress (static_cast<double> (written) / static_cast<double> (numSamples)))
        {
            error = "Export cancelled";
            writer.reset();
            file.deleteFile();
            return false;
        }
    }

    writer.reset();
    return true;
}

bool Exporter::exportMidi (const std::vector<MidiExportTrack>& tracks,
                           double bpm,
                           const juce::File& file,
                           juce::String& error,
                           const Progress& progress)
{
    juce::ignoreUnused (bpm);
    error.clear();

    if (tracks.empty())
    {
        error = "No tracks to export";
        return false;
    }

    juce::MidiFile midi;
    constexpr int ticksPerQuarter = 960;
    midi.setTicksPerQuarterNote (ticksPerQuarter);

    for (std::size_t index = 0; index < tracks.size(); ++index)
    {
        const auto& track = tracks[index];
        const auto channel = juce::jlimit (1, 16, track.channel);
        juce::MidiMessageSequence sequence;

        for (const auto& event : track.events)
        {
            const auto tick = static_cast<int> (std::lround (event.beat * ticksPerQuarter));
            const auto velocity = static_cast<juce::uint8> (juce::jlimit (1, 127, event.velocity));

            sequence.addEvent (juce::MidiMessage::noteOn (channel, event.midiNote, velocity), tick);
            sequence.addEvent (juce::MidiMessage::noteOff (channel, event.midiNote),
                               tick + juce::jmax (1, ticksPerQuarter / 4));
        }

        sequence.updateMatchedPairs();
        midi.addTrack (sequence);

        if (progress && ! progress (static_cast<double> (index + 1) / static_cast<double> (tracks.size())))
        {
            error = "Export cancelled";
            return false;
        }
    }

    auto stream = std::unique_ptr<juce::FileOutputStream> (file.createOutputStream());

    if (stream == nullptr)
    {
        error = "Could not create file: " + file.getFullPathName();
        return false;
    }

    if (! midi.writeTo (*stream))
    {
        error = "Failed to write MIDI data";
        return false;
    }

    stream->flush();
    return true;
}

} // namespace prw
