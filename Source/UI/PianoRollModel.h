// SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include <vector>

#include <juce_core/juce_core.h>

namespace prw {

struct PianoRollNote {
    int id = 0;
    int pitch = 60;
    double startBeat = 0.0;
    double lengthBeats = 1.0;
    int velocity = 100;
};

class PianoRollModel {
public:
    /** Returns the new note id, or 0 when the note is invalid. */
    int addNote (int pitch, double startBeat, double lengthBeats, int velocity = 100);
    bool removeNote (int id);
    bool moveNote (int id, int pitch, double startBeat);
    bool setLength (int id, double lengthBeats);
    bool setVelocity (int id, int velocity);
    void quantize (double gridBeats);

    const std::vector<PianoRollNote>& notes() const;
    const PianoRollNote* findNote (int id) const;

    bool canUndo() const;
    bool canRedo() const;
    bool undo();
    bool redo();

    juce::var toJson() const;
    static PianoRollModel fromJson (const juce::var& json);

private:
    void pushUndo();

    std::vector<PianoRollNote> notes_;
    int nextId_ = 1;
    std::vector<std::vector<PianoRollNote>> undoStack_;
    std::vector<std::vector<PianoRollNote>> redoStack_;
    bool restoring_ = false;
    static constexpr int maxHistory = 100;
};

} // namespace prw
