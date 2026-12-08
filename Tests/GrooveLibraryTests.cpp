// SPDX-License-Identifier: AGPL-3.0-or-later
#include <catch2/catch_test_macros.hpp>

#include <juce_core/juce_core.h>

#include "Pattern/GrooveLibrary.h"

using namespace prw;

namespace {

juce::File makeTempDir()
{
    auto directory = juce::File::getSpecialLocation (juce::File::tempDirectory)
                         .getChildFile ("prw_groove_library_test_"
                                        + juce::String (juce::Time::currentTimeMillis())
                                        + "_" + juce::Uuid().toString());

    directory.deleteRecursively();
    directory.createDirectory();
    return directory;
}

GroovePreset makePreset (const juce::String& name, const juce::String& tag)
{
    GroovePreset preset;
    preset.name = name;

    if (tag.isNotEmpty())
        preset.tags.add (tag);

    Pattern pattern (1, 480, 4);
    pattern.addNote (0, LogicalDrum::Kick, 0.8f);
    preset.rhythm.setPattern (0, pattern);
    return preset;
}

} // namespace

TEST_CASE ("groove library saves and loads presets")
{
    const auto directory = makeTempDir();
    GrooveLibrary library (directory);

    juce::String error;
    REQUIRE (library.save (makePreset ("Test-Groove", "funk"), error));

    const auto loaded = library.load ("Test-Groove", error);
    REQUIRE (loaded.has_value());
    REQUIRE (loaded->name == "Test-Groove");
    REQUIRE (loaded->tags.contains ("funk"));
    REQUIRE (loaded->rhythm.getPattern (0).notes().size() == 1);

    directory.deleteRecursively();
}

TEST_CASE ("groove library filters presets by tag")
{
    const auto directory = makeTempDir();
    GrooveLibrary library (directory);

    juce::String error;
    REQUIRE (library.save (makePreset ("Funk-One", "funk"), error));
    REQUIRE (library.save (makePreset ("Rock-One", "rock"), error));

    const auto tagged = library.listByTag ("funk");
    REQUIRE (tagged.size() == 1);
    REQUIRE (tagged[0].name == "Funk-One");

    REQUIRE (library.list().size() == 2);

    directory.deleteRecursively();
}

TEST_CASE ("groove library rejects duplicate names")
{
    const auto directory = makeTempDir();
    GrooveLibrary library (directory);

    juce::String error;
    REQUIRE (library.save (makePreset ("Duplicate", "funk"), error));

    error.clear();
    REQUIRE_FALSE (library.save (makePreset ("Duplicate", "rock"), error));
    REQUIRE (error.isNotEmpty());

    REQUIRE (library.list().size() == 1);

    directory.deleteRecursively();
}

TEST_CASE ("groove library ignores corrupt files")
{
    const auto directory = makeTempDir();
    GrooveLibrary library (directory);

    juce::File badFile = directory.getChildFile ("bad.json");
    REQUIRE (badFile.replaceWithText ("this is not valid json {"));

    juce::String error;
    REQUIRE_FALSE (library.load ("bad", error).has_value());
    REQUIRE (error.isNotEmpty());
    REQUIRE (library.list().empty());

    directory.deleteRecursively();
}

TEST_CASE ("groove library exports and imports a preset")
{
    const auto directory = makeTempDir();
    GrooveLibrary library (directory);

    const auto preset = makePreset ("Exported", "latin");
    const auto jsonFile = directory.getChildFile ("exported-groove.json");

    juce::String error;
    REQUIRE (library.exportPreset (preset, jsonFile, error));
    REQUIRE (jsonFile.existsAsFile());

    const auto imported = library.importPreset (jsonFile, error);
    REQUIRE (imported.has_value());
    REQUIRE (imported->name == "Exported");
    REQUIRE (imported->tags.contains ("latin"));
    REQUIRE (imported->rhythm.getPattern (0).notes().size() == 1);

    const auto missing = library.importPreset (directory.getChildFile ("missing.json"), error);
    REQUIRE_FALSE (missing.has_value());
    REQUIRE (error.isNotEmpty());

    directory.deleteRecursively();
}

TEST_CASE ("groove library rejects colliding legal file names")
{
    const auto directory = makeTempDir();
    GrooveLibrary library (directory);

    juce::String error;
    REQUIRE (library.save (makePreset ("A?B", "first"), error));

    error.clear();
    REQUIRE_FALSE (library.save (makePreset ("A*B", "second"), error));
    REQUIRE (error.containsIgnoreCase ("file name"));

    REQUIRE (library.load ("A?B", error).has_value());

    error.clear();
    REQUIRE_FALSE (library.load ("A*B", error).has_value());
    REQUIRE (error.containsIgnoreCase ("does not match"));

    REQUIRE (library.list().size() == 1);

    directory.deleteRecursively();
}

TEST_CASE ("groove library default directory lives under PRW")
{
    const auto directory = GrooveLibrary::defaultDirectory();
    REQUIRE (directory.getFileName() == "Grooves");
    REQUIRE (directory.getParentDirectory().getFileName() == "PRW");
}
