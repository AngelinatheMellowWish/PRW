// SPDX-License-Identifier: AGPL-3.0-or-later
#include "Core/AppLog.h"

namespace prw {

std::unique_ptr<juce::FileLogger> AppLog::logger_;

juce::File AppLog::logFile()
{
    return juce::File::getSpecialLocation (juce::File::userApplicationDataDirectory)
        .getChildFile ("PRW").getChildFile ("PRW.log");
}

void AppLog::initialise()
{
    if (logger_ != nullptr)
        return;

    const auto file = logFile();
    const auto parent = file.getParentDirectory();

    if (! parent.isDirectory())
        parent.createDirectory();

    logger_ = std::make_unique<juce::FileLogger> (file, "PRW log", 1024 * 1024);
    juce::Logger::setCurrentLogger (logger_.get());
    write ("=== PRW started ===");
}

void AppLog::shutdown()
{
    write ("=== PRW stopped ===");
    juce::Logger::setCurrentLogger (nullptr);
    logger_.reset();
}

void AppLog::write (const juce::String& message)
{
    if (logger_ != nullptr)
        logger_->writeToLog (message);
}

} // namespace prw
