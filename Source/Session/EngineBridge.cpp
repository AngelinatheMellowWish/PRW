// SPDX-License-Identifier: AGPL-3.0-or-later
#include "Session/EngineBridge.h"

#include <cmath>
#include <utility>

#include <tracktion_engine/tracktion_engine.h>

#include "Audio/MixerModel.h"
#include "Plugins/BuiltinEffectPlugin.h"
#include "Plugins/InstrumentPlugin.h"
#include "Plugins/ProgramChangePlugin.h"
#include "Plugins/PluginHost.h"

namespace prw {

namespace {

std::vector<tracktion::engine::ExternalPlugin*>
externalPluginsForTrack (tracktion::engine::AudioTrack* track)
{
    std::vector<tracktion::engine::ExternalPlugin*> result;

    if (track == nullptr)
        return result;

    for (auto* plugin : track->pluginList.getPlugins())
        if (auto* external = dynamic_cast<tracktion::engine::ExternalPlugin*> (plugin))
            result.push_back (external);

    return result;
}

void applyEffectChain (std::vector<tracktion::engine::Plugin*>& engineEffects,
                       const std::vector<EffectSetting>& settings,
                       tracktion::engine::Track* track,
                       tracktion::engine::Edit& edit,
                       bool bypassed)
{
    using namespace tracktion::engine;

    bool matches = engineEffects.size() == settings.size();

    for (std::size_t i = 0; matches && i < settings.size(); ++i)
    {
        auto* builtin = dynamic_cast<BuiltinEffectPlugin*> (engineEffects[i]);
        matches = builtin != nullptr && builtin->getEffectKind() == settings[i].kind;
    }

    if (! matches)
    {
        for (auto* plugin : engineEffects)
            if (plugin != nullptr)
                plugin->removeFromParent();

        engineEffects.clear();

        for (const auto& setting : settings)
        {
            auto plugin = edit.getPluginCache().createNewPlugin (
                BuiltinEffectPlugin::create (setting));

            if (plugin == nullptr)
                break;

            track->pluginList.insertPlugin (plugin, -1, nullptr);
            engineEffects.push_back (plugin.get());
        }
    }

    for (std::size_t i = 0; i < engineEffects.size() && i < settings.size(); ++i)
    {
        auto* builtin = dynamic_cast<BuiltinEffectPlugin*> (engineEffects[i]);

        if (builtin == nullptr)
            continue;

        const auto& params = settings[i].params;

        for (int p = 0; p < params.size(); ++p)
            builtin->setParameterValue (
                params.getName (p).toString(),
                static_cast<float> (static_cast<double> (params.getValueAt (p))));

        builtin->setBypass (bypassed);
    }
}

} // namespace

EngineBridge::EngineBridge (tracktion::engine::Edit& edit)
    : edit_ (edit)
{
}

EngineBridge::~EngineBridge()
{
    for (std::size_t i = 0; i < levelClients_.size() && i < levelMeasurers_.size(); ++i)
        if (levelMeasurers_[i] != nullptr && levelClients_[i] != nullptr)
            levelMeasurers_[i]->removeClient (*levelClients_[i]);
}

int EngineBridge::ensureTrack (const juce::String& name)
{
    using namespace tracktion::engine;

    auto track = edit_.insertNewAudioTrack (TrackInsertPoint::getEndOfTracks (edit_), nullptr, true);

    if (track == nullptr)
        return -1;

    if (name.isNotEmpty())
        track->setName (name);

    tracks_.push_back (track.get());
    trackInstruments_.push_back (nullptr);
    trackSynths_.push_back (nullptr);
    trackEffects_.push_back ({});
    levelClients_.push_back (nullptr);
    levelMeasurers_.push_back (nullptr);

    if (auto* meter = track->getLevelMeterPlugin())
    {
        auto client = std::make_unique<tracktion::engine::LevelMeasurer::Client>();
        meter->measurer.addClient (*client);
        levelMeasurers_.back() = &meter->measurer;
        levelClients_.back() = std::move (client);
    }

    return static_cast<int> (tracks_.size()) - 1;
}

int EngineBridge::numTracks() const
{
    return static_cast<int> (tracks_.size());
}

tracktion::engine::AudioTrack* EngineBridge::track (int index) const
{
    if (index < 0 || index >= static_cast<int> (tracks_.size()))
        return nullptr;

    return tracks_[static_cast<std::size_t> (index)];
}

bool EngineBridge::removeTrack (int index)
{
    if (index < 0 || index >= static_cast<int> (tracks_.size())
        || tracks_[static_cast<std::size_t> (index)] == nullptr)
        return false;

    auto* trackToRemove = tracks_[static_cast<std::size_t> (index)];
    juce::StringArray clipIds;

    for (auto* clip : trackToRemove->getClips())
        if (clip != nullptr)
            clipIds.add (clip->itemID.toString());

    for (const auto& clipId : clipIds)
        stopClip (clipId);

    edit_.deleteTrack (trackToRemove);

    auto eraseAt = [] (auto& items, int at)
    {
        if (at >= 0 && at < static_cast<int> (items.size()))
            items.erase (items.begin() + at);
    };

    eraseAt (tracks_, index);
    eraseAt (trackInstruments_, index);
    eraseAt (trackSynths_, index);
    eraseAt (trackArrangementClipIds_, index);
    eraseAt (trackEffects_, index);
    eraseAt (levelClients_, index);
    eraseAt (levelMeasurers_, index);

    return true;
}

tracktion::engine::Clip* EngineBridge::find (const juce::String& clipId) const
{
    for (const auto& entry : clips_)
        if (entry.id == clipId)
            return entry.clip;

    return nullptr;
}

bool EngineBridge::createClip (const juce::String& clipId, int trackIndex,
                               double startBeat, double lengthBeats)
{
    using namespace tracktion::engine;

    if (clipId.isEmpty() || trackIndex < 0 || trackIndex >= static_cast<int> (tracks_.size()))
        return false;

    if (! std::isfinite (startBeat) || ! std::isfinite (lengthBeats) || lengthBeats <= 0.0)
        return false;

    if (find (clipId) != nullptr || tracks_[static_cast<std::size_t> (trackIndex)] == nullptr)
        return false;

    const auto beatRange = tracktion::BeatRange (tracktion::BeatPosition::fromBeats (startBeat),
                                                 tracktion::BeatPosition::fromBeats (startBeat + lengthBeats));
    const auto timeRange = edit_.tempoSequence.toTime (beatRange);

    auto clip = tracks_[static_cast<std::size_t> (trackIndex)]->insertMIDIClip (clipId, timeRange, nullptr);

    if (clip == nullptr)
        return false;

    clips_.push_back ({ clipId, clip.get() });
    return true;
}

bool EngineBridge::launchClip (const juce::String& clipId, int trackIndex,
                               double startBeat, double lengthBeats)
{
    return createClip (clipId, trackIndex, startBeat, lengthBeats);
}

bool EngineBridge::stopClip (const juce::String& clipId)
{
    for (auto it = clips_.begin(); it != clips_.end(); ++it)
    {
        if (it->id == clipId)
        {
            if (it->clip != nullptr)
                it->clip->removeFromParent();

            clips_.erase (it);
            return true;
        }
    }

    return false;
}

bool EngineBridge::isLaunched (const juce::String& clipId) const
{
    return find (clipId) != nullptr;
}

double EngineBridge::clipLengthBeats (const juce::String& clipId) const
{
    const auto* clip = find (clipId);

    if (clip == nullptr)
        return -1.0;

    const auto beatRange = edit_.tempoSequence.toBeats (clip->getPosition().time);
    return beatRange.getLength().inBeats();
}

bool EngineBridge::recordSessionTake (const juce::String& clipId, int trackIndex,
                                      double startBeat, double lengthBeats)
{
    return createClip (clipId, trackIndex, startBeat, lengthBeats);
}

namespace {

void removeInstrumentPlugins (tracktion::engine::AudioTrack& track)
{
    juce::Array<tracktion::engine::Plugin*> existing;

    for (auto* plugin : track.pluginList)
    {
        if (dynamic_cast<InstrumentPlugin*> (plugin) != nullptr
            || plugin->getPluginType() == tracktion::engine::FourOscPlugin::xmlTypeName
            || plugin->getPluginType() == ProgramChangePlugin::xmlTypeName)
        {
            existing.add (plugin);
        }
    }

    for (auto* plugin : existing)
        plugin->removeFromParent();
}

} // namespace

bool EngineBridge::addInstrument (int trackIndex, const juce::String& sourceType,
                                  const juce::String& path, juce::String& error)
{
    error.clear();

    if (trackIndex < 0 || trackIndex >= static_cast<int> (tracks_.size())
        || tracks_[static_cast<std::size_t> (trackIndex)] == nullptr)
    {
        error = "Invalid track index";
        return false;
    }

    removeInstrumentPlugins (*tracks_[static_cast<std::size_t> (trackIndex)]);

    auto plugin = edit_.getPluginCache().createNewPlugin (
        InstrumentPlugin::create (sourceType, path));

    if (plugin == nullptr)
    {
        error = "Failed to create instrument plugin";
        return false;
    }

    tracks_[static_cast<std::size_t> (trackIndex)]->pluginList.insertPlugin (plugin, -1, nullptr);

    if (static_cast<int> (trackInstruments_.size()) <= trackIndex)
        trackInstruments_.resize (static_cast<std::size_t> (trackIndex + 1));

    if (static_cast<int> (trackSynths_.size()) <= trackIndex)
        trackSynths_.resize (static_cast<std::size_t> (trackIndex + 1), nullptr);

    trackSynths_[static_cast<std::size_t> (trackIndex)] = nullptr;
    trackInstruments_[static_cast<std::size_t> (trackIndex)] =
        dynamic_cast<InstrumentPlugin*> (plugin.get());
    return true;
}

bool EngineBridge::setInstrument (int trackIndex, const juce::String& sourceType,
                                  const juce::String& path, int bank, int preset,
                                  juce::String& error)
{
    error.clear();

    if (trackIndex < 0 || trackIndex >= static_cast<int> (tracks_.size())
        || tracks_[static_cast<std::size_t> (trackIndex)] == nullptr)
    {
        error = "Invalid track index";
        return false;
    }

    auto* track = tracks_[static_cast<std::size_t> (trackIndex)];
    removeInstrumentPlugins (*track);

    auto plugin = edit_.getPluginCache().createNewPlugin (
        InstrumentPlugin::create (sourceType, path, bank, preset));

    if (plugin == nullptr)
    {
        error = "Failed to create instrument plugin";
        return false;
    }

    track->pluginList.insertPlugin (plugin, -1, nullptr);

    if (static_cast<int> (trackInstruments_.size()) <= trackIndex)
        trackInstruments_.resize (static_cast<std::size_t> (trackIndex + 1));

    if (static_cast<int> (trackSynths_.size()) <= trackIndex)
        trackSynths_.resize (static_cast<std::size_t> (trackIndex + 1), nullptr);

    trackSynths_[static_cast<std::size_t> (trackIndex)] = nullptr;
    trackInstruments_[static_cast<std::size_t> (trackIndex)] =
        dynamic_cast<InstrumentPlugin*> (plugin.get());
    return true;
}

bool EngineBridge::setSynth (int trackIndex, const juce::String& stateXml, juce::String& error)
{
    error.clear();

    if (trackIndex < 0 || trackIndex >= static_cast<int> (tracks_.size())
        || tracks_[static_cast<std::size_t> (trackIndex)] == nullptr)
    {
        error = "Invalid track index";
        return false;
    }

    auto* track = tracks_[static_cast<std::size_t> (trackIndex)];
    removeInstrumentPlugins (*track);

    auto plugin = edit_.getPluginCache().createNewPlugin (
        tracktion::engine::FourOscPlugin::xmlTypeName, {});

    if (plugin == nullptr)
    {
        error = "Failed to create 4OSC synth";
        return false;
    }

    auto* synth = dynamic_cast<tracktion::engine::FourOscPlugin*> (plugin.get());

    if (synth == nullptr)
    {
        error = "Failed to create 4OSC synth";
        return false;
    }

    if (stateXml.isNotEmpty())
    {
        const auto xml = juce::XmlDocument::parse (stateXml);

        if (xml == nullptr)
        {
            error = "Invalid 4OSC state XML";
            return false;
        }

        const auto state = juce::ValueTree::fromXml (*xml);

        if (! state.isValid())
        {
            error = "Invalid 4OSC state tree";
            return false;
        }

        synth->initialiseFully();
        synth->restorePluginStateFromValueTree (state);
    }

    track->pluginList.insertPlugin (plugin, -1, nullptr);

    if (auto programChange = edit_.getPluginCache().createNewPlugin (
            ProgramChangePlugin::create (trackIndex)))
        track->pluginList.insertPlugin (programChange, 0, nullptr);

    if (static_cast<int> (trackInstruments_.size()) <= trackIndex)
        trackInstruments_.resize (static_cast<std::size_t> (trackIndex + 1));

    if (static_cast<int> (trackSynths_.size()) <= trackIndex)
        trackSynths_.resize (static_cast<std::size_t> (trackIndex + 1), nullptr);

    trackInstruments_[static_cast<std::size_t> (trackIndex)] = nullptr;
    trackSynths_[static_cast<std::size_t> (trackIndex)] = synth;
    return true;
}

juce::String EngineBridge::synthState (int trackIndex)
{
    if (trackIndex < 0 || trackIndex >= static_cast<int> (trackSynths_.size()))
        return {};

    auto* synth = dynamic_cast<tracktion::engine::FourOscPlugin*> (
        trackSynths_[static_cast<std::size_t> (trackIndex)]);

    if (synth == nullptr)
        return {};

    if (auto xml = synth->state.createXml())
        return xml->toString();

    return {};
}

std::vector<SynthParameterInfo> EngineBridge::synthParameters (int trackIndex) const
{
    std::vector<SynthParameterInfo> result;

    if (trackIndex < 0 || trackIndex >= static_cast<int> (trackSynths_.size()))
        return result;

    auto* synth = dynamic_cast<tracktion::engine::FourOscPlugin*> (
        trackSynths_[static_cast<std::size_t> (trackIndex)]);

    if (synth == nullptr)
        return result;

    for (auto* parameter : synth->getAutomatableParameters())
    {
        if (parameter == nullptr)
            continue;

        const auto range = parameter->getValueRange();
        SynthParameterInfo info;
        info.id = parameter->paramID;
        info.name = parameter->getParameterName();
        info.minValue = range.getStart();
        info.maxValue = range.getEnd();
        info.currentValue = parameter->getCurrentValue();
        result.push_back (std::move (info));
    }

    return result;
}

bool EngineBridge::setSynthParameter (int trackIndex, const juce::String& paramId, float value)
{
    if (trackIndex < 0 || trackIndex >= static_cast<int> (trackSynths_.size()))
        return false;

    auto* synth = dynamic_cast<tracktion::engine::FourOscPlugin*> (
        trackSynths_[static_cast<std::size_t> (trackIndex)]);

    if (synth == nullptr)
        return false;

    for (auto* parameter : synth->getAutomatableParameters())
    {
        if (parameter == nullptr || parameter->paramID != paramId)
            continue;

        const auto range = parameter->getValueRange();
        parameter->setParameter (juce::jlimit (range.getStart(), range.getEnd(), value),
                                 juce::sendNotificationSync);
        return true;
    }

    return false;
}

bool EngineBridge::triggerKeySwitch (int trackIndex, int midiNote)
{
    if (trackIndex < 0 || trackIndex >= static_cast<int> (trackInstruments_.size()))
        return false;

    auto* instrument = trackInstruments_[static_cast<std::size_t> (trackIndex)];

    if (instrument == nullptr)
        return false;

    instrument->triggerKeySwitch (midiNote);
    return true;
}

void EngineBridge::allNotesOff()
{
    for (auto* instrument : trackInstruments_)
        if (instrument != nullptr)
            instrument->midiPanic();

    for (auto* synth : trackSynths_)
        if (synth != nullptr)
            synth->midiPanic();

    for (auto* track : tracks_)
        if (track != nullptr)
            for (auto* plugin : track->pluginList.getPlugins())
                if (auto* external = dynamic_cast<tracktion::engine::ExternalPlugin*> (plugin))
                    external->midiPanic();
}

bool EngineBridge::addExternalPlugin (int trackIndex,
                                      const juce::PluginDescription& description,
                                      juce::String& error)
{
    if (trackIndex < 0 || trackIndex >= static_cast<int> (tracks_.size())
        || tracks_[static_cast<std::size_t> (trackIndex)] == nullptr)
    {
        error = "Invalid track index";
        return false;
    }

    auto plugin = PluginHost::createExternal (edit_, description, error);

    if (plugin == nullptr)
        return false;

    plugin->setEnabled (true);
    tracks_[static_cast<std::size_t> (trackIndex)]->pluginList.insertPlugin (plugin, -1, nullptr);
    return true;
}

int EngineBridge::externalPluginCount (int trackIndex) const
{
    if (trackIndex < 0 || trackIndex >= static_cast<int> (tracks_.size()))
        return 0;

    return static_cast<int> (
        externalPluginsForTrack (tracks_[static_cast<std::size_t> (trackIndex)]).size());
}

std::vector<EngineBridge::ExternalPluginInfo> EngineBridge::externalPlugins (int trackIndex) const
{
    std::vector<ExternalPluginInfo> result;

    if (trackIndex < 0 || trackIndex >= static_cast<int> (tracks_.size()))
        return result;

    for (auto* plugin : externalPluginsForTrack (tracks_[static_cast<std::size_t> (trackIndex)]))
    {
        ExternalPluginInfo info;
        info.name = plugin->getName();
        info.format = plugin->getPluginType();
        info.bypassed = ! plugin->isEnabled();

        if (auto xml = plugin->desc.createXml())
            info.descriptionXml = xml->toString();

        plugin->initialiseFully();
        plugin->flushPluginStateToValueTree();

        if (auto xml = plugin->state.createXml())
            info.stateXml = xml->toString();

        result.push_back (std::move (info));
    }

    return result;
}

bool EngineBridge::setExternalPluginBypass (int trackIndex, int pluginIndex, bool bypassed)
{
    if (trackIndex < 0 || trackIndex >= static_cast<int> (tracks_.size()))
        return false;

    const auto plugins = externalPluginsForTrack (tracks_[static_cast<std::size_t> (trackIndex)]);

    if (pluginIndex < 0 || pluginIndex >= static_cast<int> (plugins.size()))
        return false;

    plugins[static_cast<std::size_t> (pluginIndex)]->setEnabled (! bypassed);
    return true;
}

bool EngineBridge::setExternalPluginState (int trackIndex, int pluginIndex,
                                           const juce::String& stateXml,
                                           juce::String& error)
{
    error.clear();

    if (trackIndex < 0 || trackIndex >= static_cast<int> (tracks_.size()))
    {
        error = "Invalid track index";
        return false;
    }

    const auto plugins = externalPluginsForTrack (tracks_[static_cast<std::size_t> (trackIndex)]);

    if (pluginIndex < 0 || pluginIndex >= static_cast<int> (plugins.size()))
    {
        error = "Invalid plugin index";
        return false;
    }

    const auto xml = juce::XmlDocument::parse (stateXml);

    if (xml == nullptr)
    {
        error = "Invalid plugin state XML";
        return false;
    }

    const auto state = juce::ValueTree::fromXml (*xml);

    if (! state.isValid())
    {
        error = "Invalid plugin state tree";
        return false;
    }

    auto* plugin = plugins[static_cast<std::size_t> (pluginIndex)];
    plugin->initialiseFully();
    plugin->restorePluginStateFromValueTree (state);
    return true;
}

void EngineBridge::moveExternalPlugins (int from, int to, int trackCount)
{
    trackCount = juce::jlimit (0, numTracks(), trackCount);

    if (from < 0 || from >= trackCount || to < 0 || to >= trackCount || from == to)
        return;

    std::vector<std::vector<ExternalPluginInfo>> snapshots (static_cast<std::size_t> (trackCount));

    for (int track = 0; track < trackCount; ++track)
        snapshots[static_cast<std::size_t> (track)] = externalPlugins (track);

    auto moved = std::move (snapshots[static_cast<std::size_t> (from)]);
    snapshots.erase (snapshots.begin() + from);
    snapshots.insert (snapshots.begin() + to, std::move (moved));

    for (int track = 0; track < trackCount; ++track)
        while (externalPluginCount (track) > 0)
            removeExternalPlugin (track, 0);

    for (int track = 0; track < trackCount; ++track)
    {
        for (const auto& info : snapshots[static_cast<std::size_t> (track)])
        {
            const auto xml = juce::XmlDocument::parse (info.descriptionXml);

            if (xml == nullptr)
                continue;

            juce::PluginDescription description;

            if (! description.loadFromXml (*xml))
                continue;

            juce::String error;

            if (! addExternalPlugin (track, description, error))
                continue;

            const auto pluginIndex = externalPluginCount (track) - 1;

            if (pluginIndex < 0)
                continue;

            if (info.stateXml.isNotEmpty())
            {
                juce::String stateError;
                setExternalPluginState (track, pluginIndex, info.stateXml, stateError);
            }

            setExternalPluginBypass (track, pluginIndex, info.bypassed);
        }
    }
}

bool EngineBridge::removeExternalPlugin (int trackIndex, int pluginIndex)
{
    if (trackIndex < 0 || trackIndex >= static_cast<int> (tracks_.size()))
        return false;

    const auto plugins = externalPluginsForTrack (tracks_[static_cast<std::size_t> (trackIndex)]);

    if (pluginIndex < 0 || pluginIndex >= static_cast<int> (plugins.size()))
        return false;

    plugins[static_cast<std::size_t> (pluginIndex)]->deleteFromParent();
    return true;
}

std::unique_ptr<tracktion::engine::Plugin::EditorComponent>
EngineBridge::createExternalPluginEditor (int trackIndex, int pluginIndex)
{
    if (trackIndex < 0 || trackIndex >= static_cast<int> (tracks_.size()))
        return {};

    const auto plugins = externalPluginsForTrack (tracks_[static_cast<std::size_t> (trackIndex)]);

    if (pluginIndex < 0 || pluginIndex >= static_cast<int> (plugins.size()))
        return {};

    return plugins[static_cast<std::size_t> (pluginIndex)]->createEditor();
}

bool EngineBridge::addEffectToTrack (int trackIndex, const juce::String& effectKind, juce::String& error)
{
    return addEffectToTrack (trackIndex, makeDefaultEffectSetting (effectKind), error);
}

bool EngineBridge::addEffectToTrack (int trackIndex, const EffectSetting& setting, juce::String& error)
{
    error.clear();

    if (trackIndex < 0 || trackIndex >= static_cast<int> (tracks_.size())
        || tracks_[static_cast<std::size_t> (trackIndex)] == nullptr)
    {
        error = "Invalid track index";
        return false;
    }

    auto plugin = edit_.getPluginCache().createNewPlugin (BuiltinEffectPlugin::create (setting));

    if (plugin == nullptr)
    {
        error = "Failed to create effect plugin";
        return false;
    }

    tracks_[static_cast<std::size_t> (trackIndex)]->pluginList.insertPlugin (plugin, -1, nullptr);

    if (static_cast<int> (trackEffects_.size()) <= trackIndex)
        trackEffects_.resize (static_cast<std::size_t> (trackIndex + 1));

    trackEffects_[static_cast<std::size_t> (trackIndex)].push_back (plugin.get());
    return true;
}

bool EngineBridge::setEffectBypass (int trackIndex, int effectIndex, bool bypassed)
{
    if (trackIndex < 0 || trackIndex >= static_cast<int> (trackEffects_.size()))
        return false;

    auto& effects = trackEffects_[static_cast<std::size_t> (trackIndex)];

    if (effectIndex < 0 || effectIndex >= static_cast<int> (effects.size()))
        return false;

    if (auto* effect = dynamic_cast<BuiltinEffectPlugin*> (effects[static_cast<std::size_t> (effectIndex)]))
    {
        effect->setBypass (bypassed);
        return true;
    }

    return false;
}

bool EngineBridge::setEffectParameter (int trackIndex, int effectIndex,
                                       const juce::String& paramId, float value)
{
    if (trackIndex < 0 || trackIndex >= static_cast<int> (trackEffects_.size()))
        return false;

    auto& effects = trackEffects_[static_cast<std::size_t> (trackIndex)];

    if (effectIndex < 0 || effectIndex >= static_cast<int> (effects.size()))
        return false;

    if (auto* effect = dynamic_cast<BuiltinEffectPlugin*> (effects[static_cast<std::size_t> (effectIndex)]))
        return effect->setParameterValue (paramId, value);

    return false;
}

int EngineBridge::effectCount (int trackIndex) const
{
    if (trackIndex < 0 || trackIndex >= static_cast<int> (trackEffects_.size()))
        return 0;

    return static_cast<int> (trackEffects_[static_cast<std::size_t> (trackIndex)].size());
}

void EngineBridge::readLevels (std::vector<float>& out) const
{
    out.assign (levelClients_.size(), 0.0f);

    for (std::size_t i = 0; i < levelClients_.size(); ++i)
    {
        auto* client = levelClients_[i].get();

        if (client == nullptr)
            continue;

        float peak = 0.0f;

        for (int channel = 0; channel < 2; ++channel)
        {
            const auto pair = client->getAndClearAudioLevel (channel);
            peak = juce::jmax (peak, juce::Decibels::decibelsToGain (pair.dB, -100.0f));
        }

        out[i] = juce::jlimit (0.0f, 1.0f, peak);
    }
}

void EngineBridge::ensureAuxBuses (int count)
{
    using namespace tracktion::engine;

    while (static_cast<int> (auxReturnTracks_.size()) < count)
    {
        const auto bus = static_cast<int> (auxReturnTracks_.size());
        auto track = edit_.insertNewAudioTrack (TrackInsertPoint::getEndOfTracks (edit_), nullptr, true);

        if (track == nullptr)
            break;

        juce::ValueTree state (IDs::PLUGIN);
        state.setProperty (IDs::type, AuxReturnPlugin::xmlTypeName, nullptr);
        state.setProperty (IDs::busNum, bus, nullptr);

        auto plugin = edit_.getPluginCache().createNewPlugin (state);

        if (plugin != nullptr)
            track->pluginList.insertPlugin (plugin, -1, nullptr);

        auxReturnTracks_.push_back (track.get());
        auxReturnEffects_.push_back ({});

        auto effect = edit_.getPluginCache().createNewPlugin (BuiltinEffectPlugin::create ("reverb"));

        if (effect != nullptr)
        {
            track->pluginList.insertPlugin (effect, -1, nullptr);
            auxReturnEffects_.back().push_back (effect.get());
        }
    }
}

bool EngineBridge::addAuxReturnEffect (int busIndex, const juce::String& effectKind, juce::String& error)
{
    return addAuxReturnEffect (busIndex, makeDefaultEffectSetting (effectKind), error);
}

bool EngineBridge::addAuxReturnEffect (int busIndex, const EffectSetting& setting, juce::String& error)
{
    error.clear();

    if (busIndex < 0)
    {
        error = "Invalid bus index";
        return false;
    }

    ensureAuxBuses (busIndex + 1);

    if (busIndex >= static_cast<int> (auxReturnTracks_.size()))
    {
        error = "Invalid bus index";
        return false;
    }

    auto plugin = edit_.getPluginCache().createNewPlugin (BuiltinEffectPlugin::create (setting));

    if (plugin == nullptr)
    {
        error = "Failed to create effect plugin";
        return false;
    }

    auxReturnTracks_[static_cast<std::size_t> (busIndex)]->pluginList.insertPlugin (plugin, -1, nullptr);

    if (static_cast<int> (auxReturnEffects_.size()) <= busIndex)
        auxReturnEffects_.resize (static_cast<std::size_t> (busIndex + 1));

    auxReturnEffects_[static_cast<std::size_t> (busIndex)].push_back (plugin.get());
    return true;
}

bool EngineBridge::setAuxReturnEffectParameter (int busIndex, int effectIndex,
                                                const juce::String& paramId, float value)
{
    if (busIndex < 0 || busIndex >= static_cast<int> (auxReturnEffects_.size()))
        return false;

    auto& effects = auxReturnEffects_[static_cast<std::size_t> (busIndex)];

    if (effectIndex < 0 || effectIndex >= static_cast<int> (effects.size()))
        return false;

    if (auto* effect = dynamic_cast<BuiltinEffectPlugin*> (effects[static_cast<std::size_t> (effectIndex)]))
        return effect->setParameterValue (paramId, value);

    return false;
}

void EngineBridge::ensureSends (int trackIndex, int count)
{
    using namespace tracktion::engine;

    if (trackIndex < 0 || trackIndex >= static_cast<int> (tracks_.size()))
        return;

    if (static_cast<int> (auxSendPlugins_.size()) <= trackIndex)
        auxSendPlugins_.resize (static_cast<std::size_t> (trackIndex + 1));

    auto& sends = auxSendPlugins_[static_cast<std::size_t> (trackIndex)];

    while (static_cast<int> (sends.size()) < count)
    {
        const auto bus = static_cast<int> (sends.size());

        juce::ValueTree state (IDs::PLUGIN);
        state.setProperty (IDs::type, AuxSendPlugin::xmlTypeName, nullptr);
        state.setProperty (IDs::busNum, bus, nullptr);

        auto plugin = edit_.getPluginCache().createNewPlugin (state);

        if (plugin == nullptr)
            break;

        tracks_[static_cast<std::size_t> (trackIndex)]->pluginList.insertPlugin (plugin, -1, nullptr);
        sends.push_back (dynamic_cast<AuxSendPlugin*> (plugin.get()));
    }
}

void EngineBridge::applyMixer (const MixerModel& mixer)
{
    ensureAuxBuses (4);

    const auto& channels = mixer.channels();

    for (std::size_t index = 0; index < tracks_.size() && index < channels.size(); ++index)
    {
        auto* track = tracks_[index];

        if (track == nullptr)
            continue;

        const auto& channel = channels[index];

        if (auto* volume = track->getVolumePlugin())
        {
            volume->setVolumeDb (channel.volumeDb);
            volume->setPan (channel.pan);
        }

        track->setMute (channel.mute);
        track->setSolo (channel.solo);

        if (index < trackEffects_.size())
            applyEffectChain (trackEffects_[index], channel.effects, track, edit_,
                              channel.effectsBypassed);

        ensureSends (static_cast<int> (index), MixerModel::numSends);

        if (index < auxSendPlugins_.size())
        {
            auto& sends = auxSendPlugins_[index];

            for (std::size_t sendIndex = 0; sendIndex < sends.size()
                                            && sendIndex < channel.sends.size(); ++sendIndex)
            {
                if (auto* send = sends[sendIndex])
                    send->setGainDb (juce::Decibels::gainToDecibels (channel.sends[sendIndex], -100.0f));
            }
        }
    }

    const auto& auxReturns = mixer.auxReturns();

    for (std::size_t index = 0; index < auxReturnTracks_.size() && index < auxReturns.size(); ++index)
    {
        auto* track = auxReturnTracks_[index];

        if (track == nullptr)
            continue;

        const auto& aux = auxReturns[index];

        if (auto* volume = track->getVolumePlugin())
        {
            volume->setVolumeDb (aux.volumeDb);
            volume->setPan (aux.pan);
        }

        track->setMute (aux.mute);
        track->setSolo (aux.solo);

        if (index < auxReturnEffects_.size())
            applyEffectChain (auxReturnEffects_[index], aux.effects, track, edit_,
                              aux.effectsBypassed);
    }

    if (auto master = edit_.getMasterVolumePlugin())
        master->setVolumeDb (mixer.getMasterVolumeDb());

    edit_.ensureMasterTrack();

    if (auto* masterTrack = edit_.getMasterTrack())
        applyEffectChain (masterEffects_, mixer.masterEffects(), masterTrack, edit_,
                          mixer.masterEffectsBypassed());
}

juce::String EngineBridge::sessionClipId (int track, int scene, const juce::String& clipId)
{
    return "session:" + juce::String (track) + ":" + juce::String (scene) + ":" + clipId;
}

bool EngineBridge::recordPatternTake (const Pattern& pattern, int trackIndex,
                                      double startBeat, double lengthBeats,
                                      const juce::String& clipId)
{
    using namespace tracktion::engine;

    if (! createClip (clipId, trackIndex, startBeat, lengthBeats))
        return false;

    auto* midiClip = dynamic_cast<MidiClip*> (find (clipId));

    if (midiClip == nullptr)
        return false;

    auto& sequence = midiClip->getSequence();
    const DrumKitMap drumMap;

    for (const auto& event : pattern.toMidiEvents (startBeat, drumMap))
    {
        auto velocity = event.velocity;

        if (velocityTransform_ != nullptr)
            velocity = juce::jlimit (1, 127, velocityTransform_ (trackIndex, velocity));

        sequence.addNote (event.midiNote,
                          tracktion::BeatPosition::fromBeats (event.beat),
                          tracktion::BeatDuration::fromBeats (0.25),
                          velocity, 0, nullptr);
    }

    return true;
}

bool EngineBridge::recordNotesTake (const std::vector<MidiNoteSpec>& notes,
                                    int trackIndex, double startBeat,
                                    double lengthBeats, const juce::String& clipId)
{
    using namespace tracktion::engine;

    if (clipId.isEmpty() || trackIndex < 0
        || trackIndex >= static_cast<int> (tracks_.size())
        || tracks_[static_cast<std::size_t> (trackIndex)] == nullptr)
        return false;

    if (! std::isfinite (startBeat) || ! std::isfinite (lengthBeats) || lengthBeats <= 0.0)
        return false;

    stopClip (clipId);

    if (! createClip (clipId, trackIndex, startBeat, lengthBeats))
        return false;

    auto* midiClip = dynamic_cast<MidiClip*> (find (clipId));

    if (midiClip == nullptr)
        return false;

    auto& sequence = midiClip->getSequence();

    for (const auto& note : notes)
    {
        if (! std::isfinite (note.startBeat) || ! std::isfinite (note.lengthBeats)
            || note.lengthBeats <= 0.0)
            continue;

        sequence.addNote (juce::jlimit (0, 127, note.pitch),
                          tracktion::BeatPosition::fromBeats (startBeat + note.startBeat),
                          tracktion::BeatDuration::fromBeats (note.lengthBeats),
                          juce::jlimit (1, 127, note.velocity), 0, nullptr);
    }

    return true;
}

bool EngineBridge::setArrangementClips (int trackIndex,
                                        const std::vector<ArrangementClipSpec>& clips)
{
    if (trackIndex < 0 || trackIndex >= static_cast<int> (tracks_.size())
        || tracks_[static_cast<std::size_t> (trackIndex)] == nullptr)
        return false;

    if (static_cast<int> (trackArrangementClipIds_.size()) <= trackIndex)
        trackArrangementClipIds_.resize (static_cast<std::size_t> (trackIndex + 1));

    for (const auto& clipId : trackArrangementClipIds_[static_cast<std::size_t> (trackIndex)])
        stopClip (clipId);

    auto& clipIds = trackArrangementClipIds_[static_cast<std::size_t> (trackIndex)];
    clipIds.clear();

    for (const auto& clip : clips)
    {
        if (clip.clipId.isEmpty() || ! std::isfinite (clip.startBeat)
            || ! std::isfinite (clip.lengthBeats) || clip.lengthBeats <= 0.0)
            continue;

        if (clip.audioFile.isNotEmpty())
        {
            const juce::File file (clip.audioFile);

            if (! file.existsAsFile())
                continue;

            const auto range = tracktion::BeatRange (
                tracktion::BeatPosition::fromBeats (clip.startBeat),
                tracktion::BeatPosition::fromBeats (clip.startBeat + clip.lengthBeats));
            const auto position = tracktion::createClipPosition (edit_.tempoSequence, range);

            auto wave = tracks_[static_cast<std::size_t> (trackIndex)]->insertWaveClip (
                clip.clipId, file, position, false);

            if (wave == nullptr)
                continue;

            if (clip.fadeInBeats > 0.0)
            {
                const auto startTime = edit_.tempoSequence.toTime (
                    tracktion::BeatPosition::fromBeats (clip.startBeat));
                const auto fadeEnd = edit_.tempoSequence.toTime (
                    tracktion::BeatPosition::fromBeats (clip.startBeat + clip.fadeInBeats));
                wave->setFadeIn (fadeEnd - startTime);
            }

            if (clip.fadeOutBeats > 0.0)
            {
                const auto endTime = edit_.tempoSequence.toTime (
                    tracktion::BeatPosition::fromBeats (clip.startBeat + clip.lengthBeats));
                const auto fadeStart = edit_.tempoSequence.toTime (
                    tracktion::BeatPosition::fromBeats (
                        clip.startBeat + clip.lengthBeats - clip.fadeOutBeats));
                wave->setFadeOut (endTime - fadeStart);
            }

            clips_.push_back ({ clip.clipId, wave.get() });
            clipIds.push_back (clip.clipId);
            continue;
        }

        if (! recordNotesTake (clip.notes, trackIndex, clip.startBeat, clip.lengthBeats,
                               clip.clipId))
            continue;

        clipIds.push_back (clip.clipId);
    }

    return true;
}

void EngineBridge::setVelocityTransform (VelocityTransform transform)
{
    velocityTransform_ = std::move (transform);
}

void EngineBridge::syncLauncher (ClipLauncher& launcher, double startBeat, double clipLengthBeats)
{
    while (static_cast<int> (tracks_.size()) < launcher.numTracks())
        ensureTrack();

    if (static_cast<int> (launcherScenes_.size()) < launcher.numTracks())
    {
        launcherScenes_.resize (static_cast<std::size_t> (launcher.numTracks()), -1);
        launcherClipIds_.resize (static_cast<std::size_t> (launcher.numTracks()));
    }

    for (int track = launcher.numTracks(); track < static_cast<int> (launcherScenes_.size()); ++track)
    {
        const auto index = static_cast<std::size_t> (track);

        if (launcherScenes_[index] >= 0 && launcherClipIds_[index].isNotEmpty())
            stopClip (launcherClipIds_[index]);

        launcherClipIds_[index].clear();
        launcherScenes_[index] = -1;
    }

    for (int track = 0; track < launcher.numTracks(); ++track)
    {
        const auto scene = launcher.activeScene (track);
        const auto index = static_cast<std::size_t> (track);

        if (scene == launcherScenes_[index])
            continue;

        if (launcherScenes_[index] >= 0 && launcherClipIds_[index].isNotEmpty())
            stopClip (launcherClipIds_[index]);

        launcherClipIds_[index].clear();

        if (scene >= 0 && launcher.hasClip (scene, track))
        {
            const auto id = sessionClipId (track, scene, launcher.clipId (scene, track));
            const auto* pattern = launcher.patternFor (scene, track);
            const auto* notes = launcher.notesFor (scene, track);
            bool launched = false;

            if (notes != nullptr && ! notes->empty())
            {
                std::vector<MidiNoteSpec> midiNotes;

                for (const auto& note : *notes)
                    midiNotes.push_back ({ note.pitch, note.startBeat, note.lengthBeats,
                                           note.velocity });

                launched = recordNotesTake (midiNotes, track, startBeat, clipLengthBeats, id);
            }
            else if (pattern != nullptr)
            {
                launched = recordPatternTake (*pattern, track, startBeat, clipLengthBeats, id);
            }
            else
            {
                launched = launchClip (id, track, startBeat, clipLengthBeats);
            }

            if (launched)
                launcherClipIds_[index] = id;
        }

        launcherScenes_[index] = scene;
    }
}

} // namespace prw
