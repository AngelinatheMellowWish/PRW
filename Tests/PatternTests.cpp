// SPDX-License-Identifier: AGPL-3.0-or-later
#include <catch2/catch_test_macros.hpp>
#include <catch2/catch_approx.hpp>
#include "Pattern/Pattern.h"
#include "Sound/DrumKitMap.h"

#include <limits>

using Catch::Approx;

TEST_CASE ("pattern defaults", "[Pattern]")
{
    prw::Pattern pattern;

    REQUIRE (pattern.getBars() == 1);
    REQUIRE (pattern.getPpq() == 480);
    REQUIRE (pattern.getStepsPerBeat() == 4);
    REQUIRE (pattern.getBeatsPerBar() == 4);
    REQUIRE (pattern.getTotalSteps() == 16);

    prw::Pattern larger (2, 480, 8);
    REQUIRE (larger.getBars() == 2);
    REQUIRE (larger.getStepsPerBeat() == 8);
    REQUIRE (larger.getTotalSteps() == 64);
}

TEST_CASE ("pattern addNote validates step and clamps values", "[Pattern]")
{
    prw::Pattern pattern;

    REQUIRE (pattern.addNote (0, prw::LogicalDrum::Kick));
    REQUIRE (pattern.addNote (15, prw::LogicalDrum::Snare));
    REQUIRE_FALSE (pattern.addNote (16, prw::LogicalDrum::Kick));
    REQUIRE_FALSE (pattern.addNote (-1, prw::LogicalDrum::Kick));

    REQUIRE (pattern.addNote (1, prw::LogicalDrum::Kick, 2.0f));
    REQUIRE (pattern.notes().back().velocity == Approx (1.0f));

    REQUIRE (pattern.addNote (2, prw::LogicalDrum::Kick, -1.0f));
    REQUIRE (pattern.notes().back().velocity == Approx (0.0f));

    REQUIRE (pattern.addNote (3, prw::LogicalDrum::Kick, 0.8f, 2.0f));
    REQUIRE (pattern.notes().back().probability == Approx (1.0f));

    REQUIRE (pattern.addNote (4, prw::LogicalDrum::Kick, 0.8f, -1.0f));
    REQUIRE (pattern.notes().back().probability == Approx (0.0f));
}

TEST_CASE ("pattern addNote rejects invalid drums and non-finite offsets", "[Pattern]")
{
    prw::Pattern pattern;

    const auto invalidHigh = static_cast<prw::LogicalDrum> (
        static_cast<int> (prw::LogicalDrum::Count));
    const auto invalidLow = static_cast<prw::LogicalDrum> (-1);

    REQUIRE_FALSE (pattern.addNote (0, invalidHigh));
    REQUIRE_FALSE (pattern.addNote (0, invalidLow));
    REQUIRE_FALSE (pattern.addNote (0, prw::LogicalDrum::Kick, 0.8f, 1.0f,
                                    std::numeric_limits<double>::quiet_NaN()));
    REQUIRE_FALSE (pattern.addNote (0, prw::LogicalDrum::Kick, 0.8f, 1.0f,
                                    std::numeric_limits<double>::infinity()));
    REQUIRE (pattern.notes().empty());
}

TEST_CASE ("pattern JSON round-trips fields", "[Pattern]")
{
    prw::Pattern pattern (2, 480, 4);
    pattern.setSwing (33.0);
    pattern.setBeatsPerBar (3);
    REQUIRE (pattern.addNote (5, prw::LogicalDrum::Snare, 0.65f, 0.4f, 0.03));

    const auto restored = prw::Pattern::fromJson (pattern.toJson());

    REQUIRE (restored.getBars() == 2);
    REQUIRE (restored.getPpq() == 480);
    REQUIRE (restored.getStepsPerBeat() == 4);
    REQUIRE (restored.getBeatsPerBar() == 3);
    REQUIRE (restored.getSwing() == Approx (33.0));
    REQUIRE (restored.notes().size() == 1);
    REQUIRE (restored.notes()[0].drum == prw::LogicalDrum::Snare);
    REQUIRE (restored.notes()[0].step == 5);
    REQUIRE (restored.notes()[0].velocity == Approx (0.65f));
    REQUIRE (restored.notes()[0].probability == Approx (0.4f));
    REQUIRE (restored.notes()[0].microOffsetBeats == Approx (0.03));
}

