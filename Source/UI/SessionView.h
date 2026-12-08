// SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include <functional>

#include <juce_gui_basics/juce_gui_basics.h>

#include "Pattern/ClipLauncher.h"

namespace prw {

class SessionView : public juce::Component {
public:
    explicit SessionView (ClipLauncher& launcher);

    std::function<void()> onLauncherChanged;
    std::function<void()> onBackToArrangement;
    std::function<void (int scene, int track)> onCreateClip;
    std::function<void (int scene, int track)> onClearClip;
    std::function<void (int fromScene, int fromTrack, int toScene, int toTrack)> onMoveClip;
    std::function<juce::String (int trackIndex)> trackLabel;
    std::function<juce::String (int trackIndex)> trackGroup;
    std::function<bool (const juce::String& group)> isGroupCollapsed;
    std::function<void (const juce::String& group)> onToggleGroup;
    std::function<juce::Colour (int trackIndex)> trackColour;
    std::function<double()> transportBeat;

    void paint (juce::Graphics& g) override;
    void paintOverChildren (juce::Graphics& g) override;
    void resized() override;
    void mouseDown (const juce::MouseEvent& event) override;
    void mouseDoubleClick (const juce::MouseEvent& event) override;
    void mouseDrag (const juce::MouseEvent& event) override;
    void mouseUp (const juce::MouseEvent& event) override;
    void mouseMove (const juce::MouseEvent& event) override;
    void mouseExit (const juce::MouseEvent& event) override;

private:
    juce::Rectangle<int> sceneHeaderBounds (int scene) const;
    juce::Rectangle<int> cellBounds (int scene, int track) const;
    void launchScene (int scene);
    juce::String hoverText() const;

    ClipLauncher& launcher_;
    juce::TextButton backButton_ { "< Arrangement" };
    juce::TextButton stopAllButton_ { "Stop All" };
    int hoverScene_ = -1;
    int hoverTrack_ = -1;
    int dragScene_ = -1;
    int dragTrack_ = -1;
    bool draggingClip_ = false;
    LaunchQuantize launchQuantize_ = LaunchQuantize::None;
};

} // namespace prw
