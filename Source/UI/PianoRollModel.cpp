// SPDX-License-Identifier: AGPL-3.0-or-later
#include "UI/PianoRollModel.h"

#include <cmath>

namespace prw {

void PianoRollModel::pushUndo()
{
    if (restoring_)
        return;

    undoStack_.push_back (notes_);

    if (static_cast<int> (undoStack_.size()) > maxHistory)
        undoStack_.erase (undoStack_.begin());

    redoStack_.clear();
}

bool PianoRollModel::canUndo() const
{
    return ! undoStack_.empty();
}

bool PianoRollModel::canRedo() const
{
    return ! redoStack_.empty();
}

bool PianoRollModel::undo()
{
    if (undoStack_.empty())
        return false;

    redoStack_.push_back (notes_);
    notes_ = undoStack_.back();
    undoStack_.pop_back();
    return true;
}

bool PianoRollModel::redo()
{
    if (redoStack_.empty())
        return false;

    undoStack_.push_back (notes_);
    notes_ = redoStack_.back();
    redoStack_.pop_back();
    return true;
}

int PianoRollModel::addNote (int pitch, double startBeat, double lengthBeats, int velocity)
{
    if (pitch < 0 || pitch > 127)
        return 0;

    if (! std::isfinite (startBeat) || startBeat < 0.0)
        return 0;

    if (! std::isfinite (lengthBeats) || lengthBeats <= 0.0)
        return 0;

    pushUndo();

    PianoRollNote note;
    note.id = nextId_++;
    note.pitch = pitch;
    note.startBeat = startBeat;
    note.lengthBeats = lengthBeats;
    note.velocity = juce::jlimit (1, 127, velocity);
    notes_.push_back (note);
    return note.id;
}

bool PianoRollModel::removeNote (int id)
{
    for (auto it = notes_.begin(); it != notes_.end(); ++it)
    {
        if (it->id == id)
        {
            pushUndo();
            notes_.erase (it);
            return true;
        }
    }

    return false;
}

bool PianoRollModel::moveNote (int id, int pitch, double startBeat)
{
    if (pitch < 0 || pitch > 127 || ! std::isfinite (startBeat) || startBeat < 0.0)
        return false;

    for (auto& note : notes_)
    {
        if (note.id == id)
        {
            pushUndo();
            note.pitch = pitch;
            note.startBeat = startBeat;
            return true;
        }
    }

    return false;
}

bool PianoRollModel::setLength (int id, double lengthBeats)
{
    if (! std::isfinite (lengthBeats) || lengthBeats <= 0.0)
        return false;

    for (auto& note : notes_)
    {
        if (note.id == id)
        {
            pushUndo();
            note.lengthBeats = lengthBeats;
            return true;
        }
    }

    return false;
}

bool PianoRollModel::setVelocity (int id, int velocity)
{
    for (auto& note : notes_)
    {
        if (note.id == id)
        {
            pushUndo();
            note.velocity = juce::jlimit (1, 127, velocity);
            return true;
        }
    }

    return false;
}

void PianoRollModel::quantize (double gridBeats)
{
    if (! std::isfinite (gridBeats) || gridBeats <= 0.0)
        return;

    pushUndo();

    for (auto& note : notes_)
        note.startBeat = juce::jmax (0.0, std::round (note.startBeat / gridBeats) * gridBeats);
}

const std::vector<PianoRollNote>& PianoRollModel::notes() const
{
    return notes_;
}

const PianoRollNote* PianoRollModel::findNote (int id) const
{
    for (const auto& note : notes_)
        if (note.id == id)
            return &note;

    return nullptr;
}

juce::var PianoRollModel::toJson() const
{
    juce::Array<juce::var> notes;

    for (const auto& note : notes_)
    {
        auto* object = new juce::DynamicObject();
        object->setProperty ("id", note.id);
        object->setProperty ("pitch", note.pitch);
        object->setProperty ("startBeat", note.startBeat);
        object->setProperty ("lengthBeats", note.lengthBeats);
        object->setProperty ("velocity", note.velocity);
        notes.add (juce::var (object));
    }

    auto* root = new juce::DynamicObject();
    root->setProperty ("nextId", nextId_);
    root->setProperty ("notes", notes);
    return juce::var (root);
}

PianoRollModel PianoRollModel::fromJson (const juce::var& json)
{
    PianoRollModel model;

    if (! json.isObject())
        return model;

    const auto* root = json.getDynamicObject();

    if (root == nullptr)
        return model;

    int maxId = 0;

    if (const auto* notes = root->getProperty ("notes").getArray())
    {
        for (const auto& value : *notes)
        {
            if (! value.isObject())
                continue;

            const auto* object = value.getDynamicObject();

            if (object == nullptr)
                continue;

            PianoRollNote note;
            note.id = static_cast<int> (object->getProperty ("id"));
            note.pitch = juce::jlimit (0, 127, static_cast<int> (object->getProperty ("pitch")));
            note.startBeat = static_cast<double> (object->getProperty ("startBeat"));
            note.lengthBeats = static_cast<double> (object->getProperty ("lengthBeats"));
            note.velocity = juce::jlimit (1, 127, static_cast<int> (object->getProperty ("velocity")));

            if (note.id <= 0 || ! std::isfinite (note.startBeat) || note.startBeat < 0.0
                || ! std::isfinite (note.lengthBeats) || note.lengthBeats <= 0.0)
                continue;

            maxId = juce::jmax (maxId, note.id);
            model.notes_.push_back (note);
        }
    }

    const auto storedNextId = static_cast<int> (root->getProperty ("nextId"));
    model.nextId_ = juce::jmax (storedNextId, maxId + 1);
    return model;
}

} // namespace prw
