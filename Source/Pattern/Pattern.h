// SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include <vector>
#include <juce_core/juce_core.h>
#include "Sound/DrumKitMap.h"

namespace prw {

struct PatternStep {
    LogicalDrum drum = LogicalDrum::Kick;
    int step = 0;
    float velocity = 0.8f;
    float probability = 1.0f;
    double microOffsetBeats = 0.0;
};

struct PatternMidiEvent {
    double beat = 0.0;
    int midiNote = 0;
    int velocity = 0;
};

class Pattern {
public:
    Pattern() = default;
    Pattern (int bars, int ppq = 480, int stepsPerBeat = 4, double swingPercent = 0.0);

    /**
        Invariant: every note step is in [0, getTotalSteps()) after any mutator.
        Shrinking the grid drops orphaned notes.
    */
    void setBars (int bars);
    int getBars() const;
    /** Reserved for future MIDI-tick export; not used by getTotalSteps or toMidiEvents. */
    void setPpq (int ppq);
    int getPpq() const;
    void setStepsPerBeat (int stepsPerBeat);
    int getStepsPerBeat() const;
    void setBeatsPerBar (int beatsPerBar);
    int getBeatsPerBar() const;
    /** Sets swing, clamped to [0, 100]. Non-finite values reset to 0. */
    void setSwing (double swingPercent);
    double getSwing() const;

    /** bars * stepsPerBeat * beatsPerBar, computed in int64. */
    int getTotalSteps() const;
    double getStepDurationBeats() const;

    /** Swing delay applied to odd steps, in beats. */
    double getSwingDelayBeats (int step) const;
    /** Pattern-relative beat of a step: step * stepDuration + microOffset + swing delay. */
    double eventBeat (int step, double microOffsetBeats) const;

    /**
        Appends a note at an absolute step. Returns false when step is outside
        [0, getTotalSteps()), drum is outside [0, LogicalDrum::Count), or
        microOffsetBeats is not finite. Velocity and probability are clamped to
        [0, 1]. Duplicate (step, drum) hits are allowed and preserved.
    */
    bool addNote (int step, LogicalDrum drum, float velocity = 0.8f,
                  float probability = 1.0f, double microOffsetBeats = 0.0);
    bool removeNote (int step, LogicalDrum drum);
    bool setNoteVelocity (int step, LogicalDrum drum, float velocity);
    bool setNoteProbability (int step, LogicalDrum drum, float probability);
    void clear();
    const std::vector<PatternStep>& notes() const;

    /**
        Converts notes to absolute-beat MIDI events. Odd steps are delayed by
        swingPercent / 100 * 0.5 * stepDuration. Notes with velocity <= 0 are
        skipped. Probability is preserved in the model but not evaluated here.
        Events are sorted by beat. Non-finite startBeat is treated as 0.

        Allocates and sorts; call off the audio thread. Task 2.2 provides a
        separate real-time renderer.
    */
    std::vector<PatternMidiEvent> toMidiEvents (double startBeat, const DrumKitMap& map) const;

    juce::var toJson() const;
    static Pattern fromJson (const juce::var& json);

private:
    void pruneNotesToRange();

    int bars_ = 1;
    int ppq_ = 480;
    int stepsPerBeat_ = 4;
    int beatsPerBar_ = 4;
    double swing_ = 0.0;
    std::vector<PatternStep> notes_;
};

} // namespace prw
