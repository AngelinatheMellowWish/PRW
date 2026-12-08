// SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

namespace prw {

enum class MainView {
    Arrangement,
    Session
};

/** Headless state for switching between the Arrangement and Session views. */
class DualViewState {
public:
    MainView current() const { return current_; }
    void setView (MainView view) { current_ = view; }
    void toggle() { current_ = current_ == MainView::Arrangement ? MainView::Session
                                                                : MainView::Arrangement; }
    bool isArrangement() const { return current_ == MainView::Arrangement; }
    bool isSession() const { return current_ == MainView::Session; }

private:
    MainView current_ = MainView::Arrangement;
};

} // namespace prw
