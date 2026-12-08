// SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include <functional>
#include <vector>

#include <juce_gui_basics/juce_gui_basics.h>

#include "UI/StepSequencerModel.h"

namespace prw {

class StepSequencerView : public juce::Component {
public:
    explicit StepSequencerView (StepSequencerModel& model);

    std::function<void()> onChanged;

    /** Colours the top of each active step by its velocity layer (sorted bounds). */
    void setVelocityBoundaries (const std::vector<int>& boundaries);

    void paint (juce::Graphics& g) override;
    void paintOverChildren (juce::Graphics& g) override;
    void mouseDown (const juce::MouseEvent& event) override;

private:
    StepSequencerModel& model_;
    std::vector<int> velocityBoundaries_;
};

} // namespace prw
