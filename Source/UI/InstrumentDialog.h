// SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include <juce_gui_basics/juce_gui_basics.h>

namespace prw {

class AppRuntime;

void showInstrumentDialog (juce::Component* parent, AppRuntime& runtime, int initialTrack = 0);

} // namespace prw
