// SPDX-License-Identifier: AGPL-3.0-or-later
#include <catch2/catch_test_macros.hpp>

#include <juce_core/juce_core.h>

#include "Persistence/ProjectSession.h"

using namespace prw;

namespace {

struct TempProjectEnvironment {
    juce::File root;
    juce::File settings;
    juce::File autosave;

    TempProjectEnvironment()
        : root (juce::File::getSpecialLocation (juce::File::tempDirectory)
                    .getChildFile ("prw_session_" + juce::Uuid().toString()))
    {
        root.createDirectory();
        settings = root.getChildFile ("settings.json");
        autosave = root.getChildFile ("Autosave");
    }

    ~TempProjectEnvironment()
    {
        root.deleteRecursively();
    }
};

ProjectData makeProject()
{
    ProjectData project;
    project.name = "Session Demo";
    REQUIRE (project.arrangement.addTrack ("drums", "Drums"));
    REQUIRE (project.mixer.addChannel ("drums", "Drums"));
    return project;
}

} // namespace

TEST_CASE ("project session starts clean and tracks dirty state")
{
    TempProjectEnvironment env;
    ProjectSession session (env.settings, env.autosave);

    REQUIRE (session.projectName() == "Untitled");
    REQUIRE_FALSE (session.isDirty());
    REQUIRE_FALSE (session.currentFile().existsAsFile());
    REQUIRE (session.recentFiles().isEmpty());

    session.markDirty();
    REQUIRE (session.isDirty());

    session.clearDirty();
    REQUIRE_FALSE (session.isDirty());

    session.setProjectName ("Song");
    REQUIRE (session.projectName() == "Song");
}

TEST_CASE ("project session saves and reopens a project file")
{
    TempProjectEnvironment env;
    ProjectSession session (env.settings, env.autosave);
    const auto file = env.root.getChildFile ("session-demo.prw.json");

    juce::String error;
    REQUIRE (session.save (makeProject(), file, error));
    REQUIRE (error.isEmpty());
    REQUIRE (file.existsAsFile());
    REQUIRE (session.currentFile() == file);
    REQUIRE (session.projectName() == "session-demo");
    REQUIRE_FALSE (session.isDirty());
    REQUIRE (session.recentFiles().contains (file.getFullPathName()));

    ProjectSession reopened (env.settings, env.autosave);
    REQUIRE (reopened.recentFiles().contains (file.getFullPathName()));

    ProjectData loaded;
    REQUIRE (reopened.open (file, loaded, error));
    REQUIRE (error.isEmpty());
    REQUIRE (loaded.name == "session-demo");
    REQUIRE (loaded.arrangement.tracks().size() == 1);
    REQUIRE_FALSE (reopened.isDirty());
}

TEST_CASE ("project session autosaves only dirty projects and recovers them")
{
    TempProjectEnvironment env;
    ProjectSession session (env.settings, env.autosave);

    juce::String error;
    REQUIRE (session.autosave (makeProject(), error));
    REQUIRE_FALSE (session.hasRecoverableSnapshot());

    session.markDirty();
    REQUIRE (session.autosave (makeProject(), error));
    REQUIRE (session.hasRecoverableSnapshot());

    ProjectData recovered;
    REQUIRE (session.loadLatestSnapshot (recovered, error));
    REQUIRE (recovered.arrangement.tracks().size() == 1);
}

TEST_CASE ("project session crash marker is cleared on clean shutdown")
{
    TempProjectEnvironment env;
    ProjectSession session (env.settings, env.autosave);

    REQUIRE_FALSE (session.hasCrashMarker());
    session.beginSession();
    REQUIRE (session.hasCrashMarker());
    session.endSession();
    REQUIRE_FALSE (session.hasCrashMarker());
}

TEST_CASE ("project session persists the autosave interval")
{
    TempProjectEnvironment env;
    ProjectSession session (env.settings, env.autosave);

    REQUIRE (session.autosaveSeconds() == 30);
    session.setAutosaveSeconds (60);
    REQUIRE (session.autosaveSeconds() == 60);

    ProjectSession reopened (env.settings, env.autosave);
    REQUIRE (reopened.autosaveSeconds() == 60);

    reopened.setAutosaveSeconds (-5);
    REQUIRE (reopened.autosaveSeconds() == 0);
}
