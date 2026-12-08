// SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include <vector>

#include <juce_core/juce_core.h>

#include "Persistence/ProjectSerializer.h"

namespace prw {

class AutosaveService {
public:
    explicit AutosaveService (juce::File directory, int maxSnapshots = 5);

    const juce::File& getDirectory() const;
    int getMaxSnapshots() const;

    void markDirty();
    bool isDirty() const;
    void clearDirty();

    bool saveSnapshot (const ProjectData& project, juce::String& error);
    std::vector<juce::File> snapshots() const;
    juce::File latestSnapshot() const;

    juce::File markerFile() const;
    void beginSession();
    void endSession();
    bool hasCrashMarker() const;

private:
    juce::File directory_;
    int maxSnapshots_ = 5;
    int counter_ = 0;
    bool dirty_ = false;
};

} // namespace prw
