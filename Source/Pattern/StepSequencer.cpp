// SPDX-License-Identifier: AGPL-3.0-or-later
#include "Pattern/StepSequencer.h"

#include <algorithm>
#include <cmath>

namespace prw {

namespace {

bool passesProbability (float probability, std::mt19937& rng)
{
    if (probability <= 0.0f)
        return false;

    if (probability >= 1.0f)
        return true;

    std::uniform_real_distribution<double> distribution (0.0, 1.0);
    return distribution (rng) < static_cast<double> (probability);
}

int velocityToMidi (float velocity)
{
    return juce::jlimit (1, 127,
                         static_cast<int> (std::lround (static_cast<double> (velocity) * 127.0)));
}

} // namespace

std::vector<PatternMidiEvent> StepSequencer::eventsInRange (const Pattern& pattern,
                                                            const DrumKitMap& map,
                                                            double startBeat,
                                                            double endBeat,
                                                            std::mt19937& rng)
{
    std::vector<PatternMidiEvent> events;

    if (! (endBeat > startBeat) || ! std::isfinite (startBeat) || ! std::isfinite (endBeat))
        return events;

    events.reserve (pattern.notes().size());

    for (const auto& note : pattern.notes())
    {
        if (note.velocity <= 0.0f)
            continue;

        const auto beat = pattern.eventBeat (note.step, note.microOffsetBeats);

        // Reject out-of-range notes before touching the RNG so that a render
        // window's random draws depend only on the events inside that window.
        if (beat < startBeat || beat >= endBeat)
            continue;

        if (! passesProbability (note.probability, rng))
            continue;

        PatternMidiEvent event;
        event.beat = beat;
        event.midiNote = map.noteFor (note.drum);
        event.velocity = velocityToMidi (note.velocity);
        events.push_back (event);
    }

    std::stable_sort (events.begin(), events.end(),
                      [] (const PatternMidiEvent& a, const PatternMidiEvent& b)
                      {
                          return a.beat < b.beat;
                      });

    return events;
}

void StepSequencer::render (const Pattern& pattern,
                            const DrumKitMap& map,
                            const StepRenderContext& context,
                            std::mt19937& rng,
                            juce::MidiBuffer& out)
{
    if (! std::isfinite (context.startBeat) || ! std::isfinite (context.endBeat)
        || ! std::isfinite (context.sampleRate) || ! std::isfinite (context.bpm))
        return;

    if (context.sampleRate <= 0.0 || context.bpm <= 0.0 || ! (context.endBeat > context.startBeat))
        return;

    const auto secondsPerBeat = 60.0 / context.bpm;
    const auto numSamples = (context.endBeat - context.startBeat) * secondsPerBeat * context.sampleRate;

    if (! (numSamples > 0.0))
        return;

    const auto numSamplesInt = static_cast<int> (std::lround (numSamples));

    if (numSamplesInt <= 0)
        return;

    for (const auto& note : pattern.notes())
    {
        if (note.velocity <= 0.0f)
            continue;

        const auto beat = pattern.eventBeat (note.step, note.microOffsetBeats);

        if (beat < context.startBeat || beat >= context.endBeat)
            continue;

        if (! passesProbability (note.probability, rng))
            continue;

        const auto samplePosition = (beat - context.startBeat) * secondsPerBeat * context.sampleRate;
        const auto offset = static_cast<int> (std::lround (samplePosition));

        if (offset < 0 || offset >= numSamplesInt)
            continue;

        out.addEvent (juce::MidiMessage::noteOn (1, map.noteFor (note.drum),
                                                 static_cast<juce::uint8> (velocityToMidi (note.velocity))),
                      offset);
    }
}

} // namespace prw
