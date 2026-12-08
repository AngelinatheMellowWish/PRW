// SPDX-License-Identifier: AGPL-3.0-or-later
#include "Plugins/InstrumentPlugin.h"

#include "Sound/FluidSynthSource.h"
#include "Sound/SfzSource.h"
#if PRW_HAS_SFIZZ
#include "Sound/SfizzSource.h"
#endif

namespace prw {

const char* InstrumentPlugin::xmlTypeName = "prwInstrument";

juce::ValueTree InstrumentPlugin::create (const juce::String& sourceType, const juce::String& path,
                                          int bank, int preset)
{
    juce::ValueTree state (tracktion::engine::IDs::PLUGIN);
    state.setProperty (tracktion::engine::IDs::type, xmlTypeName, nullptr);
    state.setProperty ("prwSourceType", sourceType, nullptr);
    state.setProperty ("prwPath", path, nullptr);
    state.setProperty ("prwBank", bank, nullptr);
    state.setProperty ("prwPreset", preset, nullptr);
    return state;
}

InstrumentPlugin::InstrumentPlugin (tracktion::engine::PluginCreationInfo info)
    : tracktion::engine::Plugin (info)
{
    const auto sourceType = info.state.getProperty ("prwSourceType", "fluidsynth").toString();

    if (sourceType.equalsIgnoreCase ("sfz") || sourceType.equalsIgnoreCase ("sfizz"))
    {
#if PRW_HAS_SFIZZ
        source_ = std::make_unique<SfizzSource>();
#else
        source_ = std::make_unique<SfzSource>();
#endif
    }
    else
    {
        source_ = std::make_unique<FluidSynthSource>();
    }

    const auto path = info.state.getProperty ("prwPath").toString();
    const auto bank = static_cast<int> (info.state.getProperty ("prwBank", 0));
    const auto preset = static_cast<int> (info.state.getProperty ("prwPreset", 0));

    if (path.isNotEmpty() && source_ != nullptr)
    {
        juce::String error;

        if (auto* fluid = dynamic_cast<FluidSynthSource*> (source_.get()))
            loaded_ = fluid->load (juce::File (path), bank, preset, error);
        else
            loaded_ = source_->load (juce::File (path), error);

        if (! loaded_)
            loadError_ = error;
    }
}

juce::String InstrumentPlugin::getName() const
{
    return "PRW Instrument";
}

juce::String InstrumentPlugin::getPluginType()
{
    return xmlTypeName;
}

juce::String InstrumentPlugin::getSelectableDescription()
{
    return getName();
}

void InstrumentPlugin::initialise (const tracktion::engine::PluginInitialisationInfo& info)
{
    if (source_ != nullptr)
        source_->prepare (info.sampleRate, info.blockSizeSamples);
}

void InstrumentPlugin::deinitialise()
{
    if (source_ != nullptr)
        source_->reset();
}

void InstrumentPlugin::applyToBuffer (const tracktion::engine::PluginRenderContext& context)
{
    if (source_ == nullptr)
        return;

    if (panicRequested_.exchange (false))
        source_->reset();

    if (context.bufferForMidiMessages != nullptr)
        for (const auto& message : *context.bufferForMidiMessages)
            source_->handleMidi (message);

    if (context.destBuffer != nullptr)
        source_->render (*context.destBuffer, context.bufferStartSample, context.bufferNumSamples);
}

void InstrumentPlugin::midiPanic()
{
    panicRequested_.store (true);
}

void InstrumentPlugin::triggerKeySwitch (int midiNote)
{
    if (source_ == nullptr)
        return;

    source_->handleMidi (juce::MidiMessage::noteOn (1, juce::jlimit (0, 127, midiNote),
                                                    static_cast<juce::uint8> (100)));
    source_->handleMidi (juce::MidiMessage::noteOff (1, juce::jlimit (0, 127, midiNote)));
}

} // namespace prw