TEST_CASE ("pattern JSON ignores unknown drums and invalid steps", "[Pattern]")
{
    const auto json = juce::JSON::parse (
        R"({ "bars":2, "ppq":480, "stepsPerBeat":4, "beatsPerBar":4, "swing":0.0,
             "notes":[
                { "drum":"Bogus", "step":0, "velocity":0.8, "probability":1.0, "microOffsetBeats":0.0 },
                { "drum":"Kick", "step":999, "velocity":0.8, "probability":1.0, "microOffsetBeats":0.0 },
                { "drum":"Snare", "step":-1, "velocity":0.8, "probability":1.0, "microOffsetBeats":0.0 }
             ] })");

    REQUIRE (json.isObject());

    const auto restored = prw::Pattern::fromJson (json);

    REQUIRE (restored.getBars() == 2);
    REQUIRE (restored.notes().empty());
}

TEST_CASE ("pattern JSON defaults non-finite fields and clamps huge bars", "[Pattern]")
{
    juce::DynamicObject::Ptr root = new juce::DynamicObject();
    root->setProperty ("bars", 100000);
    root->setProperty ("ppq", 480);
    root->setProperty ("stepsPerBeat", 4);
    root->setProperty ("beatsPerBar", 4);
    root->setProperty ("swing", 0.0);

    juce::Array<juce::var> notes;
    auto* note = new juce::DynamicObject();
    note->setProperty ("drum", juce::String ("Kick"));
    note->setProperty ("step", 0);
    note->setProperty ("velocity", std::numeric_limits<double>::quiet_NaN());
    note->setProperty ("probability", std::numeric_limits<double>::infinity());
    note->setProperty ("microOffsetBeats", -std::numeric_limits<double>::infinity());
    notes.add (juce::var (note));
    root->setProperty ("notes", notes);

    const auto restored = prw::Pattern::fromJson (juce::var (root.get()));

    REQUIRE (restored.getBars() == 1024);
    REQUIRE (restored.notes().size() == 1);
    REQUIRE (restored.notes()[0].velocity == Approx (0.8f));
    REQUIRE (restored.notes()[0].probability == Approx (1.0f));
    REQUIRE (restored.notes()[0].microOffsetBeats == Approx (0.0));
}

TEST_CASE ("pattern exports MIDI events", "[Pattern]")
{
    prw::Pattern pattern (1, 480, 4);
    pattern.setSwing (0.0);
    REQUIRE (pattern.addNote (0, prw::LogicalDrum::Kick, 0.8f));
    REQUIRE (pattern.addNote (4, prw::LogicalDrum::Snare, 0.8f));

    prw::DrumKitMap map;
    const auto events = pattern.toMidiEvents (0.0, map);

    REQUIRE (events.size() == 2);
    REQUIRE (events[0].beat == Approx (0.0));
    REQUIRE (events[0].midiNote == 36);
    REQUIRE (events[0].velocity == 102);
    REQUIRE (events[1].beat == Approx (1.0));
    REQUIRE (events[1].midiNote == 38);
    REQUIRE (events[1].velocity == 102);
}

TEST_CASE ("pattern skips zero-velocity notes", "[Pattern]")
{
    prw::Pattern pattern;
    REQUIRE (pattern.addNote (0, prw::LogicalDrum::Kick, 0.0f));
    REQUIRE (pattern.addNote (4, prw::LogicalDrum::Snare, 0.001f));

    prw::DrumKitMap map;
    const auto events = pattern.toMidiEvents (0.0, map);

    REQUIRE (events.size() == 1);
    REQUIRE (events[0].midiNote == 38);
    REQUIRE (events[0].velocity == 1);
}

