// SPDX-License-Identifier: AGPL-3.0-or-later
#include "Plugins/BuiltinEffectPlugin.h"

namespace prw {

const char* BuiltinEffectPlugin::xmlTypeName = "prwBuiltinEffect";

std::unique_ptr<AudioEffect> BuiltinEffectPlugin::createEffect (const juce::String& effectKind)
{
    return createBuiltinEffect (effectKind);
}

juce::ValueTree BuiltinEffectPlugin::create (const juce::String& effectKind)
{
    juce::ValueTree state (tracktion::engine::IDs::PLUGIN);
    state.setProperty (tracktion::engine::IDs::type, xmlTypeName, nullptr);
    state.setProperty ("prwEffectKind", effectKind.trim().toLowerCase(), nullptr);
    return state;
}

juce::ValueTree BuiltinEffectPlugin::create (const EffectSetting& setting)
{
    auto state = create (setting.kind);

    for (int i = 0; i < setting.params.size(); ++i)
        state.setProperty (setting.params.getName (i),
                           setting.params.getValueAt (i), nullptr);

    return state;
}

BuiltinEffectPlugin::BuiltinEffectPlugin (tracktion::engine::PluginCreationInfo info)
    : tracktion::engine::Plugin (info)
{
    effect_ = createEffect (info.state.getProperty ("prwEffectKind", "eq").toString());

    if (effect_ == nullptr)
        return;

    for (const auto& parameter : effect_->getParameters())
        if (info.state.hasProperty (parameter.id))
            effect_->setParameterValue (parameter.id,
                                        static_cast<float> (
                                            static_cast<double> (info.state[parameter.id])));
}

juce::String BuiltinEffectPlugin::getName() const
{
    return "PRW " + (effect_ != nullptr ? effect_->getName() : juce::String ("Effect"));
}

juce::String BuiltinEffectPlugin::getPluginType()
{
    return xmlTypeName;
}

juce::String BuiltinEffectPlugin::getSelectableDescription()
{
    return getName();
}

void BuiltinEffectPlugin::initialise (const tracktion::engine::PluginInitialisationInfo& info)
{
    if (effect_ != nullptr)
        effect_->prepare (info.sampleRate, info.blockSizeSamples);
}

void BuiltinEffectPlugin::deinitialise()
{
    if (effect_ != nullptr)
        effect_->reset();
}

void BuiltinEffectPlugin::applyToBuffer (const tracktion::engine::PluginRenderContext& context)
{
    if (effect_ != nullptr && context.destBuffer != nullptr)
        effect_->process (*context.destBuffer, context.bufferStartSample, context.bufferNumSamples);
}

void BuiltinEffectPlugin::setBypass (bool bypass)
{
    if (effect_ != nullptr)
        effect_->setBypass (bypass);
}

bool BuiltinEffectPlugin::isBypass() const
{
    return effect_ != nullptr && effect_->isBypass();
}

juce::Array<EffectParameter> BuiltinEffectPlugin::getParameters() const
{
    return effect_ != nullptr ? effect_->getParameters() : juce::Array<EffectParameter>();
}

float BuiltinEffectPlugin::getParameterValue (const juce::String& id) const
{
    return effect_ != nullptr ? effect_->getParameterValue (id) : 0.0f;
}

bool BuiltinEffectPlugin::setParameterValue (const juce::String& id, float value)
{
    if (effect_ == nullptr || ! effect_->setParameterValue (id, value))
        return false;

    state.setProperty (id, static_cast<double> (effect_->getParameterValue (id)), nullptr);
    return true;
}

} // namespace prw
