// SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include <vector>

#include <juce_core/juce_core.h>

#include "Persistence/ProjectSerializer.h"

namespace prw {

/** Snapshot-based undo/redo history for whole-project state. */
class ProjectHistory {
public:
    explicit ProjectHistory (int maxEntries = 50);

    void reset();
    bool commit (const ProjectData& project);

    bool canUndo() const;
    bool canRedo() const;
    bool undo (ProjectData& out);
    bool redo (ProjectData& out);

    int size() const;
    int position() const;

private:
    juce::String stateId (const ProjectData& project) const;

    std::vector<ProjectData> states_;
    int index_ = -1;
    int maxEntries_ = 50;
    juce::String lastStateId_;
};

} // namespace prw
