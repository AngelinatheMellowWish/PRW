// SPDX-License-Identifier: AGPL-3.0-or-later
#include "Plugins/ProgramChangePlugin.h"

namespace prw {

const char* ProgramChangePlugin::xmlTypeName = "prwProgramChange";
std::function<void (int, int)> ProgramChangePlugin::onProgramChange;

juce::ValueTree ProgramChangePlugin::create (int trackIndex)
{
    juce::ValueTree state (tracktion::engine::IDs::PLUGIN);
    state.setProperty (tracktion::engine::IDs::type, xmlTypeName, nullptr);
    state.setProperty ("prwTrackIndex", trackIndex, nullptr);
    return state;
}

ProgramChangePlugin::ProgramChangePlugin (tracktion::engine::PluginCreationInfo info)
    : tracktion::engine::Plugin (info),
      trackIndex_ (static_cast<int> (info.state.getProperty ("prwTrackIndex", 0)))
{
}

ProgramChangePlugin::~ProgramChangePlugin()
{
    cancelPendingUpdate();
}

juce::String ProgramChangePlugin::getName() const
{
    return "PRW Program Change";
}

juce::String ProgramChangePlugin::getPluginType()
{
    return xmlTypeName;
}

juce::String ProgramChangePlugin::getSelectableDescription()
{
    return getName();
}

void ProgramChangePlugin::applyToBuffer (
    const tracktion::engine::PluginRenderContext& context)
{
    if (context.bufferForMidiMessages == nullptr)
        return;

    for (const auto& message : *context.bufferForMidiMessages)
    {
        if (! message.isProgramChange())
            continue;

        pendingProgram_.store (message.getProgramChangeNumber());
        triggerAsyncUpdate();
    }
}

void ProgramChangePlugin::handleAsyncUpdate()
{
    const auto program = pendingProgram_.exchange (-1);

    if (program >= 0 && onProgramChange)
        onProgramChange (trackIndex_, program);
}

} // namespace prw
