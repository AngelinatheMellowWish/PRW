// SPDX-License-Identifier: AGPL-3.0-or-later
#include <catch2/catch_session.hpp>
#include <JuceHeader.h>

int prw_add(int a, int b) { return a + b; }

#include <catch2/catch_test_macros.hpp>
TEST_CASE("test harness builds and runs") { REQUIRE(prw_add(2, 2) == 4); }

int main(int argc, char* argv[]) {
    juce::ScopedJuceInitialiser_GUI gui;
    return Catch::Session().run(argc, argv);
}
