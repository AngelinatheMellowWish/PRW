// SPDX-License-Identifier: AGPL-3.0-or-later
#include <catch2/catch_test_macros.hpp>

#include "Persistence/ProjectHistory.h"

using namespace prw;

namespace {

ProjectData namedProject (const juce::String& name)
{
    ProjectData project;
    project.name = name;
    project.arrangement.addTrack ("drums", "Drums");
    return project;
}

} // namespace

TEST_CASE ("project history undoes and redoes snapshots")
{
    ProjectHistory history (10);
    REQUIRE (history.size() == 0);
    REQUIRE_FALSE (history.canUndo());
    REQUIRE_FALSE (history.canRedo());

    REQUIRE (history.commit (namedProject ("A")));
    REQUIRE (history.commit (namedProject ("B")));
    REQUIRE (history.commit (namedProject ("C")));
    REQUIRE (history.size() == 3);

    ProjectData project;
    REQUIRE (history.undo (project));
    REQUIRE (project.name == "B");
    REQUIRE (history.undo (project));
    REQUIRE (project.name == "A");
    REQUIRE_FALSE (history.undo (project));

    REQUIRE (history.redo (project));
    REQUIRE (project.name == "B");
    REQUIRE (history.redo (project));
    REQUIRE (project.name == "C");
    REQUIRE_FALSE (history.redo (project));
}

TEST_CASE ("project history drops redo states after a new commit")
{
    ProjectHistory history (10);
    history.commit (namedProject ("A"));
    history.commit (namedProject ("B"));

    ProjectData project;
    REQUIRE (history.undo (project));
    REQUIRE (project.name == "A");

    REQUIRE (history.commit (namedProject ("C")));
    REQUIRE_FALSE (history.canRedo());

    REQUIRE (history.undo (project));
    REQUIRE (project.name == "A");
}

TEST_CASE ("project history ignores duplicate states and trims history")
{
    ProjectHistory history (3);
    REQUIRE (history.commit (namedProject ("A")));
    REQUIRE_FALSE (history.commit (namedProject ("A")));
    REQUIRE (history.size() == 1);

    REQUIRE (history.commit (namedProject ("B")));
    REQUIRE (history.commit (namedProject ("C")));
    REQUIRE (history.commit (namedProject ("D")));
    REQUIRE (history.size() == 3);

    ProjectData project;
    REQUIRE (history.undo (project));
    REQUIRE (project.name == "C");
    REQUIRE (history.undo (project));
    REQUIRE (project.name == "B");
    REQUIRE_FALSE (history.undo (project));
}

TEST_CASE ("project history resets cleanly")
{
    ProjectHistory history (5);
    history.commit (namedProject ("A"));
    history.commit (namedProject ("B"));
    history.reset();

    REQUIRE (history.size() == 0);
    REQUIRE_FALSE (history.canUndo());
    REQUIRE_FALSE (history.canRedo());
}
