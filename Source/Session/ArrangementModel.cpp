// SPDX-License-Identifier: AGPL-3.0-or-later
#include "Session/ArrangementModel.h"

#include <algorithm>
#include <cmath>
#include <utility>

namespace prw {

namespace {

bool isValidColourString (const juce::String& value)
{
    return (value.length() == 7 || value.length() == 9)
        && value.startsWithChar ('#')
        && value.substring (1).containsOnly ("0123456789abcdefABCDEF");
}

} // namespace

bool ArrangementModel::addTrack (const juce::String& id, const juce::String& name,
                                 const juce::String& group, const juce::String& colour)
{
    const auto trimmed = id.trim();

    if (trimmed.isEmpty() || findTrack (trimmed) != nullptr)
        return false;

    pushUndo();
    tracks_.push_back ({ trimmed, name, group.trim(), colour.trim() });
    return true;
}

bool ArrangementModel::removeTrack (const juce::String& id)
{
    if (findTrack (id) == nullptr)
        return false;

    pushUndo();

    tracks_.erase (std::remove_if (tracks_.begin(), tracks_.end(),
                                   [&id] (const ArrangementTrack& track)
                                   {
                                       return track.id == id;
                                   }),
                   tracks_.end());

    clips_.erase (std::remove_if (clips_.begin(), clips_.end(),
                                  [&id] (const ArrangementClip& clip)
                                  {
                                      return clip.trackId == id;
                                  }),
                  clips_.end());

    return true;
}

bool ArrangementModel::renameTrack (const juce::String& id, const juce::String& name)
{
    const auto trimmed = name.trim();

    if (trimmed.isEmpty())
        return false;

    for (auto& track : tracks_)
    {
        if (track.id == id)
        {
            pushUndo();
            track.name = trimmed;
            return true;
        }
    }

    return false;
}

bool ArrangementModel::setTrackGroup (const juce::String& id, const juce::String& group)
{
    for (auto& track : tracks_)
    {
        if (track.id == id)
        {
            pushUndo();
            track.group = group.trim();
            return true;
        }
    }

    return false;
}

bool ArrangementModel::setTrackColour (const juce::String& id, const juce::String& colour)
{
    const auto trimmed = colour.trim();

    if (trimmed.isNotEmpty() && ! isValidColourString (trimmed))
        return false;

    for (auto& track : tracks_)
    {
        if (track.id == id)
        {
            pushUndo();
            track.colour = trimmed;
            return true;
        }
    }

    return false;
}

bool ArrangementModel::moveTrack (const juce::String& id, int newIndex)
{
    const auto size = static_cast<int> (tracks_.size());

    if (size <= 0)
        return false;

    int from = -1;

    for (int i = 0; i < size; ++i)
        if (tracks_[static_cast<std::size_t> (i)].id == id)
        {
            from = i;
            break;
        }

    if (from < 0)
        return false;

    const auto target = juce::jlimit (0, size - 1, newIndex);

    if (from == target)
        return true;

    pushUndo();

    auto track = tracks_[static_cast<std::size_t> (from)];
    tracks_.erase (tracks_.begin() + from);
    tracks_.insert (tracks_.begin() + target, track);
    return true;
}

const std::vector<ArrangementTrack>& ArrangementModel::tracks() const
{
    return tracks_;
}

const ArrangementTrack* ArrangementModel::findTrack (const juce::String& id) const
{
    for (const auto& track : tracks_)
        if (track.id == id)
            return &track;

    return nullptr;
}

bool ArrangementModel::addClip (const ArrangementClip& clip, juce::String& error)
{
    error.clear();

    if (clip.id.trim().isEmpty())
    {
        error = "Clip id must not be empty";
        return false;
    }

    if (findClip (clip.id) != nullptr)
    {
        error = "Clip id already exists: " + clip.id;
        return false;
    }

    if (findTrack (clip.trackId) == nullptr)
    {
        error = "Unknown track: " + clip.trackId;
        return false;
    }

    if (! std::isfinite (clip.startBeat))
    {
        error = "Clip start must be finite";
        return false;
    }

    if (! std::isfinite (clip.lengthBeats) || clip.lengthBeats <= 0.0)
    {
        error = "Clip length must be positive";
        return false;
    }

    pushUndo();

    auto copy = clip;
    copy.id = clip.id.trim();
    clips_.push_back (std::move (copy));
    return true;
}

bool ArrangementModel::removeClip (const juce::String& id)
{
    if (findClip (id) == nullptr)
        return false;

    pushUndo();

    clips_.erase (std::remove_if (clips_.begin(), clips_.end(),
                                  [&id] (const ArrangementClip& clip)
                                  {
                                      return clip.id == id;
                                  }),
                  clips_.end());

    selectedClipIds_.erase (std::remove (selectedClipIds_.begin(), selectedClipIds_.end(), id),
                            selectedClipIds_.end());

    return true;
}

bool ArrangementModel::moveClip (const juce::String& id, double newStartBeat)
{
    if (! std::isfinite (newStartBeat))
        return false;

    for (auto& clip : clips_)
    {
        if (clip.id == id)
        {
            pushUndo();
            clip.startBeat = juce::jmax (0.0, newStartBeat);
            return true;
        }
    }

    return false;
}

bool ArrangementModel::resizeClip (const juce::String& id, double newLengthBeats)
{
    if (! std::isfinite (newLengthBeats))
        return false;

    for (auto& clip : clips_)
    {
        if (clip.id == id)
        {
            pushUndo();
            clip.lengthBeats = juce::jmax (0.25, newLengthBeats);
            return true;
        }
    }

    return false;
}

bool ArrangementModel::copyClip (const juce::String& id)
{
    const auto* clip = findClip (id);

    if (clip == nullptr)
        return false;

    clipboard_ = { *clip };
    return true;
}

bool ArrangementModel::pasteClip (const juce::String& newId)
{
    if (clipboard_.empty())
        return false;

    auto copy = clipboard_.front();
    copy.id = newId;
    copy.startBeat = copy.startBeat + copy.lengthBeats;

    juce::String error;
    return addClip (copy, error);
}

bool ArrangementModel::copySelectedClips()
{
    clipboard_.clear();

    for (const auto& id : selectedClipIds_)
        if (const auto* clip = findClip (id))
            clipboard_.push_back (*clip);

    return ! clipboard_.empty();
}

bool ArrangementModel::pasteClips (const juce::String& idPrefix)
{
    if (clipboard_.empty())
        return false;

    double minStart = clipboard_.front().startBeat;
    double maxEnd = clipboard_.front().startBeat + clipboard_.front().lengthBeats;

    for (const auto& clip : clipboard_)
    {
        minStart = juce::jmin (minStart, clip.startBeat);
        maxEnd = juce::jmax (maxEnd, clip.startBeat + clip.lengthBeats);
    }

    const auto blockLength = juce::jmax (0.25, maxEnd - minStart);
    bool added = false;

    for (std::size_t i = 0; i < clipboard_.size(); ++i)
    {
        auto copy = clipboard_[i];
        copy.id = idPrefix + "-" + juce::String (static_cast<int> (i));
        copy.startBeat += blockLength;

        juce::String error;

        if (addClip (copy, error))
            added = true;
    }

    return added;
}

bool ArrangementModel::setClipLoop (const juce::String& id, bool loop)
{
    for (auto& clip : clips_)
    {
        if (clip.id == id)
        {
            pushUndo();
            clip.loop = loop;
            return true;
        }
    }

    return false;
}

bool ArrangementModel::setClipFade (const juce::String& id, double fadeInBeats, double fadeOutBeats)
{
    for (auto& clip : clips_)
    {
        if (clip.id == id)
        {
            pushUndo();
            clip.fadeInBeats = juce::jlimit (0.0, clip.lengthBeats, fadeInBeats);
            clip.fadeOutBeats = juce::jlimit (0.0, clip.lengthBeats, fadeOutBeats);
            return true;
        }
    }

    return false;
}

bool ArrangementModel::setClipAudioFile (const juce::String& id, const juce::String& audioFile)
{
    for (auto& clip : clips_)
    {
        if (clip.id == id)
        {
            clip.audioFile = audioFile;
            return true;
        }
    }

    return false;
}

bool ArrangementModel::moveSelectedClips (double deltaBeats, bool recordUndo)
{
    if (! std::isfinite (deltaBeats) || selectedClipIds_.empty())
        return false;

    if (recordUndo)
        pushUndo();

    for (const auto& id : selectedClipIds_)
        for (auto& clip : clips_)
            if (clip.id == id)
            {
                clip.startBeat = juce::jmax (0.0, clip.startBeat + deltaBeats);
                break;
            }

    return true;
}

const ArrangementClip* ArrangementModel::findClip (const juce::String& id) const
{
    for (const auto& clip : clips_)
        if (clip.id == id)
            return &clip;

    return nullptr;
}

const std::vector<ArrangementClip>& ArrangementModel::clips() const
{
    return clips_;
}

std::vector<ArrangementClip> ArrangementModel::clipsOnTrack (const juce::String& trackId) const
{
    std::vector<ArrangementClip> result;

    for (const auto& clip : clips_)
        if (clip.trackId == trackId)
            result.push_back (clip);

    return result;
}

void ArrangementModel::setZoom (double pixelsPerBeat)
{
    if (std::isfinite (pixelsPerBeat) && pixelsPerBeat > 0.0)
        pixelsPerBeat_ = pixelsPerBeat;
}

double ArrangementModel::getZoom() const
{
    return pixelsPerBeat_;
}

double ArrangementModel::beatToPixel (double beat) const
{
    return beat * pixelsPerBeat_;
}

double ArrangementModel::pixelToBeat (double pixel) const
{
    return pixel / pixelsPerBeat_;
}

void ArrangementModel::setSelectedClip (const juce::String& id)
{
    selectedClipIds_.clear();

    if (findClip (id) != nullptr)
        selectedClipIds_.push_back (id);
}

juce::String ArrangementModel::selectedClip() const
{
    return selectedClipIds_.empty() ? juce::String() : selectedClipIds_.front();
}

void ArrangementModel::toggleClipSelection (const juce::String& id)
{
    if (findClip (id) == nullptr)
        return;

    const auto found = std::find (selectedClipIds_.begin(), selectedClipIds_.end(), id);

    if (found != selectedClipIds_.end())
        selectedClipIds_.erase (found);
    else
        selectedClipIds_.push_back (id);
}

void ArrangementModel::setSelectedClips (const std::vector<juce::String>& ids)
{
    selectedClipIds_.clear();

    for (const auto& id : ids)
        if (findClip (id) != nullptr
            && std::find (selectedClipIds_.begin(), selectedClipIds_.end(), id) == selectedClipIds_.end())
            selectedClipIds_.push_back (id);
}

int ArrangementModel::selectClipsInGroup (const juce::String& group)
{
    const auto trimmed = group.trim();
    std::vector<juce::String> ids;

    if (trimmed.isNotEmpty())
    {
        for (const auto& clip : clips_)
        {
            const auto* track = findTrack (clip.trackId);

            if (track != nullptr && track->group.equalsIgnoreCase (trimmed))
                ids.push_back (clip.id);
        }
    }

    setSelectedClips (ids);
    return static_cast<int> (ids.size());
}

void ArrangementModel::clearSelection()
{
    selectedClipIds_.clear();
}

bool ArrangementModel::isClipSelected (const juce::String& id) const
{
    return std::find (selectedClipIds_.begin(), selectedClipIds_.end(), id) != selectedClipIds_.end();
}

const std::vector<juce::String>& ArrangementModel::selectedClips() const
{
    return selectedClipIds_;
}

ArrangementModel::Snapshot ArrangementModel::snapshot() const
{
    return { tracks_, clips_, selectedClipIds_ };
}

void ArrangementModel::restore (const Snapshot& state)
{
    tracks_ = state.tracks;
    clips_ = state.clips;
    selectedClipIds_ = state.selectedClips;
}

void ArrangementModel::pushUndo()
{
    if (restoring_)
        return;

    undoStack_.push_back (snapshot());

    if (static_cast<int> (undoStack_.size()) > maxHistory)
        undoStack_.erase (undoStack_.begin());

    redoStack_.clear();
}

bool ArrangementModel::canUndo() const
{
    return ! undoStack_.empty();
}

bool ArrangementModel::canRedo() const
{
    return ! redoStack_.empty();
}

bool ArrangementModel::undo()
{
    if (undoStack_.empty())
        return false;

    auto state = undoStack_.back();
    undoStack_.pop_back();
    redoStack_.push_back (snapshot());

    restoring_ = true;
    restore (state);
    restoring_ = false;
    return true;
}

bool ArrangementModel::redo()
{
    if (redoStack_.empty())
        return false;

    auto state = redoStack_.back();
    redoStack_.pop_back();
    undoStack_.push_back (snapshot());

    restoring_ = true;
    restore (state);
    restoring_ = false;
    return true;
}

namespace {

double readNumber (const juce::var& value, double fallback)
{
    if (value.isInt() || value.isInt64())
        return static_cast<double> (static_cast<juce::int64> (value));

    if (value.isDouble())
    {
        const auto number = static_cast<double> (value);

        if (std::isfinite (number))
            return number;
    }

    return fallback;
}

} // namespace

juce::var ArrangementModel::toJson() const
{
    juce::Array<juce::var> trackArray;

    for (const auto& track : tracks_)
    {
        auto* object = new juce::DynamicObject();
        object->setProperty ("id", track.id);
        object->setProperty ("name", track.name);
        object->setProperty ("group", track.group);
        object->setProperty ("colour", track.colour);
        trackArray.add (juce::var (object));
    }

    juce::Array<juce::var> clipArray;

    for (const auto& clip : clips_)
    {
        auto* object = new juce::DynamicObject();
        object->setProperty ("id", clip.id);
        object->setProperty ("trackId", clip.trackId);
        object->setProperty ("startBeat", clip.startBeat);
        object->setProperty ("lengthBeats", clip.lengthBeats);
        object->setProperty ("loop", clip.loop);
        object->setProperty ("fadeInBeats", clip.fadeInBeats);
        object->setProperty ("fadeOutBeats", clip.fadeOutBeats);
        object->setProperty ("audioFile", clip.audioFile);
        clipArray.add (juce::var (object));
    }

    auto* root = new juce::DynamicObject();
    root->setProperty ("tracks", trackArray);
    root->setProperty ("clips", clipArray);
    return juce::var (root);
}

ArrangementModel ArrangementModel::fromJson (const juce::var& json)
{
    ArrangementModel model;

    if (! json.isObject())
        return model;

    const auto* root = json.getDynamicObject();

    if (root == nullptr)
        return model;

    if (const auto* tracks = root->getProperty ("tracks").getArray())
    {
        for (const auto& value : *tracks)
        {
            if (! value.isObject())
                continue;

            const auto* object = value.getDynamicObject();

            if (object == nullptr)
                continue;

            model.addTrack (object->getProperty ("id").toString(),
                            object->getProperty ("name").toString(),
                            object->getProperty ("group").toString(),
                            object->getProperty ("colour").toString());
        }
    }

    juce::String error;

    if (const auto* clips = root->getProperty ("clips").getArray())
    {
        for (const auto& value : *clips)
        {
            if (! value.isObject())
                continue;

            const auto* object = value.getDynamicObject();

            if (object == nullptr)
                continue;

            ArrangementClip clip;
            clip.id = object->getProperty ("id").toString();
            clip.trackId = object->getProperty ("trackId").toString();
            clip.startBeat = readNumber (object->getProperty ("startBeat"), 0.0);
            clip.lengthBeats = readNumber (object->getProperty ("lengthBeats"), 0.0);
            clip.loop = static_cast<bool> (object->getProperty ("loop"));
            clip.fadeInBeats = readNumber (object->getProperty ("fadeInBeats"), 0.0);
            clip.fadeOutBeats = readNumber (object->getProperty ("fadeOutBeats"), 0.0);
            clip.audioFile = object->getProperty ("audioFile").toString();
            model.addClip (clip, error);
        }
    }

    model.undoStack_.clear();
    model.redoStack_.clear();
    return model;
}

} // namespace prw
