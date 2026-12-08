// SPDX-License-Identifier: AGPL-3.0-or-later
#include <catch2/catch_test_macros.hpp>

#include <juce_core/juce_core.h>

#include "Plugins/PluginBlacklist.h"

using namespace prw;

namespace {

juce::File makeTempRoot()
{
    auto root = juce::File::getSpecialLocation (juce::File::tempDirectory)
                    .getChildFile ("prw_blacklist_" + juce::Uuid().toString());
    root.createDirectory();
    return root;
}

} // namespace

TEST_CASE ("plugin blacklist persists entries and matches bundles")
{
    const auto root = makeTempRoot();
    const auto file = root.getChildFile ("vst3-blacklist.json");
    const auto pending = root.getChildFile ("vst3-loading.json");

    PluginBlacklist blacklist (file, pending);
    REQUIRE_FALSE (blacklist.isBlacklisted ("C:/VST3/Foo.vst3"));
    REQUIRE (blacklist.add ("C:/VST3/Foo.vst3", "crash during load"));

    REQUIRE (blacklist.isBlacklisted ("C:/VST3/Foo.vst3"));
    REQUIRE (blacklist.isBlacklisted ("C:\\VST3\\Foo.vst3"));
    REQUIRE (blacklist.isBlacklisted (
        "C:/VST3/Foo.vst3/Contents/x86_64-win/Foo.vst3"));
    REQUIRE_FALSE (blacklist.isBlacklisted ("C:/VST3/Bar.vst3"));

    PluginBlacklist reloaded (file, pending);
    REQUIRE (reloaded.entries().size() == 1);
    REQUIRE (reloaded.isBlacklisted ("C:/VST3/Foo.vst3"));

    blacklist.clear();
    REQUIRE (blacklist.entries().isEmpty());

    root.deleteRecursively();
}

TEST_CASE ("plugin blacklist promotes a pending load marker")
{
    const auto root = makeTempRoot();
    const auto file = root.getChildFile ("vst3-blacklist.json");
    const auto pending = root.getChildFile ("vst3-loading.json");

    PluginBlacklist blacklist (file, pending);
    REQUIRE_FALSE (blacklist.hasPending());
    REQUIRE_FALSE (blacklist.promotePending());

    blacklist.beginPending ("C:/VST3/Crash.vst3");
    REQUIRE (blacklist.hasPending());
    REQUIRE (blacklist.promotePending());
    REQUIRE (blacklist.isBlacklisted ("C:/VST3/Crash.vst3"));
    REQUIRE_FALSE (blacklist.hasPending());
    REQUIRE_FALSE (blacklist.promotePending());

    blacklist.beginPending ("C:/VST3/Cancelled.vst3");
    blacklist.endPending();
    REQUIRE_FALSE (blacklist.hasPending());
    REQUIRE_FALSE (blacklist.isBlacklisted ("C:/VST3/Cancelled.vst3"));

    root.deleteRecursively();
}

TEST_CASE ("plugin blacklist path matching is separator-safe")
{
    REQUIRE (PluginBlacklist::matches ("C:/VST3/Foo.vst3",
                                       "C:/VST3/Foo.vst3/Contents/x64/Foo.vst3"));
    REQUIRE (PluginBlacklist::matches ("C:/VST3/Foo.vst3/Contents/x64/Foo.vst3",
                                       "C:/VST3/Foo.vst3"));
    REQUIRE_FALSE (PluginBlacklist::matches ("C:/VST3/Foo.vst3", "C:/VST3/Foo2.vst3"));
    REQUIRE_FALSE (PluginBlacklist::matches ("", "C:/VST3/Foo.vst3"));
    REQUIRE_FALSE (PluginBlacklist::matchesAny (juce::StringArray{}, "C:/VST3/Foo.vst3"));
}
