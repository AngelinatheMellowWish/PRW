// SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include <optional>
#include <vector>

#include "Pattern/FollowAction.h"
#include "Pattern/Pattern.h"

namespace prw {

enum class LaunchQuantize {
    None,
    Sixteenth,
    Eighth,
    Quarter,
    Bar
};

enum class LaunchMode {
    Trigger,
    Gate,
    Toggle
};

/** Smallest beat >= currentBeat on the quantize grid. */
double nextQuantizedBeat (double currentBeat, LaunchQuantize quantize, double beatsPerBar = 4.0);

/**
    Headless scene/clip launcher. Launches are scheduled onto a quantize grid
    and applied by advanceTo(); stopping uses the same grid.
*/
class ClipLauncher {
public:
    ClipLauncher (int scenes = 8, int tracks = 4);

    /** Resizes the grid, preserving the overlapping top-left region. */
    void resize (int scenes, int tracks);

    /** Moves a whole track column (clips, patterns, launch state) to a new index. */
    void moveTrack (int from, int to);

    /** Removes a track column and shifts later tracks left. */
    void removeTrack (int track);

    int numScenes() const;
    int numTracks() const;

    void setClip (int scene, int track, const juce::String& clipId);
    void clearClip (int scene, int track);
    bool hasClip (int scene, int track) const;
    juce::String clipId (int scene, int track) const;

    void setClipPattern (int scene, int track, const Pattern& pattern);
    const Pattern* patternFor (int scene, int track) const;

    struct MidiNote {
        int pitch = 60;
        double startBeat = 0.0;
        double lengthBeats = 1.0;
        int velocity = 100;
    };

    void setClipNotes (int scene, int track, const std::vector<MidiNote>& notes);
    const std::vector<MidiNote>* notesFor (int scene, int track) const;

    bool scheduleLaunch (int scene, int track, LaunchMode mode, LaunchQuantize quantize,
                         double currentBeat, double& scheduledBeat);
    bool scheduleStop (int track, LaunchQuantize quantize, double currentBeat, double& scheduledBeat);
    void advanceTo (double beat);

    int activeScene (int track) const;
    /** -1 = no pending change, -2 = a stop is pending. */
    int pendingScene (int track) const;
    LaunchMode activeMode (int track) const;
    bool isPlaying (int track) const;
    void stopAll();

    void setFollowAction (int track, const FollowAction& action);
    FollowAction followAction (int track) const;
    int processFollowAction (int track, int currentScene, std::mt19937& rng) const;

    juce::var toJson() const;
    static ClipLauncher fromJson (const juce::var& json);

private:
    static constexpr int pendingStop = -2;

    struct Slot {
        juce::String clipId;
        bool present = false;
    };

    struct TrackState {
        int activeScene = -1;
        int pendingScene = -1;
        double pendingBeat = 0.0;
        LaunchMode mode = LaunchMode::Trigger;
        FollowAction follow;
    };

    bool validSlot (int scene, int track) const;
    bool validTrack (int track) const;
    int slotIndex (int scene, int track) const;

    int scenes_ = 0;
    int tracks_ = 0;
    std::vector<Slot> slots_;
    std::vector<std::optional<Pattern>> patterns_;
    std::vector<std::optional<std::vector<MidiNote>>> notes_;
    std::vector<TrackState> trackStates_;
};

} // namespace prw
