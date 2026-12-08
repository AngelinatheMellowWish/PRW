// SPDX-License-Identifier: AGPL-3.0-or-later
#include <memory>

#include <juce_gui_basics/juce_gui_basics.h>

#include "Core/AppLog.h"
#include "UI/MainWindow.h"

class PRWApplication final : public juce::JUCEApplication {
public:
    const juce::String getApplicationName() override { return "PRW"; }
    const juce::String getApplicationVersion() override { return "0.3.1"; }
    bool moreThanOneInstanceAllowed() override { return true; }

    void initialise (const juce::String&) override
    {
        prw::AppLog::initialise();
        window_ = std::make_unique<prw::MainWindow> ("PRW");
    }

    void shutdown() override
    {
        window_.reset();
        prw::AppLog::shutdown();
    }

    void systemRequestedQuit() override
    {
        quit();
    }

private:
    std::unique_ptr<prw::MainWindow> window_;
};

START_JUCE_APPLICATION (PRWApplication)