TEST_CASE ("pattern sorts out-of-order insertion by beat", "[Pattern]")
{
    prw::Pattern pattern;
    REQUIRE (pattern.addNote (4, prw::LogicalDrum::Kick));
    REQUIRE (pattern.addNote (0, prw::LogicalDrum::Snare));

    prw::DrumKitMap map;
    const auto events = pattern.toMidiEvents (0.0, map);

    REQUIRE (events.size() == 2);
    REQUIRE (events[0].beat == Approx (0.0));
    REQUIRE (events[0].midiNote == 38);
    REQUIRE (events[1].beat == Approx (1.0));
    REQUIRE (events[1].midiNote == 36);
}

TEST_CASE ("pattern preserves duplicate step and drum hits", "[Pattern]")
{
    prw::Pattern pattern;
    REQUIRE (pattern.addNote (0, prw::LogicalDrum::Kick));
    REQUIRE (pattern.addNote (0, prw::LogicalDrum::Kick));

    REQUIRE (pattern.notes().size() == 2);

    prw::DrumKitMap map;
    const auto events = pattern.toMidiEvents (0.0, map);

    REQUIRE (events.size() == 2);
    REQUIRE (events[0].midiNote == 36);
    REQUIRE (events[1].midiNote == 36);
}

TEST_CASE ("pattern swing delays odd steps", "[Pattern]")
{
    prw::Pattern pattern;
    pattern.setSwing (100.0);
    REQUIRE (pattern.addNote (1, prw::LogicalDrum::Kick));
    REQUIRE (pattern.addNote (2, prw::LogicalDrum::Snare));

    prw::DrumKitMap map;
    const auto events = pattern.toMidiEvents (0.0, map);

    REQUIRE (events.size() == 2);
    REQUIRE (events[0].beat == Approx (0.375));
    REQUIRE (events[1].beat == Approx (0.5));
}

TEST_CASE ("pattern micro offset shifts the event", "[Pattern]")
{
    prw::Pattern pattern;
    pattern.setSwing (0.0);
    REQUIRE (pattern.addNote (1, prw::LogicalDrum::Kick, 0.8f, 1.0f, 0.1));

    prw::DrumKitMap map;
    const auto events = pattern.toMidiEvents (0.0, map);

    REQUIRE (events.size() == 1);
    REQUIRE (events[0].beat == Approx (0.35));
}

TEST_CASE ("pattern shrinking bars drops orphan notes", "[Pattern]")
{
    prw::Pattern pattern (2, 480, 8);
    REQUIRE (pattern.getTotalSteps() == 64);
    REQUIRE (pattern.addNote (40, prw::LogicalDrum::Kick));
    REQUIRE (pattern.addNote (10, prw::LogicalDrum::Snare));
    REQUIRE (pattern.notes().size() == 2);

    pattern.setBars (1);

    REQUIRE (pattern.getTotalSteps() == 32);
    REQUIRE (pattern.notes().size() == 1);
    REQUIRE (pattern.notes()[0].step == 10);
}

TEST_CASE ("pattern shrinking stepsPerBeat drops orphan notes", "[Pattern]")
{
    prw::Pattern pattern (2, 480, 8);
    REQUIRE (pattern.getTotalSteps() == 64);
    REQUIRE (pattern.addNote (40, prw::LogicalDrum::Kick));

    pattern.setStepsPerBeat (4);

    REQUIRE (pattern.getTotalSteps() == 32);
    REQUIRE (pattern.notes().empty());
}

TEST_CASE ("pattern supports three-four time", "[Pattern]")
{
    prw::Pattern pattern (2, 480, 4);
    REQUIRE (pattern.getTotalSteps() == 32);

    pattern.setBeatsPerBar (3);

    REQUIRE (pattern.getBeatsPerBar() == 3);
    REQUIRE (pattern.getTotalSteps() == 24);
}

TEST_CASE ("pattern clear empties notes", "[Pattern]")
{
    prw::Pattern pattern;
    REQUIRE (pattern.addNote (0, prw::LogicalDrum::Kick));
    REQUIRE (pattern.addNote (4, prw::LogicalDrum::Snare));

    pattern.clear();

    REQUIRE (pattern.notes().empty());
}
