// SPDX-License-Identifier: AGPL-3.0-or-later
#include "Plugins/PluginHost.h"

namespace prw {

tracktion::engine::Plugin::Ptr PluginHost::createExternal (tracktion::engine::Edit& edit,
                                                           const juce::PluginDescription& description,
                                                           juce::String& error)
{
    error.clear();

    if (description.name.trim().isEmpty() || description.fileOrIdentifier.trim().isEmpty())
    {
        error = "Invalid plugin description";
        return {};
    }

    auto plugin = edit.getPluginCache().createNewPlugin (tracktion::engine::ExternalPlugin::xmlTypeName,
                                                         description);

    if (plugin == nullptr)
    {
        error = "Failed to create plugin: " + description.name;
        return {};
    }

    if (plugin->isMissing())
    {
        error = "Plugin not found: " + description.fileOrIdentifier;
        return {};
    }

    return plugin;
}

} // namespace prw
