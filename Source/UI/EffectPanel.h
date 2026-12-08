// SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include <functional>

#include <juce_gui_basics/juce_gui_basics.h>

#include "Audio/MixerModel.h"

namespace prw {

class EffectPanel final : public juce::Component {
public:
    explicit EffectPanel (MixerModel& model);

    std::function<void()> onChanged;
    std::function<void()> onClosed;
    std::function<void (int effectIndex, const juce::String& paramId, float value,
                        float minValue, float maxValue)> onParameterChanged;

    void showChannel (const juce::String& channelId);
    void showAuxReturn (int index);
    void showMaster();
    void close();
    bool isOpen() const { return open_; }
    bool isShowingMaster() const { return showingMaster_; }
    bool isShowingAux() const { return showingAux_; }
    int currentAuxIndex() const { return auxIndex_; }
    const juce::String& currentChannelId() const { return channelId_; }
    int getNumParameterControls() const;

    void paint (juce::Graphics& g) override;
    void resized() override;
    void mouseDown (const juce::MouseEvent& event) override;
    void mouseUp (const juce::MouseEvent& event) override;

private:
    const std::vector<EffectSetting>* effectsPtr() const;
    EffectSetting* effectAt (int index);
    void rebuildControls();
    void rebuildParameterControls();
    void selectEffect (int index);
    void addEffect();
    void applyEffectPreset (int presetIndex);
    void moveSelected (int delta);
    void removeSelected();
    void setParameterValue (int effectIndex, const juce::String& paramId, float value);

    MixerModel& model_;
    bool open_ = false;
    bool showingAux_ = false;
    bool showingMaster_ = false;
    juce::String channelId_;
    int auxIndex_ = -1;
    int selectedEffect_ = 0;
    int dragEffectIndex_ = -1;

    juce::TextButton closeButton_ { "Close" };
    juce::TextButton bypassButton_ { "Bypass" };
    juce::ComboBox presetBox_;
    juce::ComboBox kindBox_;
    juce::TextButton addButton_ { "+ Add" };
    juce::TextButton moveUpButton_ { "Up" };
    juce::TextButton moveDownButton_ { "Down" };
    juce::TextButton removeButton_ { "Remove" };
    juce::OwnedArray<juce::TextButton> effectButtons_;
    juce::OwnedArray<juce::Label> labels_;
    juce::OwnedArray<juce::Component> controls_;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (EffectPanel)
};

} // namespace prw
