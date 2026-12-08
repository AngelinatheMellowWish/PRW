// SPDX-License-Identifier: AGPL-3.0-or-later
#include <catch2/catch_approx.hpp>
#include <catch2/catch_test_macros.hpp>

#include <juce_gui_basics/juce_gui_basics.h>

#include "UI/PianoRollModel.h"
#include "UI/PianoRoll.h"
#include "UI/StepSequencerModel.h"
#include "UI/StepSequencerView.h"

using namespace prw;
using Catch::Approx;

TEST_CASE ("piano roll model adds and deletes notes")
{
    PianoRollModel model;

    const auto id = model.addNote (60, 1.0, 0.5, 100);
    REQUIRE (id > 0);
    REQUIRE (model.notes().size() == 1);

    model.addNote (62, 2.0, 0.5, 80);
    REQUIRE (model.notes().size() == 2);

    REQUIRE (model.findNote (id) != nullptr);
    REQUIRE (model.findNote (id)->pitch == 60);

    REQUIRE (model.removeNote (id));
    REQUIRE (model.notes().size() == 1);
    REQUIRE_FALSE (model.removeNote (id));
}

TEST_CASE ("piano roll model rejects invalid notes")
{
    PianoRollModel model;

    REQUIRE (model.addNote (60, 0.0, 0.0, 100) == 0);
    REQUIRE (model.addNote (60, -1.0, 1.0, 100) == 0);
    REQUIRE (model.notes().empty());
}

TEST_CASE ("piano roll model quantizes note starts")
{
    PianoRollModel model;
    const auto low = model.addNote (60, 1.24, 0.5, 100);
    const auto high = model.addNote (62, 1.26, 0.5, 100);

    model.quantize (0.5);

    REQUIRE (model.findNote (low)->startBeat == Approx (1.0));
    REQUIRE (model.findNote (high)->startBeat == Approx (1.5));
}

TEST_CASE ("piano roll model clamps velocity")
{
    PianoRollModel model;
    const auto id = model.addNote (60, 0.0, 1.0, 100);

    REQUIRE (model.setVelocity (id, 20));
    REQUIRE (model.findNote (id)->velocity == 20);

    REQUIRE (model.setVelocity (id, 500));
    REQUIRE (model.findNote (id)->velocity == 127);

    REQUIRE (model.setVelocity (id, -5));
    REQUIRE (model.findNote (id)->velocity == 1);
}

TEST_CASE ("step sequencer model toggles steps and reports swing")
{
    StepSequencerModel sequence (1, 480, 4);
    REQUIRE (sequence.pattern().getTotalSteps() == 16);

    REQUIRE (sequence.toggleStep (0, LogicalDrum::Kick));
    REQUIRE (sequence.isStepOn (0, LogicalDrum::Kick));
    REQUIRE (sequence.pattern().notes().size() == 1);

    REQUIRE (sequence.toggleStep (0, LogicalDrum::Kick));
    REQUIRE_FALSE (sequence.isStepOn (0, LogicalDrum::Kick));
    REQUIRE (sequence.pattern().notes().empty());

    REQUIRE_FALSE (sequence.toggleStep (99, LogicalDrum::Kick));

    sequence.setSwing (66.0);
    REQUIRE (sequence.swing() == Approx (66.0));
    REQUIRE (sequence.swingLabel().contains ("66"));
}

TEST_CASE ("editor views can be constructed")
{
    juce::ScopedJuceInitialiser_GUI gui;

    PianoRollModel pianoRoll;
    pianoRoll.addNote (60, 0.0, 1.0, 100);
    PianoRollView pianoView (pianoRoll);
    pianoView.setSize (400, 200);

    StepSequencerModel stepModel (1, 480, 4);
    stepModel.pattern().addNote (0, LogicalDrum::Kick);
    StepSequencerView stepView (stepModel);
    stepView.setSize (400, 120);

    REQUIRE (pianoView.getWidth() == 400);
    REQUIRE (stepView.getHeight() == 120);
}

TEST_CASE ("step sequencer exposes four drum rows")
{
    StepSequencerModel sequence (1, 480, 4);

    REQUIRE (sequence.numRows() == 4);
    REQUIRE (sequence.rowDrum (0) == LogicalDrum::Kick);
    REQUIRE (sequence.rowDrum (1) == LogicalDrum::Snare);
    REQUIRE (sequence.rowDrum (2) == LogicalDrum::ClosedHat);
    REQUIRE (sequence.rowDrum (3) == LogicalDrum::OpenHat);

    REQUIRE (sequence.toggleStep (3, sequence.rowDrum (2)));
    REQUIRE (sequence.isStepOn (3, LogicalDrum::ClosedHat));
    REQUIRE_FALSE (sequence.isStepOn (3, LogicalDrum::Kick));
}

TEST_CASE ("step sequencer edits velocity and probability")
{
    StepSequencerModel sequence (1, 480, 4);
    REQUIRE (sequence.toggleStep (0, LogicalDrum::Kick));

    REQUIRE (sequence.setStepVelocity (0, LogicalDrum::Kick, 0.4f));
    REQUIRE (sequence.stepVelocity (0, LogicalDrum::Kick) == Approx (0.4f));

    REQUIRE (sequence.setStepProbability (0, LogicalDrum::Kick, 0.25f));
    REQUIRE (sequence.stepProbability (0, LogicalDrum::Kick) == Approx (0.25f));

    REQUIRE (sequence.setStepProbability (0, LogicalDrum::Kick, 5.0f));
    REQUIRE (sequence.stepProbability (0, LogicalDrum::Kick) == Approx (1.0f));
}

TEST_CASE ("piano roll model moves notes")
{
    PianoRollModel model;
    const auto id = model.addNote (60, 0.0, 1.0, 100);

    REQUIRE (model.moveNote (id, 64, 2.0));
    REQUIRE (model.findNote (id)->pitch == 64);
    REQUIRE (model.findNote (id)->startBeat == Approx (2.0));

    REQUIRE_FALSE (model.moveNote (999, 60, 0.0));
}

TEST_CASE ("piano roll model resizes notes")
{
    PianoRollModel model;
    const auto id = model.addNote (60, 0.0, 1.0, 100);

    REQUIRE (model.setLength (id, 2.5));
    REQUIRE (model.findNote (id)->lengthBeats == Approx (2.5));

    REQUIRE_FALSE (model.setLength (id, 0.0));
    REQUIRE_FALSE (model.setLength (999, 1.0));
    REQUIRE (model.findNote (id)->lengthBeats == Approx (2.5));

    REQUIRE (model.undo());
    REQUIRE (model.findNote (id)->lengthBeats == Approx (1.0));
}

TEST_CASE ("step sequencer undo and redo")
{
    StepSequencerModel sequence (1, 480, 4);

    REQUIRE (sequence.toggleStep (0, LogicalDrum::Kick));
    REQUIRE (sequence.undo());
    REQUIRE_FALSE (sequence.isStepOn (0, LogicalDrum::Kick));
    REQUIRE (sequence.redo());
    REQUIRE (sequence.isStepOn (0, LogicalDrum::Kick));
}

TEST_CASE ("piano roll undo and redo")
{
    PianoRollModel model;
    const auto id = model.addNote (60, 0.0, 1.0, 100);
    REQUIRE (model.findNote (id) != nullptr);

    REQUIRE (model.undo());
    REQUIRE (model.notes().empty());
    REQUIRE (model.redo());
    REQUIRE (model.notes().size() == 1);
    REQUIRE (model.undo());
    REQUIRE (model.findNote (id) == nullptr);
}
