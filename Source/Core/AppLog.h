// SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include <memory>

#include <juce_core/juce_core.h>

namespace prw {

/** File logger at %APPDATA%/PRW/PRW.log (1 MB rotating). */
class AppLog {
public:
    static void initialise();
    static void shutdown();
    static void write (const juce::String& message);

    static juce::File logFile();

private:
    static std::unique_ptr<juce::FileLogger> logger_;
};

} // namespace prw
