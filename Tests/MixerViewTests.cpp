// SPDX-License-Identifier: AGPL-3.0-or-later
#include <catch2/catch_test_macros.hpp>

#include <juce_gui_basics/juce_gui_basics.h>

#include "Audio/MixerModel.h"
#include "UI/Mixer.h"

using namespace prw;

TEST_CASE ("mixer view can be constructed and sized")
{
    juce::ScopedJuceInitialiser_GUI gui;

    MixerModel model;
    REQUIRE (model.addChannel ("drums", "Drums"));
    REQUIRE (model.addChannel ("bass", "Bass"));
    model.setPeak ("drums", 0.5f, 0.6f);

    MixerView view (model);
    view.setSize (400, 300);

    REQUIRE (view.getWidth() == 400);
    REQUIRE (view.getHeight() == 300);
    REQUIRE (model.channels().size() == 2);
}
