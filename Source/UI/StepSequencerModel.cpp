// SPDX-License-Identifier: AGPL-3.0-or-later
#include "UI/StepSequencerModel.h"

#include <cmath>

#include "UI/Localisation.h"

namespace prw {

StepSequencerModel::StepSequencerModel (int bars, int ppq, int stepsPerBeat)
    : pattern_ (bars, ppq, stepsPerBeat)
{
}

Pattern& StepSequencerModel::pattern()
{
    return pattern_;
}

const Pattern& StepSequencerModel::pattern() const
{
    return pattern_;
}

void StepSequencerModel::setPattern (const Pattern& pattern)
{
    pattern_ = pattern;
    undoStack_.clear();
    redoStack_.clear();
}

int StepSequencerModel::numRows() const
{
    return 4;
}

LogicalDrum StepSequencerModel::rowDrum (int row) const
{
    switch (juce::jlimit (0, 3, row))
    {
        case 0:  return LogicalDrum::Kick;
        case 1:  return LogicalDrum::Snare;
        case 2:  return LogicalDrum::ClosedHat;
        default: return LogicalDrum::OpenHat;
    }
}

void StepSequencerModel::pushUndo()
{
    if (restoring_)
        return;

    undoStack_.push_back (pattern_);

    if (static_cast<int> (undoStack_.size()) > maxHistory)
        undoStack_.erase (undoStack_.begin());

    redoStack_.clear();
}

bool StepSequencerModel::canUndo() const
{
    return ! undoStack_.empty();
}

bool StepSequencerModel::canRedo() const
{
    return ! redoStack_.empty();
}

bool StepSequencerModel::undo()
{
    if (undoStack_.empty())
        return false;

    redoStack_.push_back (pattern_);
    pattern_ = undoStack_.back();
    undoStack_.pop_back();
    return true;
}

bool StepSequencerModel::redo()
{
    if (redoStack_.empty())
        return false;

    undoStack_.push_back (pattern_);
    pattern_ = redoStack_.back();
    redoStack_.pop_back();
    return true;
}

bool StepSequencerModel::toggleStep (int step, LogicalDrum drum)
{
    pushUndo();

    if (isStepOn (step, drum))
        return pattern_.removeNote (step, drum);

    return pattern_.addNote (step, drum);
}

bool StepSequencerModel::isStepOn (int step, LogicalDrum drum) const
{
    for (const auto& note : pattern_.notes())
        if (note.step == step && note.drum == drum)
            return true;

    return false;
}

bool StepSequencerModel::setStepVelocity (int step, LogicalDrum drum, float velocity)
{
    pushUndo();
    return pattern_.setNoteVelocity (step, drum, velocity);
}

bool StepSequencerModel::setStepProbability (int step, LogicalDrum drum, float probability)
{
    pushUndo();
    return pattern_.setNoteProbability (step, drum, probability);
}

float StepSequencerModel::stepVelocity (int step, LogicalDrum drum, float fallback) const
{
    for (const auto& note : pattern_.notes())
        if (note.step == step && note.drum == drum)
            return note.velocity;

    return fallback;
}

float StepSequencerModel::stepProbability (int step, LogicalDrum drum, float fallback) const
{
    for (const auto& note : pattern_.notes())
        if (note.step == step && note.drum == drum)
            return note.probability;

    return fallback;
}

void StepSequencerModel::setSwing (double percent)
{
    pushUndo();
    pattern_.setSwing (percent);
}

double StepSequencerModel::swing() const
{
    return pattern_.getSwing();
}

juce::String StepSequencerModel::swingLabel() const
{
    return tr ("Swing ") + juce::String (juce::roundToInt (swing())) + "%";
}

} // namespace prw
