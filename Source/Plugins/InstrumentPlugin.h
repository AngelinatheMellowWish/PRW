// SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include <atomic>
#include <memory>

#include <tracktion_engine/tracktion_engine.h>

#include "Sound/InstrumentSource.h"

namespace prw {

class InstrumentPlugin final : public tracktion::engine::Plugin {
public:
    explicit InstrumentPlugin (tracktion::engine::PluginCreationInfo info);

    static const char* xmlTypeName;
    static const char* getPluginName() { return "PRW Instrument"; }
    static juce::ValueTree create (const juce::String& sourceType, const juce::String& path,
                                   int bank = 0, int preset = 0);

    juce::String getName() const override;
    juce::String getPluginType() override;
    juce::String getSelectableDescription() override;

    bool takesMidiInput() override { return true; }
    bool takesAudioInput() override { return false; }
    bool producesAudioWhenNoAudioInput() override { return true; }
    bool isSynth() override { return true; }

    void initialise (const tracktion::engine::PluginInitialisationInfo& info) override;
    void deinitialise() override;
    void applyToBuffer (const tracktion::engine::PluginRenderContext& context) override;
    void midiPanic() override;

    bool isLoaded() const { return loaded_; }
    juce::String getLoadError() const { return loadError_; }

    void triggerKeySwitch (int midiNote);

private:
    std::unique_ptr<InstrumentSource> source_;
    bool loaded_ = false;
    juce::String loadError_;
    std::atomic<bool> panicRequested_ { false };
};

} // namespace prw
