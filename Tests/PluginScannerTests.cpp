// SPDX-License-Identifier: AGPL-3.0-or-later
#include <catch2/catch_test_macros.hpp>

#include <juce_core/juce_core.h>

#include "Plugins/PluginManager.h"
#include "Plugins/PluginScanner.h"

using namespace prw;

namespace {

PluginSlot makeSlot (const juce::String& id)
{
    PluginSlot slot;
    slot.id = id;
    slot.name = "Plugin " + id;
    slot.manufacturer = "PRW";
    slot.fileOrIdentifier = "C:/plugins/" + id + ".vst3";
    slot.format = "VST3";
    return slot;
}

} // namespace

TEST_CASE ("plugin manager tracks plugin slots")
{
    PluginManager manager;
    juce::String error;

    REQUIRE (manager.addPlugin (makeSlot ("a"), error));
    REQUIRE (manager.size() == 1);
    REQUIRE (manager.findPlugin ("a") != nullptr);
    REQUIRE_FALSE (manager.findPlugin ("missing") != nullptr);

    REQUIRE_FALSE (manager.addPlugin (makeSlot ("a"), error));
    REQUIRE (error.isNotEmpty());

    REQUIRE (manager.removePlugin ("a"));
    REQUIRE (manager.size() == 0);
    REQUIRE_FALSE (manager.removePlugin ("a"));
}

TEST_CASE ("plugin manager toggles bypass")
{
    PluginManager manager;
    juce::String error;
    REQUIRE (manager.addPlugin (makeSlot ("a"), error));

    REQUIRE (manager.setBypass ("a", true));
    REQUIRE (manager.findPlugin ("a")->bypassed);

    REQUIRE (manager.setBypass ("a", false));
    REQUIRE_FALSE (manager.findPlugin ("a")->bypassed);

    REQUIRE_FALSE (manager.setBypass ("missing", true));
}

TEST_CASE ("plugin manager persists crash blacklist")
{
    PluginManager manager;
    juce::String error;
    REQUIRE (manager.addPlugin (makeSlot ("a"), error));
    REQUIRE (manager.addPlugin (makeSlot ("b"), error));

    REQUIRE (manager.setBypass ("a", true));
    REQUIRE (manager.markCrashed ("b"));
    REQUIRE (manager.findPlugin ("b")->blacklisted);

    const auto restored = PluginManager::fromJson (manager.toJson());

    REQUIRE (restored.size() == 2);
    REQUIRE (restored.findPlugin ("a") != nullptr);
    REQUIRE (restored.findPlugin ("a")->bypassed);
    REQUIRE (restored.findPlugin ("b") != nullptr);
    REQUIRE (restored.findPlugin ("b")->blacklisted);
}

TEST_CASE ("plugin scanner returns nothing for an empty folder")
{
    const auto directory = juce::File::getSpecialLocation (juce::File::tempDirectory)
                               .getChildFile ("prw_empty_plugins_" + juce::Uuid().toString());
    REQUIRE (directory.createDirectory());

    const auto found = PluginScanner::scanDirectory (directory);
    REQUIRE (found.empty());

    directory.deleteRecursively();
}

TEST_CASE ("plugin scanner caches and clears directory scans")
{
    const auto directory = juce::File::getSpecialLocation (juce::File::tempDirectory)
                               .getChildFile ("prw_cached_plugins_" + juce::Uuid().toString());
    REQUIRE (directory.createDirectory());

    const std::vector<juce::File> directories { directory };

    PluginScanner::clearCache();
    REQUIRE (PluginScanner::scanDirectoriesCached (directories).empty());
    REQUIRE (PluginScanner::scanDirectoriesCached (directories).empty());

    PluginScanner::clearCache();
    REQUIRE (PluginScanner::scanDirectoriesCached (directories).empty());

    directory.deleteRecursively();
}

TEST_CASE ("plugin scanner reports progress and uses the cache")
{
    const auto directory = juce::File::getSpecialLocation (juce::File::tempDirectory)
                               .getChildFile ("prw_progress_plugins_" + juce::Uuid().toString());
    REQUIRE (directory.createDirectory());

    const std::vector<juce::File> directories { directory };
    std::vector<double> progress;
    juce::StringArray messages;

    PluginScanner::clearCache();
    const auto first = PluginScanner::scanDirectoriesCached (
        directories, [&progress, &messages] (double value, const juce::String& message)
        {
            progress.push_back (value);
            messages.add (message);
            return true;
        });

    REQUIRE (first.empty());
    REQUIRE_FALSE (progress.empty());
    REQUIRE (progress.back() == 1.0);
    REQUIRE (PluginScanner::isCacheValid (directories));

    progress.clear();
    messages.clear();
    PluginScanner::scanDirectoriesCached (
        directories, [&progress, &messages] (double value, const juce::String& message)
        {
            progress.push_back (value);
            messages.add (message);
            return true;
        });

    REQUIRE (messages.joinIntoString (",").containsIgnoreCase ("cached"));

    directory.deleteRecursively();
}

TEST_CASE ("plugin scanner does not cache a cancelled scan")
{
    const auto directory = juce::File::getSpecialLocation (juce::File::tempDirectory)
                               .getChildFile ("prw_cancel_plugins_" + juce::Uuid().toString());
    REQUIRE (directory.createDirectory());

    const auto bundle = directory.getChildFile ("Broken.vst3");
    REQUIRE (bundle.replaceWithText ("not a real plugin"));

    const std::vector<juce::File> directories { directory };
    int calls = 0;

    PluginScanner::clearCache();
    const auto found = PluginScanner::scanDirectoriesCached (
        directories, [&calls] (double, const juce::String&)
        {
            ++calls;
            return false;
        });

    REQUIRE (found.empty());
    REQUIRE (calls >= 1);
    REQUIRE_FALSE (PluginScanner::isCacheValid (directories));

    bundle.deleteFile();
    directory.deleteRecursively();
}

TEST_CASE ("plugin scanner runs the scan host for non-empty folders")
{
    const auto directory = juce::File::getSpecialLocation (juce::File::tempDirectory)
                               .getChildFile ("prw_host_plugins_" + juce::Uuid().toString());
    REQUIRE (directory.createDirectory());

    const auto bundle = directory.getChildFile ("Broken.vst3");
    REQUIRE (bundle.createDirectory());

    const std::vector<juce::File> directories { directory };
    juce::StringArray messages;

    PluginScanner::clearCache();
    const auto found = PluginScanner::scanDirectoriesCached (
        directories, [&messages] (double, const juce::String& message)
        {
            messages.add (message);
            return true;
        });

    REQUIRE (found.empty());

    if (! messages.joinIntoString (",").contains ("Preparing VST3 scan"))
        WARN ("Scan host executable unavailable; in-process fallback used");
    else
        REQUIRE (PluginScanner::isCacheValid (directories));

    bundle.deleteRecursively();
    directory.deleteRecursively();
}

TEST_CASE ("plugin scanner default locations does not crash")
{
    const auto found = PluginScanner::scanDefaultLocations();

    INFO ("found " << found.size() << " plugins");

    if (found.empty())
        WARN ("No VST3 plugins installed; scanner smoke test only");
}
