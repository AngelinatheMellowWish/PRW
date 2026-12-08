// SPDX-License-Identifier: AGPL-3.0-or-later
#include "Session/MidiImporter.h"

#include <algorithm>
#include <cmath>
#include <map>
#include <utility>

namespace prw {

std::optional<ImportedMidi> MidiImporter::parse (const juce::File& file, juce::String& error)
{
    error.clear();

    if (! file.existsAsFile())
    {
        error = "MIDI file not found: " + file.getFullPathName();
        return std::nullopt;
    }

    juce::FileInputStream stream (file);

    if (! stream.openedOk())
    {
        error = "Could not open MIDI file: " + file.getFullPathName();
        return std::nullopt;
    }

    juce::MidiFile midi;

    if (! midi.readFrom (stream))
    {
        error = "Invalid MIDI file: " + file.getFileName();
        return std::nullopt;
    }

    const auto timeFormat = midi.getTimeFormat();

    if (timeFormat <= 0)
    {
        error = "SMPTE-timed MIDI files are not supported. Export as PPQ MIDI.";
        return std::nullopt;
    }

    const auto ticksPerQuarter = static_cast<double> (timeFormat);
    ImportedMidi result;
    bool sawTempo = false;

    std::map<int, int> channelPrograms;
    struct TrackProgram {
        double tick;
        int channel;
        int program;
    };

    for (int trackIndex = 0; trackIndex < midi.getNumTracks(); ++trackIndex)
    {
        const auto* sequence = midi.getTrack (trackIndex);

        if (sequence == nullptr)
            continue;

        juce::String trackName = "MIDI Track " + juce::String (trackIndex + 1);
        std::vector<TrackProgram> programs;

        for (int event = 0; event < sequence->getNumEvents(); ++event)
        {
            const auto* holder = sequence->getEventPointer (event);

            if (holder == nullptr)
                continue;

            const auto message = holder->message;

            if (message.isTrackNameEvent())
            {
                const auto name = message.getTextFromTextMetaEvent().trim();

                if (name.isNotEmpty())
                    trackName = name;
            }
            else if (message.isProgramChange())
            {
                programs.push_back ({ sequence->getEventTime (event), message.getChannel(),
                                      message.getProgramChangeNumber() });
            }
            else if (! sawTempo && message.isTempoMetaEvent())
            {
                const auto secondsPerQuarter = message.getTempoSecondsPerQuarterNote();

                if (secondsPerQuarter > 0.0)
                {
                    result.tempoBpm = juce::jlimit (20.0, 300.0, 60.0 / secondsPerQuarter);
                    sawTempo = true;
                }
            }
        }

        std::map<std::pair<int, int>, std::vector<ImportedMidiNote>> groups;

        for (int event = 0; event < sequence->getNumEvents(); ++event)
        {
            const auto* holder = sequence->getEventPointer (event);

            if (holder == nullptr)
                continue;

            const auto message = holder->message;

            if (! message.isNoteOn())
                continue;

            const auto velocity = message.getVelocity();

            if (velocity <= 0)
                continue;

            const auto channel = message.getChannel();
            const auto startTicks = sequence->getEventTime (event);
            int program = -1;

            for (const auto& candidate : programs)
            {
                if (candidate.channel == channel && candidate.tick <= startTicks)
                    program = candidate.program;
            }

            if (program < 0)
            {
                const auto fallback = channelPrograms.find (channel);

                if (fallback != channelPrograms.end())
                    program = fallback->second;
                else
                    program = 0;
            }

            auto endTicks = sequence->getTimeOfMatchingKeyUp (event);

            if (! std::isfinite (endTicks) || endTicks <= startTicks)
                endTicks = startTicks + ticksPerQuarter * 0.25;

            ImportedMidiNote note;
            note.pitch = juce::jlimit (0, 127, message.getNoteNumber());
            note.startBeat = startTicks / ticksPerQuarter;
            note.lengthBeats = juce::jmax (0.05, (endTicks - startTicks) / ticksPerQuarter);
            note.velocity = juce::jlimit (1, 127, static_cast<int> (velocity));
            groups[std::make_pair (channel, program)].push_back (note);

            result.lengthBeats = juce::jmax (result.lengthBeats,
                                             note.startBeat + note.lengthBeats);
        }

        for (const auto& programChange : programs)
            channelPrograms[programChange.channel] = programChange.program;

        for (auto& [key, notes] : groups)
        {
            if (notes.empty())
                continue;

            ImportedMidiTrack track;
            track.name = trackName;

            if (groups.size() > 1)
                track.name += " (" + juce::String (key.first) + ":" + juce::String (key.second)
                            + ")";

            track.channel = key.first;
            track.program = key.second;
            track.isDrum = track.channel == 10;
            track.notes = std::move (notes);
            std::stable_sort (track.notes.begin(), track.notes.end(),
                              [] (const ImportedMidiNote& a, const ImportedMidiNote& b)
                              {
                                  return a.startBeat < b.startBeat;
                              });
            result.tracks.push_back (std::move (track));
        }
    }

    if (result.tracks.empty())
    {
        error = "The MIDI file contains no notes.";
        return std::nullopt;
    }

    return result;
}

} // namespace prw
