// SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include <vector>

#include "Pattern/Pattern.h"

namespace prw {

class StepSequencerModel {
public:
    explicit StepSequencerModel (int bars = 1, int ppq = 480, int stepsPerBeat = 4);

    Pattern& pattern();
    const Pattern& pattern() const;
    void setPattern (const Pattern& pattern);

    int numRows() const;
    LogicalDrum rowDrum (int row) const;

    bool toggleStep (int step, LogicalDrum drum);
    bool isStepOn (int step, LogicalDrum drum) const;

    bool setStepVelocity (int step, LogicalDrum drum, float velocity);
    bool setStepProbability (int step, LogicalDrum drum, float probability);
    float stepVelocity (int step, LogicalDrum drum, float fallback = 0.8f) const;
    float stepProbability (int step, LogicalDrum drum, float fallback = 1.0f) const;

    void setSwing (double percent);
    double swing() const;
    juce::String swingLabel() const;

    bool canUndo() const;
    bool canRedo() const;
    bool undo();
    bool redo();

private:
    void pushUndo();

    Pattern pattern_;
    std::vector<Pattern> undoStack_;
    std::vector<Pattern> redoStack_;
    bool restoring_ = false;
    static constexpr int maxHistory = 100;
};

} // namespace prw
