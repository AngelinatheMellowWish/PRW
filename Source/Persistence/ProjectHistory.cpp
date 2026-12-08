// SPDX-License-Identifier: AGPL-3.0-or-later
#include "Persistence/ProjectHistory.h"

#include <algorithm>

namespace prw {

ProjectHistory::ProjectHistory (int maxEntries)
    : maxEntries_ (juce::jmax (1, maxEntries))
{
}

void ProjectHistory::reset()
{
    states_.clear();
    index_ = -1;
    lastStateId_.clear();
}

juce::String ProjectHistory::stateId (const ProjectData& project) const
{
    return juce::JSON::toString (ProjectSerializer::toJson (project), false);
}

bool ProjectHistory::commit (const ProjectData& project)
{
    const auto id = stateId (project);

    if (id == lastStateId_ && index_ >= 0)
        return false;

    if (index_ + 1 < static_cast<int> (states_.size()))
        states_.erase (states_.begin() + index_ + 1, states_.end());

    states_.push_back (project);

    while (static_cast<int> (states_.size()) > maxEntries_)
        states_.erase (states_.begin());

    index_ = static_cast<int> (states_.size()) - 1;
    lastStateId_ = id;
    return true;
}

bool ProjectHistory::canUndo() const
{
    return index_ > 0;
}

bool ProjectHistory::canRedo() const
{
    return index_ + 1 < static_cast<int> (states_.size());
}

bool ProjectHistory::undo (ProjectData& out)
{
    if (! canUndo())
        return false;

    --index_;
    out = states_[static_cast<std::size_t> (index_)];
    lastStateId_ = stateId (out);
    return true;
}

bool ProjectHistory::redo (ProjectData& out)
{
    if (! canRedo())
        return false;

    ++index_;
    out = states_[static_cast<std::size_t> (index_)];
    lastStateId_ = stateId (out);
    return true;
}

int ProjectHistory::size() const
{
    return static_cast<int> (states_.size());
}

int ProjectHistory::position() const
{
    return index_;
}

} // namespace prw
