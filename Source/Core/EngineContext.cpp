// SPDX-License-Identifier: AGPL-3.0-or-later
#include "Core/EngineContext.h"
#include "Plugins/BuiltinEffectPlugin.h"
#include "Plugins/InstrumentPlugin.h"
#include <tracktion_engine/tracktion_engine.h>

namespace prw {

EngineContext::EngineContext()
{
    jassert (juce::MessageManager::existsAndIsCurrentThread());
    engine_ = std::make_unique<tracktion::engine::Engine>("PRW");
    engine_->getPluginManager().createBuiltInType<BuiltinEffectPlugin>();
    engine_->getPluginManager().createBuiltInType<InstrumentPlugin>();
}

EngineContext::~EngineContext()
{
    jassert (juce::MessageManager::existsAndIsCurrentThread());
}

tracktion::engine::Engine* EngineContext::engine() const
{
    return engine_.get();
}

std::unique_ptr<tracktion::engine::Edit> EngineContext::createEdit(const char* name)
{
    using namespace tracktion::engine;

    jassert (juce::MessageManager::existsAndIsCurrentThread());

    auto state = tracktion::engine::createEmptyEdit(*engine_);
    auto projectItemID = tracktion::engine::ProjectItemID::fromProperty(state, tracktion::engine::IDs::projectID);

    if (name != nullptr)
        state.setProperty(IDs::name, juce::String(name), nullptr);

    return Edit::createEdit(Edit::Options {
        .engine = *engine_,
        .editState = state,
        .editProjectItemID = projectItemID,
        .role = Edit::forEditing,
        .numUndoLevelsToStore = Edit::getDefaultNumUndoLevels(),
        .numAudioTracks = 0 // fresh empty edit for the smoke test, so no audio tracks are created
    });
}

} // namespace prw
