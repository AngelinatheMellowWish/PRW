// SPDX-License-Identifier: AGPL-3.0-or-later
#include <catch2/catch_test_macros.hpp>

#include <juce_gui_basics/juce_gui_basics.h>

#include "Audio/MixerModel.h"
#include "UI/EffectPanel.h"

using namespace prw;

TEST_CASE ("effect panel builds controls from parameters")
{
    juce::ScopedJuceInitialiser_GUI gui;

    MixerModel model;
    REQUIRE (model.addChannel ("drums", "Drums"));
    REQUIRE (model.addEffect ("drums", "eq"));

    EffectPanel panel (model);
    panel.showChannel ("drums");
    panel.setSize (320, 240);

    REQUIRE (panel.getNumParameterControls() == 2);
    REQUIRE (panel.isOpen());
}

TEST_CASE ("effect panel switches between channel and aux targets")
{
    juce::ScopedJuceInitialiser_GUI gui;

    MixerModel model;
    REQUIRE (model.addChannel ("drums", "Drums"));
    REQUIRE (model.addEffect ("drums", "delay"));

    EffectPanel panel (model);
    panel.showChannel ("drums");
    panel.setSize (320, 240);
    REQUIRE (panel.getNumParameterControls() == 3);

    panel.showAuxReturn (0);
    panel.setSize (320, 240);
    REQUIRE (panel.getNumParameterControls() == 3);
    REQUIRE (panel.isOpen());
}
