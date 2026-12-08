// SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include <tracktion_engine/tracktion_engine.h>

namespace prw {

class PluginHost {
public:
    static tracktion::engine::Plugin::Ptr createExternal (tracktion::engine::Edit& edit,
                                                          const juce::PluginDescription& description,
                                                          juce::String& error);
};

} // namespace prw
