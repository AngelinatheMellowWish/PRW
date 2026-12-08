// SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include <optional>
#include <vector>

#include <juce_core/juce_core.h>

namespace prw {

struct ArrangementTrack {
    juce::String id;
    juce::String name;
    juce::String group;
    juce::String colour;
};

struct ArrangementClip {
    juce::String id;
    juce::String trackId;
    double startBeat = 0.0;
    double lengthBeats = 0.0;
    bool loop = false;
    double fadeInBeats = 0.0;
    double fadeOutBeats = 0.0;
    juce::String audioFile;
};

/** Headless model for the Arrangement timeline: tracks, clips, zoom, selection. */
class ArrangementModel {
public:
    bool addTrack (const juce::String& id, const juce::String& name,
                   const juce::String& group = {}, const juce::String& colour = {});
    bool removeTrack (const juce::String& id);
    bool renameTrack (const juce::String& id, const juce::String& name);
    bool setTrackGroup (const juce::String& id, const juce::String& group);
    bool setTrackColour (const juce::String& id, const juce::String& colour);
    bool moveTrack (const juce::String& id, int newIndex);
    const std::vector<ArrangementTrack>& tracks() const;
    const ArrangementTrack* findTrack (const juce::String& id) const;

    bool addClip (const ArrangementClip& clip, juce::String& error);
    bool removeClip (const juce::String& id);
    bool moveClip (const juce::String& id, double newStartBeat);
    bool resizeClip (const juce::String& id, double newLengthBeats);
    bool copyClip (const juce::String& id);
    bool pasteClip (const juce::String& newId);
    bool copySelectedClips();
    bool pasteClips (const juce::String& idPrefix);
    bool setClipLoop (const juce::String& id, bool loop);
    bool setClipFade (const juce::String& id, double fadeInBeats, double fadeOutBeats);
    bool setClipAudioFile (const juce::String& id, const juce::String& audioFile);
    bool moveSelectedClips (double deltaBeats, bool recordUndo);
    const ArrangementClip* findClip (const juce::String& id) const;
    const std::vector<ArrangementClip>& clips() const;
    std::vector<ArrangementClip> clipsOnTrack (const juce::String& trackId) const;

    juce::var toJson() const;
    static ArrangementModel fromJson (const juce::var& json);

    void setZoom (double pixelsPerBeat);
    double getZoom() const;
    double beatToPixel (double beat) const;
    double pixelToBeat (double pixel) const;

    int selectClipsInGroup (const juce::String& group);
    void setSelectedClip (const juce::String& id);
    juce::String selectedClip() const;
    void toggleClipSelection (const juce::String& id);
    void setSelectedClips (const std::vector<juce::String>& ids);
    void clearSelection();
    bool isClipSelected (const juce::String& id) const;
    const std::vector<juce::String>& selectedClips() const;

    bool canUndo() const;
    bool canRedo() const;
    bool undo();
    bool redo();

private:
    struct Snapshot {
        std::vector<ArrangementTrack> tracks;
        std::vector<ArrangementClip> clips;
        std::vector<juce::String> selectedClips;
    };

    Snapshot snapshot() const;
    void restore (const Snapshot& state);
    void pushUndo();

    std::vector<ArrangementTrack> tracks_;
    std::vector<ArrangementClip> clips_;
    double pixelsPerBeat_ = 48.0;
    std::vector<juce::String> selectedClipIds_;

    std::vector<Snapshot> undoStack_;
    std::vector<Snapshot> redoStack_;
    std::vector<ArrangementClip> clipboard_;
    bool restoring_ = false;
    static constexpr int maxHistory = 100;
};

} // namespace prw
