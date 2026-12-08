// SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include <atomic>
#include <functional>

#include <tracktion_engine/tracktion_engine.h>

namespace prw {

class ProgramChangePlugin final : public tracktion::engine::Plugin,
                                  private juce::AsyncUpdater {
public:
    explicit ProgramChangePlugin (tracktion::engine::PluginCreationInfo info);
    ~ProgramChangePlugin() override;

    static const char* xmlTypeName;
    static juce::ValueTree create (int trackIndex);

    static std::function<void (int trackIndex, int program)> onProgramChange;

    juce::String getName() const override;
    juce::String getPluginType() override;
    juce::String getSelectableDescription() override;

    bool takesMidiInput() override { return true; }
    bool takesAudioInput() override { return true; }
    bool producesAudioWhenNoAudioInput() override { return false; }
    bool isSynth() override { return false; }

    void applyToBuffer (const tracktion::engine::PluginRenderContext& context) override;

private:
    void handleAsyncUpdate() override;

    int trackIndex_ = 0;
    std::atomic<int> pendingProgram_ { -1 };
};

} // namespace prw
