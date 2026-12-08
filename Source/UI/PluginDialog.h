// SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include <functional>

#include <juce_gui_basics/juce_gui_basics.h>

namespace prw {

class AppRuntime;

void showPluginLoadDialog (juce::Component* parent, AppRuntime& runtime,
                           std::function<void()> onChanged = {});
void showPluginManagerDialog (juce::Component* parent, AppRuntime& runtime,
                              std::function<void()> onChanged = {});

} // namespace prw
