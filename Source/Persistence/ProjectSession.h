// SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include <juce_core/juce_core.h>

#include "Core/AutosaveService.h"
#include "Persistence/ProjectSerializer.h"

namespace prw {

/**
    Tracks the active project file, dirty state, autosave snapshots and the
    recent-project list. All file access happens on the message thread.
*/
class ProjectSession {
public:
    ProjectSession (juce::File settingsFile, juce::File autosaveDirectory,
                    int maxSnapshots = 5);

    static juce::File defaultSettingsFile();
    static juce::File defaultAutosaveDirectory();

    void reset();
    bool isDirty() const;
    void markDirty();
    void clearDirty();

    const juce::File& currentFile() const;
    juce::String projectName() const;
    void setProjectName (const juce::String& name);

    bool open (const juce::File& file, ProjectData& out, juce::String& error);
    bool save (const ProjectData& project, const juce::File& file, juce::String& error);
    bool saveCurrent (const ProjectData& project, juce::String& error);

    juce::StringArray recentFiles() const;
    void addRecent (const juce::File& file);

    juce::String language() const;
    void setLanguage (const juce::String& language);

    float uiScale() const;
    void setUiScale (float scale);

    int autosaveSeconds() const;
    void setAutosaveSeconds (int seconds);

    AutosaveService& autosaveService();
    const AutosaveService& autosaveService() const;

    bool autosave (const ProjectData& project, juce::String& error);
    bool hasRecoverableSnapshot() const;
    bool loadLatestSnapshot (ProjectData& out, juce::String& error) const;

    void beginSession();
    void endSession();
    bool hasCrashMarker() const;

private:
    void loadSettings();
    void saveSettings() const;

    juce::File settingsFile_;
    AutosaveService autosave_;
    juce::File currentFile_;
    juce::String projectName_ = "Untitled";
    juce::StringArray recentFiles_;
    juce::String language_ = "en";
    float uiScale_ = 1.0f;
    int autosaveSeconds_ = 30;
    bool dirty_ = false;
};

} // namespace prw
