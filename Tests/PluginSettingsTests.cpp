// SPDX-License-Identifier: AGPL-3.0-or-later
#include <catch2/catch_test_macros.hpp>

#include <juce_core/juce_core.h>

#include "Plugins/PluginSettings.h"

using namespace prw;

namespace {

juce::File makeTempRoot()
{
    auto root = juce::File::getSpecialLocation (juce::File::tempDirectory)
                    .getChildFile ("prw_vst3_" + juce::Uuid().toString());
    root.createDirectory();
    return root;
}

} // namespace

TEST_CASE ("plugin settings provides standard VST3 folders")
{
    const auto directories = PluginSettings::defaultDirectories();
    REQUIRE_FALSE (directories.empty());

    bool hasShared = false;

    for (const auto& directory : directories)
        if (directory.getFullPathName().containsIgnoreCase ("Common Files")
            && directory.getFullPathName().endsWithIgnoreCase ("VST3"))
            hasShared = true;

    REQUIRE (hasShared);
    REQUIRE (PluginSettings::userVst3Directory().getFullPathName().isNotEmpty());
}

TEST_CASE ("plugin settings saves custom folders and scan flag")
{
    const auto root = makeTempRoot();
    const auto settingsFile = root.getChildFile ("vst3.json");
    const auto custom = root.getChildFile ("MyPlugins");

    {
        PluginSettings settings (settingsFile);
        settings.addDirectory (custom);
        settings.setAutoScanOnStartup (false);

        juce::String error;
        REQUIRE (settings.save (error));
        REQUIRE (error.isEmpty());
    }

    PluginSettings restored (settingsFile);
    REQUIRE_FALSE (restored.autoScanOnStartup());

    bool found = false;

    for (const auto& directory : restored.directories())
        if (directory.getFullPathName().equalsIgnoreCase (custom.getFullPathName()))
            found = true;

    REQUIRE (found);
    root.deleteRecursively();
}

TEST_CASE ("plugin settings installs a vst3 bundle")
{
    const auto root = makeTempRoot();
    const auto source = root.getChildFile ("Demo.vst3");
    const auto contents = source.getChildFile ("Contents");
    contents.createDirectory();
    REQUIRE (contents.getChildFile ("moduleinfo.json").replaceWithText ("{}"));

    const auto destination = root.getChildFile ("VST3");
    PluginSettings settings (root.getChildFile ("vst3.json"));

    juce::File installed;
    juce::String error;
    REQUIRE (settings.installBundle (source, destination, installed, error));
    REQUIRE (error.isEmpty());
    REQUIRE (installed.isDirectory());
    REQUIRE (installed.getChildFile ("Contents").getChildFile ("moduleinfo.json").existsAsFile());

    REQUIRE_FALSE (settings.installBundle (root.getChildFile ("Missing.vst3"),
                                           destination, installed, error));
    REQUIRE (error.isNotEmpty());

    root.deleteRecursively();
}
