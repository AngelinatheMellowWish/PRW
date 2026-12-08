// SPDX-License-Identifier: AGPL-3.0-or-later
#include "Pattern/ClipLauncher.h"

#include <cmath>
#include <numeric>

namespace prw {

namespace {

int readIntProperty (const juce::DynamicObject& object, const char* name, int fallback)
{
    const auto value = object.getProperty (name);

    if (value.isInt() || value.isInt64())
        return static_cast<int> (static_cast<juce::int64> (value));

    if (value.isDouble())
    {
        const auto number = static_cast<double> (value);

        if (std::isfinite (number) && number == std::floor (number))
            return static_cast<int> (number);
    }

    return fallback;
}

} // namespace

double nextQuantizedBeat (double currentBeat, LaunchQuantize quantize, double beatsPerBar)
{
    if (! std::isfinite (currentBeat))
        currentBeat = 0.0;

    double step = 0.0;

    switch (quantize)
    {
        case LaunchQuantize::None:      return currentBeat;
        case LaunchQuantize::Sixteenth: step = 0.25; break;
        case LaunchQuantize::Eighth:    step = 0.5; break;
        case LaunchQuantize::Quarter:   step = 1.0; break;
        case LaunchQuantize::Bar:       step = beatsPerBar > 0.0 ? beatsPerBar : 4.0; break;
    }

    if (step <= 0.0)
        return currentBeat;

    return std::ceil (currentBeat / step - 1.0e-9) * step;
}

ClipLauncher::ClipLauncher (int scenes, int tracks)
    : scenes_ (juce::jmax (1, scenes)),
      tracks_ (juce::jmax (1, tracks))
{
    slots_.resize (static_cast<std::size_t> (scenes_ * tracks_));
    patterns_.resize (static_cast<std::size_t> (scenes_ * tracks_));
    notes_.resize (static_cast<std::size_t> (scenes_ * tracks_));
    trackStates_.resize (static_cast<std::size_t> (tracks_));
}

void ClipLauncher::resize (int scenes, int tracks)
{
    const auto newScenes = juce::jmax (1, scenes);
    const auto newTracks = juce::jmax (1, tracks);

    std::vector<Slot> newSlots (static_cast<std::size_t> (newScenes * newTracks));
    std::vector<std::optional<Pattern>> newPatterns (static_cast<std::size_t> (newScenes * newTracks));
    std::vector<std::optional<std::vector<MidiNote>>> newNotes (static_cast<std::size_t> (newScenes * newTracks));
    std::vector<TrackState> newStates (static_cast<std::size_t> (newTracks));

    for (int scene = 0; scene < juce::jmin (scenes_, newScenes); ++scene)
    {
        for (int track = 0; track < juce::jmin (tracks_, newTracks); ++track)
        {
            const auto oldIndex = static_cast<std::size_t> (scene * tracks_ + track);
            const auto newIndex = static_cast<std::size_t> (scene * newTracks + track);
            newSlots[newIndex] = slots_[oldIndex];
            newPatterns[newIndex] = patterns_[oldIndex];
            newNotes[newIndex] = notes_[oldIndex];
        }
    }

    for (int track = 0; track < juce::jmin (tracks_, newTracks); ++track)
        newStates[static_cast<std::size_t> (track)] = trackStates_[static_cast<std::size_t> (track)];

    slots_ = std::move (newSlots);
    patterns_ = std::move (newPatterns);
    notes_ = std::move (newNotes);
    trackStates_ = std::move (newStates);
    scenes_ = newScenes;
    tracks_ = newTracks;

    for (auto& state : trackStates_)
    {
        if (state.activeScene >= scenes_)
            state.activeScene = -1;

        if (state.pendingScene >= scenes_)
            state.pendingScene = -1;
    }
}

void ClipLauncher::moveTrack (int from, int to)
{
    if (! validTrack (from) || ! validTrack (to) || from == to)
        return;

    std::vector<int> order (static_cast<std::size_t> (tracks_));
    std::iota (order.begin(), order.end(), 0);

    const auto moved = order[static_cast<std::size_t> (from)];
    order.erase (order.begin() + from);
    order.insert (order.begin() + to, moved);

    std::vector<Slot> newSlots (static_cast<std::size_t> (scenes_ * tracks_));
    std::vector<std::optional<Pattern>> newPatterns (static_cast<std::size_t> (scenes_ * tracks_));
    std::vector<std::optional<std::vector<MidiNote>>> newNotes (static_cast<std::size_t> (scenes_ * tracks_));
    std::vector<TrackState> newStates (static_cast<std::size_t> (tracks_));

    for (int newTrack = 0; newTrack < tracks_; ++newTrack)
    {
        const auto oldTrack = order[static_cast<std::size_t> (newTrack)];
        newStates[static_cast<std::size_t> (newTrack)]
            = trackStates_[static_cast<std::size_t> (oldTrack)];

        for (int scene = 0; scene < scenes_; ++scene)
        {
            const auto oldIndex = static_cast<std::size_t> (scene * tracks_ + oldTrack);
            const auto newIndex = static_cast<std::size_t> (scene * tracks_ + newTrack);
            newSlots[newIndex] = slots_[oldIndex];
            newPatterns[newIndex] = patterns_[oldIndex];
            newNotes[newIndex] = notes_[oldIndex];
        }
    }

    slots_ = std::move (newSlots);
    patterns_ = std::move (newPatterns);
    notes_ = std::move (newNotes);
    trackStates_ = std::move (newStates);
}

void ClipLauncher::removeTrack (int track)
{
    if (! validTrack (track) || tracks_ <= 1)
        return;

    const auto newTracks = tracks_ - 1;
    std::vector<Slot> newSlots (static_cast<std::size_t> (scenes_ * newTracks));
    std::vector<std::optional<Pattern>> newPatterns (static_cast<std::size_t> (scenes_ * newTracks));
    std::vector<std::optional<std::vector<MidiNote>>> newNotes (static_cast<std::size_t> (scenes_ * newTracks));
    std::vector<TrackState> newStates (static_cast<std::size_t> (newTracks));
    int targetTrack = 0;

    for (int oldTrack = 0; oldTrack < tracks_; ++oldTrack)
    {
        if (oldTrack == track)
            continue;

        newStates[static_cast<std::size_t> (targetTrack)]
            = trackStates_[static_cast<std::size_t> (oldTrack)];

        for (int scene = 0; scene < scenes_; ++scene)
        {
            const auto oldIndex = static_cast<std::size_t> (scene * tracks_ + oldTrack);
            const auto newIndex = static_cast<std::size_t> (scene * newTracks + targetTrack);
            newSlots[newIndex] = slots_[oldIndex];
            newPatterns[newIndex] = patterns_[oldIndex];
            newNotes[newIndex] = notes_[oldIndex];
        }

        ++targetTrack;
    }

    slots_ = std::move (newSlots);
    patterns_ = std::move (newPatterns);
    notes_ = std::move (newNotes);
    trackStates_ = std::move (newStates);
    tracks_ = newTracks;
}

int ClipLauncher::numScenes() const
{
    return scenes_;
}

int ClipLauncher::numTracks() const
{
    return tracks_;
}

bool ClipLauncher::validTrack (int track) const
{
    return track >= 0 && track < tracks_;
}

bool ClipLauncher::validSlot (int scene, int track) const
{
    return scene >= 0 && scene < scenes_ && validTrack (track);
}

int ClipLauncher::slotIndex (int scene, int track) const
{
    return scene * tracks_ + track;
}

void ClipLauncher::setClip (int scene, int track, const juce::String& id)
{
    if (! validSlot (scene, track))
        return;

    auto& slot = slots_[static_cast<std::size_t> (slotIndex (scene, track))];
    slot.clipId = id;
    slot.present = id.isNotEmpty();
}

void ClipLauncher::clearClip (int scene, int track)
{
    if (! validSlot (scene, track))
        return;

    const auto index = static_cast<std::size_t> (slotIndex (scene, track));
    auto& slot = slots_[index];
    slot.clipId.clear();
    slot.present = false;
    patterns_[index].reset();
    notes_[index].reset();
}

bool ClipLauncher::hasClip (int scene, int track) const
{
    return validSlot (scene, track)
           && slots_[static_cast<std::size_t> (slotIndex (scene, track))].present;
}

juce::String ClipLauncher::clipId (int scene, int track) const
{
    if (! validSlot (scene, track))
        return {};

    return slots_[static_cast<std::size_t> (slotIndex (scene, track))].clipId;
}

void ClipLauncher::setClipPattern (int scene, int track, const Pattern& pattern)
{
    if (validSlot (scene, track))
        patterns_[static_cast<std::size_t> (slotIndex (scene, track))] = pattern;
}

const Pattern* ClipLauncher::patternFor (int scene, int track) const
{
    if (! validSlot (scene, track))
        return nullptr;

    const auto& pattern = patterns_[static_cast<std::size_t> (slotIndex (scene, track))];
    return pattern.has_value() ? &*pattern : nullptr;
}

void ClipLauncher::setClipNotes (int scene, int track, const std::vector<MidiNote>& notes)
{
    if (validSlot (scene, track))
        notes_[static_cast<std::size_t> (slotIndex (scene, track))] = notes;
}

const std::vector<ClipLauncher::MidiNote>* ClipLauncher::notesFor (int scene, int track) const
{
    if (! validSlot (scene, track))
        return nullptr;

    const auto& notes = notes_[static_cast<std::size_t> (slotIndex (scene, track))];
    return notes.has_value() ? &*notes : nullptr;
}

bool ClipLauncher::scheduleLaunch (int scene, int track, LaunchMode mode, LaunchQuantize quantize,
                                   double currentBeat, double& scheduledBeat)
{
    if (! validSlot (scene, track) || ! hasClip (scene, track))
        return false;

    auto& state = trackStates_[static_cast<std::size_t> (track)];

    auto target = scene;

    if (mode == LaunchMode::Toggle && state.activeScene == scene)
        target = pendingStop;

    state.pendingScene = target;
    state.pendingBeat = nextQuantizedBeat (currentBeat, quantize);
    state.mode = mode;
    scheduledBeat = state.pendingBeat;
    return true;
}

bool ClipLauncher::scheduleStop (int track, LaunchQuantize quantize, double currentBeat,
                                 double& scheduledBeat)
{
    if (! validTrack (track))
        return false;

    auto& state = trackStates_[static_cast<std::size_t> (track)];
    state.pendingScene = pendingStop;
    state.pendingBeat = nextQuantizedBeat (currentBeat, quantize);
    scheduledBeat = state.pendingBeat;
    return true;
}

void ClipLauncher::advanceTo (double beat)
{
    if (! std::isfinite (beat))
        return;

    for (auto& state : trackStates_)
    {
        if (state.pendingScene != -1 && state.pendingBeat <= beat + 1.0e-9)
        {
            state.activeScene = state.pendingScene == pendingStop ? -1 : state.pendingScene;
            state.pendingScene = -1;
        }
    }
}

int ClipLauncher::activeScene (int track) const
{
    return validTrack (track) ? trackStates_[static_cast<std::size_t> (track)].activeScene : -1;
}

int ClipLauncher::pendingScene (int track) const
{
    return validTrack (track) ? trackStates_[static_cast<std::size_t> (track)].pendingScene : -1;
}

LaunchMode ClipLauncher::activeMode (int track) const
{
    return validTrack (track) ? trackStates_[static_cast<std::size_t> (track)].mode
                              : LaunchMode::Trigger;
}

bool ClipLauncher::isPlaying (int track) const
{
    return activeScene (track) >= 0;
}

void ClipLauncher::stopAll()
{
    for (auto& state : trackStates_)
    {
        state.activeScene = -1;
        state.pendingScene = -1;
    }
}

void ClipLauncher::setFollowAction (int track, const FollowAction& action)
{
    if (validTrack (track))
        trackStates_[static_cast<std::size_t> (track)].follow = action;
}

FollowAction ClipLauncher::followAction (int track) const
{
    if (! validTrack (track))
        return {};

    return trackStates_[static_cast<std::size_t> (track)].follow;
}

int ClipLauncher::processFollowAction (int track, int currentScene, std::mt19937& rng) const
{
    if (! validTrack (track))
        return -1;

    return resolveFollowAction (trackStates_[static_cast<std::size_t> (track)].follow,
                                currentScene, scenes_, rng);
}

juce::var ClipLauncher::toJson() const
{
    juce::Array<juce::var> slots;

    for (int scene = 0; scene < scenes_; ++scene)
    {
        for (int track = 0; track < tracks_; ++track)
        {
            if (! hasClip (scene, track))
                continue;

            auto* object = new juce::DynamicObject();
            object->setProperty ("scene", scene);
            object->setProperty ("track", track);
            object->setProperty ("clipId", clipId (scene, track));

            if (const auto* pattern = patternFor (scene, track))
                object->setProperty ("pattern", pattern->toJson());

            if (const auto* notes = notesFor (scene, track))
            {
                juce::Array<juce::var> noteArray;

                for (const auto& note : *notes)
                {
                    auto* noteObject = new juce::DynamicObject();
                    noteObject->setProperty ("pitch", note.pitch);
                    noteObject->setProperty ("startBeat", note.startBeat);
                    noteObject->setProperty ("lengthBeats", note.lengthBeats);
                    noteObject->setProperty ("velocity", note.velocity);
                    noteArray.add (juce::var (noteObject));
                }

                object->setProperty ("notes", noteArray);
            }

            slots.add (juce::var (object));
        }
    }

    juce::Array<juce::var> follows;

    for (int track = 0; track < tracks_; ++track)
    {
        auto* object = new juce::DynamicObject();
        object->setProperty ("track", track);
        object->setProperty ("followAction",
                             trackStates_[static_cast<std::size_t> (track)].follow.toJson());
        follows.add (juce::var (object));
    }

    auto* root = new juce::DynamicObject();
    root->setProperty ("scenes", scenes_);
    root->setProperty ("tracks", tracks_);
    root->setProperty ("slots", slots);
    root->setProperty ("followActions", follows);
    return juce::var (root);
}

ClipLauncher ClipLauncher::fromJson (const juce::var& json)
{
    if (! json.isObject())
        return ClipLauncher();

    const auto* root = json.getDynamicObject();

    if (root == nullptr)
        return ClipLauncher();

    const auto scenes = readIntProperty (*root, "scenes", 8);
    const auto tracks = readIntProperty (*root, "tracks", 4);
    ClipLauncher launcher (scenes, tracks);

    if (const auto* slots = root->getProperty ("slots").getArray())
    {
        for (const auto& value : *slots)
        {
            if (! value.isObject())
                continue;

            const auto* object = value.getDynamicObject();

            if (object == nullptr)
                continue;

            const auto scene = readIntProperty (*object, "scene", -1);
            const auto track = readIntProperty (*object, "track", -1);
            const auto id = object->getProperty ("clipId").toString();

            if (scene < 0 || track < 0 || id.isEmpty())
                continue;

            launcher.setClip (scene, track, id);

            const auto pattern = object->getProperty ("pattern");

            if (pattern.isObject())
                launcher.setClipPattern (scene, track, Pattern::fromJson (pattern));

            if (const auto* notes = object->getProperty ("notes").getArray())
            {
                std::vector<MidiNote> loadedNotes;

                for (const auto& noteValue : *notes)
                {
                    const auto* noteObject = noteValue.isObject()
                                                 ? noteValue.getDynamicObject()
                                                 : nullptr;

                    if (noteObject == nullptr)
                        continue;

                    MidiNote note;
                    note.pitch = readIntProperty (*noteObject, "pitch", 60);
                    note.startBeat = static_cast<double> (noteObject->getProperty ("startBeat"));
                    note.lengthBeats = static_cast<double> (noteObject->getProperty ("lengthBeats"));
                    note.velocity = readIntProperty (*noteObject, "velocity", 100);
                    loadedNotes.push_back (note);
                }

                launcher.setClipNotes (scene, track, loadedNotes);
            }
        }
    }

    if (const auto* follows = root->getProperty ("followActions").getArray())
    {
        for (const auto& value : *follows)
        {
            if (! value.isObject())
                continue;

            const auto* object = value.getDynamicObject();

            if (object == nullptr)
                continue;

            const auto track = readIntProperty (*object, "track", -1);

            if (track < 0)
                continue;

            launcher.setFollowAction (track, FollowAction::fromJson (
                                                 object->getProperty ("followAction")));
        }
    }

    return launcher;
}

} // namespace prw
