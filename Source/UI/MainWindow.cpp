// SPDX-License-Identifier: AGPL-3.0-or-later
#include "UI/MainWindow.h"

#include "Core/AppLog.h"
#include "UI/AppRuntime.h"
#include "UI/MainComponent.h"
#include "UI/Theme.h"

namespace prw {

MainWindow::MainWindow (const juce::String& name)
    : juce::DocumentWindow (name, Theme::background(), juce::DocumentWindow::allButtons)
{
    runtime_ = std::make_unique<AppRuntime>();
    AppLog::write ("Audio: " + runtime_->status());
    AppLog::write ("Soundfont: " + runtime_->soundFontPath());
    AppLog::write ("Catalog: " + runtime_->catalogFile().getFullPathName());

    setUsingNativeTitleBar (true);
    setContentOwned (new MainComponent (runtime_.get()), true);
    setResizable (true, false);
    centreWithSize (getWidth(), getHeight());
    setVisible (true);

    if (auto* content = getContentComponent())
        content->grabKeyboardFocus();
}

MainWindow::~MainWindow() = default;

void MainWindow::closeButtonPressed()
{
    if (auto* content = dynamic_cast<MainComponent*> (getContentComponent()))
        if (! content->canClose())
            return;

    juce::JUCEApplication::getInstance()->systemRequestedQuit();
}

} // namespace prw
