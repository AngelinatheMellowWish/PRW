// SPDX-License-Identifier: AGPL-3.0-or-later
#include <catch2/catch_test_macros.hpp>

#include <tracktion_engine/tracktion_engine.h>

#include "Core/EngineContext.h"
#include "Plugins/PluginHost.h"
#include "Plugins/PluginScanner.h"

using namespace prw;

TEST_CASE ("plugin host rejects an invalid description")
{
    EngineContext context;
    auto edit = context.createEdit ("host");
    REQUIRE (edit != nullptr);

    juce::PluginDescription description;
    juce::String error;

    REQUIRE (PluginHost::createExternal (*edit, description, error) == nullptr);
    REQUIRE (error.isNotEmpty());
}

TEST_CASE ("plugin host hosts an installed plugin when available")
{
    const auto found = PluginScanner::scanDefaultLocations();

    if (found.empty())
    {
        WARN ("No VST3 plugins installed; skipping external host test");
        return;
    }

    EngineContext context;
    auto edit = context.createEdit ("host");
    REQUIRE (edit != nullptr);

    juce::String error;
    auto plugin = PluginHost::createExternal (*edit, found.front(), error);

    INFO ("plugin = " << found.front().name << ", error = " << error);
    REQUIRE ((plugin != nullptr) == error.isEmpty());
}
