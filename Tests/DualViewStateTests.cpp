// SPDX-License-Identifier: AGPL-3.0-or-later
#include <catch2/catch_test_macros.hpp>

#include "UI/DualViewState.h"
#include "UI/Theme.h"

using namespace prw;

TEST_CASE ("dual view state defaults to arrangement and toggles")
{
    DualViewState state;

    REQUIRE (state.isArrangement());
    REQUIRE_FALSE (state.isSession());

    state.setView (MainView::Session);
    REQUIRE (state.isSession());

    state.toggle();
    REQUIRE (state.isArrangement());

    state.toggle();
    REQUIRE (state.isSession());
}

TEST_CASE ("theme palette is opaque and distinct")
{
    REQUIRE (Theme::background().getAlpha() == 255);
    REQUIRE (Theme::panel().getAlpha() == 255);
    REQUIRE (Theme::accent().getAlpha() == 255);

    REQUIRE (Theme::background() != Theme::accent());
    REQUIRE (Theme::panel() != Theme::background());
    REQUIRE (Theme::text() != Theme::background());
}
