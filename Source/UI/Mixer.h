// SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include <functional>

#include <juce_gui_basics/juce_gui_basics.h>

#include "Audio/MixerModel.h"

namespace prw {

class MixerView : public juce::Component {
public:
    explicit MixerView (MixerModel& model);

    std::function<void()> onChanged;
    std::function<void(int, const juce::String&)> onAddEffect;
    std::function<void(int, const juce::String&)> onToggleEffects;
    std::function<void(int, const juce::String&, int)> onCycleSend;
    std::function<void(int)> onAddAuxEffect;
    std::function<void(int)> onToggleAuxEffects;
    std::function<void(int, const juce::String&)> onSelectEffects;
    std::function<void(int)> onSelectAuxEffects;
    std::function<bool (const juce::String& group)> isGroupCollapsed;
    std::function<void (const juce::String& group)> onToggleGroup;

    void paint (juce::Graphics& g) override;
    void paintOverChildren (juce::Graphics& g) override;
    void mouseDown (const juce::MouseEvent& event) override;
    void mouseDrag (const juce::MouseEvent& event) override;
    void mouseUp (const juce::MouseEvent& event) override;

private:
    void applyVolume (juce::Point<int> position, const juce::Rectangle<int>& faderArea);
    void applyPan (juce::Point<int> position, const juce::Rectangle<int>& panArea);
    void applyMasterVolume (juce::Point<int> position, const juce::Rectangle<int>& faderArea);
    void applyAuxVolume (int auxIndex, juce::Point<int> position, const juce::Rectangle<int>& faderArea);
    void applyAuxPan (int auxIndex, juce::Point<int> position, const juce::Rectangle<int>& panArea);

    MixerModel& model_;
    int activeIndex_ = -1;
    juce::String activeId_;
    bool draggingVolume_ = false;
    bool draggingPan_ = false;
    bool draggingMaster_ = false;
    bool draggingAux_ = false;
    bool draggingAuxPan_ = false;
    int activeAuxIndex_ = -1;
    int sendIndex_ = 0;
};

} // namespace prw
