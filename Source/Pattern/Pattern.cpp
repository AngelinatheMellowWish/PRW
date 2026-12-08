// SPDX-License-Identifier: AGPL-3.0-or-later
#include "Pattern/Pattern.h"

#include <algorithm>
#include <cmath>
#include <limits>
#include <optional>

namespace prw {

namespace {

float clampUnit (float value)
{
    if (! std::isfinite (value))
        return 0.0f;

    return juce::jlimit (0.0f, 1.0f, value);
}

std::optional<int> readInt (const juce::var& value)
{
    if (value.isInt() || value.isInt64())
    {
        const auto n = static_cast<juce::int64> (value);

        if (n >= std::numeric_limits<int>::min() && n <= std::numeric_limits<int>::max())
            return static_cast<int> (n);

        return std::nullopt;
    }

    if (value.isDouble())
    {
        const auto d = static_cast<double> (value);

        if (std::isfinite (d)
            && d == std::floor (d)
            && d >= static_cast<double> (std::numeric_limits<int>::min())
            && d <= static_cast<double> (std::numeric_limits<int>::max()))
            return static_cast<int> (d);
    }

    return std::nullopt;
}

std::optional<double> readDouble (const juce::var& value)
{
    if (value.isInt() || value.isInt64())
        return static_cast<double> (static_cast<juce::int64> (value));

    if (value.isDouble())
    {
        const auto d = static_cast<double> (value);

        if (std::isfinite (d))
            return d;
    }

    return std::nullopt;
}

} // namespace

Pattern::Pattern (int bars, int ppq, int stepsPerBeat, double swingPercent)
{
    setBars (bars);
    setPpq (ppq);
    setStepsPerBeat (stepsPerBeat);
    setSwing (swingPercent);
}

void Pattern::pruneNotesToRange()
{
    const auto totalSteps = getTotalSteps();
    notes_.erase (std::remove_if (notes_.begin(), notes_.end(),
                                  [totalSteps] (const PatternStep& note)
                                  {
                                      return note.step < 0 || note.step >= totalSteps;
                                  }),
                  notes_.end());
}

void Pattern::setBars (int bars)
{
    bars_ = juce::jlimit (1, 1024, bars);
    pruneNotesToRange();
}

int Pattern::getBars() const
{
    return bars_;
}

void Pattern::setPpq (int ppq)
{
    ppq_ = juce::jlimit (1, 960, ppq);
}

int Pattern::getPpq() const
{
    return ppq_;
}

void Pattern::setStepsPerBeat (int stepsPerBeat)
{
    stepsPerBeat_ = juce::jlimit (1, 64, stepsPerBeat);
    pruneNotesToRange();
}

int Pattern::getStepsPerBeat() const
{
    return stepsPerBeat_;
}

void Pattern::setBeatsPerBar (int beatsPerBar)
{
    beatsPerBar_ = juce::jlimit (1, 16, beatsPerBar);
    pruneNotesToRange();
}

int Pattern::getBeatsPerBar() const
{
    return beatsPerBar_;
}

void Pattern::setSwing (double swingPercent)
{
    swing_ = std::isfinite (swingPercent)
                 ? juce::jlimit (0.0, 100.0, swingPercent)
                 : 0.0;
}

double Pattern::getSwing() const
{
    return swing_;
}

int Pattern::getTotalSteps() const
{
    const auto total = static_cast<juce::int64> (bars_)
                       * static_cast<juce::int64> (stepsPerBeat_)
                       * static_cast<juce::int64> (beatsPerBar_);
    return static_cast<int> (total);
}

double Pattern::getStepDurationBeats() const
{
    return 1.0 / static_cast<double> (stepsPerBeat_);
}

double Pattern::getSwingDelayBeats (int step) const
{
    if (step % 2 == 0)
        return 0.0;

    return (swing_ / 100.0) * 0.5 * getStepDurationBeats();
}

double Pattern::eventBeat (int step, double microOffsetBeats) const
{
    return static_cast<double> (step) * getStepDurationBeats()
           + microOffsetBeats
           + getSwingDelayBeats (step);
}

bool Pattern::addNote (int step, LogicalDrum drum, float velocity,
                       float probability, double microOffsetBeats)
{
    const auto drumIndex = static_cast<int> (drum);

    if (drumIndex < 0 || drumIndex >= static_cast<int> (LogicalDrum::Count))
        return false;

    if (step < 0 || step >= getTotalSteps())
        return false;

    if (! std::isfinite (microOffsetBeats))
        return false;

    PatternStep note;
    note.drum = drum;
    note.step = step;
    note.velocity = clampUnit (velocity);
    note.probability = clampUnit (probability);
    note.microOffsetBeats = microOffsetBeats;
    notes_.push_back (note);
    return true;
}

bool Pattern::removeNote (int step, LogicalDrum drum)
{
    const auto previousSize = notes_.size();

    notes_.erase (std::remove_if (notes_.begin(), notes_.end(),
                                  [step, drum] (const PatternStep& note)
                                  {
                                      return note.step == step && note.drum == drum;
                                  }),
                  notes_.end());

    return notes_.size() != previousSize;
}

bool Pattern::setNoteVelocity (int step, LogicalDrum drum, float velocity)
{
    const auto value = clampUnit (velocity);
    bool changed = false;

    for (auto& note : notes_)
        if (note.step == step && note.drum == drum)
        {
            note.velocity = value;
            changed = true;
        }

    return changed;
}

bool Pattern::setNoteProbability (int step, LogicalDrum drum, float probability)
{
    const auto value = clampUnit (probability);
    bool changed = false;

    for (auto& note : notes_)
        if (note.step == step && note.drum == drum)
        {
            note.probability = value;
            changed = true;
        }

    return changed;
}

void Pattern::clear()
{
    notes_.clear();
}

const std::vector<PatternStep>& Pattern::notes() const
{
    return notes_;
}

std::vector<PatternMidiEvent> Pattern::toMidiEvents (double startBeat,
                                                     const DrumKitMap& map) const
{
    std::vector<PatternMidiEvent> events;
    events.reserve (notes_.size());

    const auto origin = std::isfinite (startBeat) ? startBeat : 0.0;

    for (const auto& note : notes_)
    {
        if (note.velocity <= 0.0f)
            continue;

        const auto beat = origin + eventBeat (note.step, note.microOffsetBeats);

        PatternMidiEvent event;
        event.beat = beat;
        event.midiNote = map.noteFor (note.drum);
        event.velocity = juce::jlimit (1, 127,
                                       static_cast<int> (std::lround (
                                           static_cast<double> (note.velocity) * 127.0)));
        events.push_back (event);
    }

    std::stable_sort (events.begin(), events.end(),
                      [] (const PatternMidiEvent& a, const PatternMidiEvent& b)
                      {
                          return a.beat < b.beat;
                      });

    return events;
}

juce::var Pattern::toJson() const
{
    juce::Array<juce::var> notes;
    notes.ensureStorageAllocated (static_cast<int> (notes_.size()));

    for (const auto& note : notes_)
    {
        auto* object = new juce::DynamicObject();
        object->setProperty ("drum", DrumKitMap::nameFor (note.drum));
        object->setProperty ("step", note.step);
        object->setProperty ("velocity", static_cast<double> (note.velocity));
        object->setProperty ("probability", static_cast<double> (note.probability));
        object->setProperty ("microOffsetBeats", note.microOffsetBeats);
        notes.add (juce::var (object));
    }

    auto* root = new juce::DynamicObject();
    root->setProperty ("bars", bars_);
    root->setProperty ("ppq", ppq_);
    root->setProperty ("stepsPerBeat", stepsPerBeat_);
    root->setProperty ("beatsPerBar", beatsPerBar_);
    root->setProperty ("swing", swing_);
    root->setProperty ("notes", notes);
    return juce::var (root);
}

Pattern Pattern::fromJson (const juce::var& json)
{
    Pattern pattern;

    if (! json.isObject())
        return pattern;

    const auto* root = json.getDynamicObject();

    if (root == nullptr)
        return pattern;

    if (const auto bars = readInt (root->getProperty ("bars")))
        pattern.setBars (*bars);

    if (const auto ppq = readInt (root->getProperty ("ppq")))
        pattern.setPpq (*ppq);

    if (const auto stepsPerBeat = readInt (root->getProperty ("stepsPerBeat")))
        pattern.setStepsPerBeat (*stepsPerBeat);

    if (const auto beatsPerBar = readInt (root->getProperty ("beatsPerBar")))
        pattern.setBeatsPerBar (*beatsPerBar);

    if (const auto swing = readDouble (root->getProperty ("swing")))
        pattern.setSwing (*swing);

    const auto notesValue = root->getProperty ("notes");
    const auto* notes = notesValue.getArray();

    if (notes == nullptr)
        return pattern;

    for (const auto& noteValue : *notes)
    {
        if (! noteValue.isObject())
            continue;

        const auto* object = noteValue.getDynamicObject();

        if (object == nullptr)
            continue;

        const auto drum = DrumKitMap::drumFromName (object->getProperty ("drum").toString());

        if (! drum.has_value())
            continue;

        const auto step = readInt (object->getProperty ("step"));

        if (! step.has_value())
            continue;

        auto velocity = 0.8;
        auto probability = 1.0;
        auto microOffset = 0.0;

        if (object->hasProperty ("velocity"))
            if (const auto value = readDouble (object->getProperty ("velocity")))
                velocity = *value;

        if (object->hasProperty ("probability"))
            if (const auto value = readDouble (object->getProperty ("probability")))
                probability = *value;

        if (object->hasProperty ("microOffsetBeats"))
            if (const auto value = readDouble (object->getProperty ("microOffsetBeats")))
                microOffset = *value;

        pattern.addNote (*step, *drum,
                         static_cast<float> (velocity),
                         static_cast<float> (probability),
                         microOffset);
    }

    return pattern;
}

} // namespace prw
