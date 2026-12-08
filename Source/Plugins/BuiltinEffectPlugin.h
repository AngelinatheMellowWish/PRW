// SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include <memory>

#include <tracktion_engine/tracktion_engine.h>

#include "Audio/Effects/BuiltinEffects.h"

namespace prw {

class BuiltinEffectPlugin final : public tracktion::engine::Plugin {
public:
    explicit BuiltinEffectPlugin (tracktion::engine::PluginCreationInfo info);

    static const char* xmlTypeName;
    static const char* getPluginName() { return "PRW Built-in Effect"; }
    static juce::ValueTree create (const juce::String& effectKind);
    static juce::ValueTree create (const EffectSetting& setting);

    juce::String getName() const override;
    juce::String getPluginType() override;
    juce::String getSelectableDescription() override;

    void initialise (const tracktion::engine::PluginInitialisationInfo& info) override;
    void deinitialise() override;
    void applyToBuffer (const tracktion::engine::PluginRenderContext& context) override;

    void setBypass (bool bypass);
    bool isBypass() const;

    juce::String getEffectKind() const
    {
        return state.getProperty ("prwEffectKind", "eq").toString().toLowerCase();
    }

    juce::Array<EffectParameter> getParameters() const;
    float getParameterValue (const juce::String& id) const;
    bool setParameterValue (const juce::String& id, float value);

    static std::unique_ptr<AudioEffect> createEffect (const juce::String& effectKind);

private:
    std::unique_ptr<AudioEffect> effect_;
};

} // namespace prw
