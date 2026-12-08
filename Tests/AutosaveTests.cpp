// SPDX-License-Identifier: AGPL-3.0-or-later
#include <catch2/catch_test_macros.hpp>

#include <juce_core/juce_core.h>

#include "Core/AutosaveService.h"

using namespace prw;

namespace {

juce::File makeTempDirectory()
{
    auto directory = juce::File::getSpecialLocation (juce::File::tempDirectory)
                         .getChildFile ("prw_autosave_" + juce::Uuid().toString());
    directory.createDirectory();
    return directory;
}

} // namespace

TEST_CASE ("autosave tracks dirty state and clears it after saving")
{
    const auto directory = makeTempDirectory();
    AutosaveService service (directory, 3);

    REQUIRE_FALSE (service.isDirty());

    service.markDirty();
    REQUIRE (service.isDirty());

    juce::String error;
    REQUIRE (service.saveSnapshot (ProjectData{}, error));
    REQUIRE (error.isEmpty());
    REQUIRE_FALSE (service.isDirty());
    REQUIRE (service.snapshots().size() == 1);

    directory.deleteRecursively();
}

TEST_CASE ("autosave keeps only the last N snapshots")
{
    const auto directory = makeTempDirectory();
    AutosaveService service (directory, 3);

    juce::String error;

    for (int i = 0; i < 5; ++i)
        REQUIRE (service.saveSnapshot (ProjectData{}, error));

    REQUIRE (service.snapshots().size() == 3);
    REQUIRE (service.latestSnapshot().existsAsFile());

    directory.deleteRecursively();
}

TEST_CASE ("autosave crash marker reflects an unclean session")
{
    const auto directory = makeTempDirectory();
    AutosaveService service (directory, 3);

    REQUIRE_FALSE (service.hasCrashMarker());

    service.beginSession();
    REQUIRE (service.hasCrashMarker());

    service.endSession();
    REQUIRE_FALSE (service.hasCrashMarker());

    service.beginSession();

    AutosaveService reopened (directory, 3);
    REQUIRE (reopened.hasCrashMarker());

    directory.deleteRecursively();
}
