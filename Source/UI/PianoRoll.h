// SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include <functional>
#include <vector>

#include <juce_gui_basics/juce_gui_basics.h>

#include "UI/PianoRollModel.h"

namespace prw {

class PianoRollView : public juce::Component {
public:
    explicit PianoRollView (PianoRollModel& model);

    std::function<void()> onChanged;

    /** Displays velocity-layer guides in the velocity lane (sorted upper bounds). */
    void setVelocityBoundaries (const std::vector<int>& boundaries);

    void paint (juce::Graphics& g) override;
    void paintOverChildren (juce::Graphics& g) override;
    void mouseDown (const juce::MouseEvent& event) override;
    void mouseDrag (const juce::MouseEvent& event) override;
    void mouseUp (const juce::MouseEvent& event) override;
    void mouseWheelMove (const juce::MouseEvent& event,
                         const juce::MouseWheelDetails& wheel) override;

private:
    double rowHeight() const;
    int velocityLaneTop() const;

    PianoRollModel& model_;
    double pixelsPerBeat_ = 60.0;
    int dragNoteId_ = -1;
    bool dragMoved_ = false;
    int dragStartX_ = 0;
    int dragStartY_ = 0;
    int originalPitch_ = 60;
    double originalStart_ = 0.0;
    int resizeNoteId_ = -1;
    double originalLength_ = 0.0;
    int velocityNoteId_ = -1;
    std::vector<int> velocityBoundaries_;
};

} // namespace prw
