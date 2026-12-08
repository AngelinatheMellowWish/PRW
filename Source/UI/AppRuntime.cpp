// SPDX-License-Identifier: AGPL-3.0-or-later
#include "UI/AppRuntime.h"

#include <algorithm>
#include <cmath>
#include <utility>

#include "Audio/MixerModel.h"
#include "Audio/TransportController.h"
#include "Core/AppLog.h"
#include "Core/EngineContext.h"
#include "Plugins/PluginBlacklist.h"
#include "Plugins/PluginScanner.h"
#include "Session/EngineBridge.h"
#include "UI/Localisation.h"

namespace prw {

namespace {

constexpr float defaultVelocityLayerStrength = 0.5f;

const int defaultTrackBanks[] = { 128, 0, 0, 0 };
const int defaultTrackPresets[] = { 0, 33, 4, 48 };

juce::File executableDirectory()
{
    return juce::File::getSpecialLocation (juce::File::currentExecutableFile).getParentDirectory();
}

} // namespace

AppRuntime::AppRuntime()
{
    if (PluginBlacklist::instance().promotePending())
    {
        AppLog::write ("VST3: blacklisted a plugin after a previous crash");
        PluginScanner::clearCache();
    }

    articulationMapper_.keySwitches().set (Articulation::Sustain, 24);
    articulationMapper_.keySwitches().set (Articulation::Legato, 25);
    articulationMapper_.keySwitches().set (Articulation::Staccato, 26);
    articulationMapper_.keySwitches().set (Articulation::Pizzicato, 27);
    articulationMapper_.keySwitches().set (Articulation::Tremolo, 28);
    articulationMapper_.velocityLayers().setBoundaries ({ 63, 95 });

    engineCtx_ = std::make_unique<EngineContext>();

    auto& deviceManager = engineCtx_->engine()->getDeviceManager();
    deviceManager.initialise (2, 2);
    audioReady_ = deviceManager.deviceManager.getCurrentAudioDevice() != nullptr;
    status_ = audioReady_ ? "Audio ready" : "No audio device";

    edit_ = engineCtx_->createEdit ("PRW");

    if (edit_ == nullptr)
    {
        status_ = "Engine edit creation failed";
        return;
    }

    edit_->getTransport().ensureContextAllocated();

    bridge_ = std::make_unique<EngineBridge> (*edit_);
    bridge_->setVelocityTransform ([this] (int trackIndex, int velocity)
    {
        return trackMapper (trackIndex)
            .velocityLayers()
            .modulate (velocity, velocityLayerStrengthForTrack (trackIndex));
    });

    const auto soundFont = findSoundFont();
    const auto generalUser = findGeneralUserSoundFont();
    catalogFile_ = findCatalogFile();
    const auto generalMidiDls = juce::File ("C:/Windows/System32/drivers/gm.dls");

    if (generalUser.existsAsFile())
        soundSources_.push_back ({ "GeneralUser GS", generalUser.getFullPathName() });

    if (soundFont.existsAsFile())
        soundSources_.push_back ({ "PRW SoundFont", soundFont.getFullPathName() });

    if (generalMidiDls.existsAsFile())
        soundSources_.push_back ({ "Windows GM", generalMidiDls.getFullPathName() });

    const auto addSoundSource = [this] (const juce::String& name, const juce::File& file)
    {
        for (const auto& source : soundSources_)
            if (source.path == file.getFullPathName())
                return;

        soundSources_.push_back ({ name, file.getFullPathName() });
    };

    juce::Array<juce::File> soundFontDirectories;

    if (catalogFile_.existsAsFile())
        soundFontDirectories.add (catalogFile_.getParentDirectory());
    else
        soundFontDirectories.add (executableDirectory().getChildFile ("soundfonts"));

    soundFontDirectories.add (executableDirectory().getChildFile ("Assets")
                                  .getChildFile ("soundfonts"));

    for (const auto& directory : soundFontDirectories)
    {
        if (! directory.isDirectory())
            continue;

        auto files = directory.findChildFiles (juce::File::findFiles, true, "*.sf2");
        files.sort();

        for (const auto& file : files)
            addSoundSource (file.getFileNameWithoutExtension(), file);
    }

    if (generalUser.existsAsFile())
        soundFontPath_ = generalUser.getFullPathName();
    else if (generalMidiDls.existsAsFile())
        soundFontPath_ = generalMidiDls.getFullPathName();
    else if (soundFont.existsAsFile())
        soundFontPath_ = soundFont.getFullPathName();
    else
        status_ += "; soundfont missing";

    for (int track = 0; track < 4; ++track)
    {
        bridge_->ensureTrack ("Track " + juce::String (track + 1));

        if (soundFontPath_.isNotEmpty())
        {
            juce::String error;
            bridge_->setInstrument (track, "fluidsynth", soundFontPath_,
                                    defaultTrackBanks[track], defaultTrackPresets[track], error);
        }

        TrackInstrumentInfo info;
        info.path = soundFontPath_;
        info.bank = defaultTrackBanks[track];
        info.preset = defaultTrackPresets[track];
        trackInstruments_.push_back (info);
        trackArticulations_.push_back (Articulation::Sustain);
        trackArticulationMappers_.push_back (articulationMapper_);
        trackVelocityLayerStrengths_.push_back (defaultVelocityLayerStrength);
        ++instrumentTracks_;
    }

    configureInputs();

    Pattern pattern (1, 480, 4);

    for (int step = 0; step < 16; step += 4)
        pattern.addNote (step, LogicalDrum::Kick, 0.9f);

    pattern.addNote (4, LogicalDrum::Snare, 0.8f);
    pattern.addNote (12, LogicalDrum::Snare, 0.8f);

    for (int step = 0; step < 16; step += 2)
        pattern.addNote (step, LogicalDrum::ClosedHat, 0.4f);

    setPattern (pattern);
}

AppRuntime::~AppRuntime()
{
    if (edit_ != nullptr)
        edit_->getTransport().stop (false, false);

    bridge_.reset();
    edit_.reset();
    engineCtx_.reset();
}

juce::String AppRuntime::audioDeviceSummary() const
{
    if (engineCtx_ == nullptr)
        return tr ("No audio engine");

    auto& deviceManager = engineCtx_->engine()->getDeviceManager().deviceManager;

    if (auto* device = deviceManager.getCurrentAudioDevice())
        return device->getName() + " | "
             + juce::String (juce::roundToInt (device->getCurrentSampleRate())) + " Hz | "
             + juce::String (device->getCurrentBufferSizeSamples()) + " smp";

    return tr ("No audio device");
}

juce::AudioDeviceManager* AppRuntime::audioDeviceManager()
{
    if (engineCtx_ == nullptr)
        return nullptr;

    return &engineCtx_->engine()->getDeviceManager().deviceManager;
}

juce::File AppRuntime::findSoundFont() const
{
    const auto name = juce::String ("VintageDreamsWaves-v2.sf2");
    const auto directory = executableDirectory();

    const juce::File candidates[] = {
        directory.getChildFile (name),
        directory.getChildFile ("Assets").getChildFile ("test").getChildFile (name)
    };

    for (const auto& candidate : candidates)
        if (candidate.existsAsFile())
            return candidate;

   #ifdef PRW_DEV_ASSETS_DIR
    const juce::File development = juce::File (PRW_DEV_ASSETS_DIR).getChildFile (name);

    if (development.existsAsFile())
        return development;
   #endif

    return {};
}

juce::File AppRuntime::findGeneralUserSoundFont() const
{
    const auto name = juce::String ("GeneralUser-GS.sf2");
    const auto directory = executableDirectory();

    const juce::File candidates[] = {
        directory.getChildFile (name),
        directory.getChildFile ("soundfonts").getChildFile (name),
        directory.getChildFile ("Assets").getChildFile ("soundfonts").getChildFile (name)
    };

    for (const auto& candidate : candidates)
        if (candidate.existsAsFile())
            return candidate;

   #ifdef PRW_DEV_ASSETS_DIR
    const auto development = juce::File (PRW_DEV_ASSETS_DIR)
                                 .getParentDirectory()
                                 .getChildFile ("soundfonts")
                                 .getChildFile (name);

    if (development.existsAsFile())
        return development;
   #endif

    return {};
}

juce::File AppRuntime::findCatalogFile() const
{
    const auto directory = executableDirectory();

    const juce::File candidates[] = {
        directory.getChildFile ("soundfonts").getChildFile ("catalog.json"),
        directory.getChildFile ("Assets").getChildFile ("soundfonts").getChildFile ("catalog.json")
    };

    for (const auto& candidate : candidates)
        if (candidate.existsAsFile())
            return candidate;

   #ifdef PRW_DEV_ASSETS_DIR
    const auto development = juce::File (PRW_DEV_ASSETS_DIR)
                                 .getParentDirectory()
                                 .getChildFile ("soundfonts")
                                 .getChildFile ("catalog.json");

    if (development.existsAsFile())
        return development;
   #endif

    return {};
}

void AppRuntime::configureInputs()
{
    if (edit_ == nullptr || bridge_ == nullptr || engineCtx_ == nullptr)
        return;

    using InputDevice = tracktion::engine::InputDevice;

    auto& deviceManager = engineCtx_->engine()->getDeviceManager();

    for (auto& midiIn : deviceManager.getMidiInDevices())
    {
        if (midiIn == nullptr)
            continue;

        midiIn->setEnabled (true);
        midiIn->setMonitorMode (InputDevice::MonitorMode::automatic);
    }

    if (edit_->getTransport().isRecording())
        edit_->getTransport().stopIfRecording();

    edit_->getTransport().ensureContextAllocated();

    for (auto instance : edit_->getAllInputDevices())
        for (const auto target : instance->getTargets())
            instance->removeTarget (target, &edit_->getUndoManager());

    if (inputSource_ != InputSource::Audio)
    {
        int targetTrack = 0;

        for (auto instance : edit_->getAllInputDevices())
        {
            if (instance == nullptr || ! instance->getInputDevice().isMidi())
                continue;

            if (targetTrack >= instrumentTracks_)
                break;

            if (auto* audioTrack = bridge_->track (targetTrack))
            {
                instance->setTarget (audioTrack->itemID, false, &edit_->getUndoManager(), 0);
                instance->setRecordingEnabled (audioTrack->itemID, isTrackArmed (targetTrack));
                ++targetTrack;
            }
        }
    }

    if (inputSource_ != InputSource::Midi)
    {
        int targetTrack = 0;

        for (auto instance : edit_->getAllInputDevices())
        {
            if (instance == nullptr
                || instance->getInputDevice().getDeviceType() != InputDevice::waveDevice)
                continue;

            auto* wave = dynamic_cast<tracktion::engine::WaveInputDevice*> (
                &instance->getInputDevice());
            const auto channels = wave != nullptr && wave->isStereoPair() ? 2 : 1;

            for (int channel = 0; channel < channels && targetTrack < instrumentTracks_; ++channel)
            {
                if (auto* audioTrack = bridge_->track (targetTrack))
                {
                    instance->setTarget (audioTrack->itemID, false, &edit_->getUndoManager(), channel);
                    instance->setRecordingEnabled (audioTrack->itemID, isTrackArmed (targetTrack));
                    ++targetTrack;
                }
            }
        }
    }

    for (auto instance : edit_->getAllInputDevices())
    {
        if (instance == nullptr
            || instance->getInputDevice().getDeviceType() != InputDevice::waveDevice)
            continue;

        if (auto* wave = dynamic_cast<tracktion::engine::WaveInputDevice*> (
                &instance->getInputDevice()))
        {
            wave->setInputGainDb (inputGainDb_);
            wave->setMonitorMode (monitoring_ ? InputDevice::MonitorMode::on
                                              : InputDevice::MonitorMode::off);
        }
    }
}

void AppRuntime::setInputSource (InputSource source)
{
    inputSource_ = source;
    configureInputs();
}

void AppRuntime::setInputMonitoring (bool enabled)
{
    monitoring_ = enabled;

    if (edit_ == nullptr)
        return;

    using InputDevice = tracktion::engine::InputDevice;

    for (auto instance : edit_->getAllInputDevices())
        if (instance != nullptr
            && instance->getInputDevice().getDeviceType() == InputDevice::waveDevice)
            instance->getInputDevice().setMonitorMode (
                enabled ? InputDevice::MonitorMode::on : InputDevice::MonitorMode::off);
}

void AppRuntime::setInputGainDb (float db)
{
    inputGainDb_ = juce::jlimit (-60.0f, 24.0f, db);

    if (edit_ == nullptr)
        return;

    for (auto instance : edit_->getAllInputDevices())
        if (auto* wave = dynamic_cast<tracktion::engine::WaveInputDevice*> (
                &instance->getInputDevice()))
            wave->setInputGainDb (inputGainDb_);
}

float AppRuntime::inputGainDb() const
{
    if (edit_ != nullptr)
        for (auto instance : edit_->getAllInputDevices())
            if (auto* wave = dynamic_cast<tracktion::engine::WaveInputDevice*> (
                    &instance->getInputDevice()))
                return wave->getInputGainDb();

    return inputGainDb_;
}

void AppRuntime::setArmedTracks (const std::vector<int>& trackIndices)
{
    armedTrackIndices_ = trackIndices;
    configureInputs();
}

bool AppRuntime::isTrackArmed (int trackIndex) const
{
    if (armedTrackIndices_.empty())
        return true;

    return std::find (armedTrackIndices_.begin(), armedTrackIndices_.end(), trackIndex)
           != armedTrackIndices_.end();
}

void AppRuntime::syncLauncher (ClipLauncher& launcher)
{
    if (bridge_ == nullptr)
        return;

    while (instrumentTracks_ < launcher.numTracks())
    {
        const auto index = bridge_->ensureTrack ("Track " + juce::String (instrumentTracks_ + 1));

        const auto slot = instrumentTracks_ % 4;

        if (index >= 0 && soundFontPath_.isNotEmpty())
        {
            juce::String error;
            bridge_->setInstrument (index, "fluidsynth", soundFontPath_,
                                    defaultTrackBanks[slot], defaultTrackPresets[slot], error);
        }

        TrackInstrumentInfo info;
        info.path = soundFontPath_;
        info.bank = defaultTrackBanks[slot];
        info.preset = defaultTrackPresets[slot];
        trackInstruments_.push_back (info);
        trackArticulations_.push_back (Articulation::Sustain);
        trackArticulationMappers_.push_back (articulationMapper_);
        trackVelocityLayerStrengths_.push_back (defaultVelocityLayerStrength);
        ++instrumentTracks_;
    }

    bridge_->syncLauncher (launcher, 0.0, 4.0);
}

void AppRuntime::setPattern (const Pattern& pattern)
{
    if (bridge_ == nullptr)
        return;

    bridge_->stopClip ("steps");
    bridge_->recordPatternTake (pattern, 0, 0.0, 4.0, "steps");

    if (edit_ != nullptr)
    {
        const auto beatRange = tracktion::BeatRange (tracktion::BeatPosition::fromBeats (0.0),
                                                     tracktion::BeatPosition::fromBeats (4.0));
        edit_->getTransport().setLoopRange (edit_->tempoSequence.toTime (beatRange));
    }
}

void AppRuntime::moveTrack (int from, int to)
{
    const auto count = instrumentTracks_;

    if (from < 0 || from >= count || to < 0 || to >= count || from == to)
        return;

    const auto reorder = [from, to] (auto& items)
    {
        if (from >= static_cast<int> (items.size()) || to >= static_cast<int> (items.size()))
            return;

        auto item = items[static_cast<std::size_t> (from)];
        items.erase (items.begin() + from);
        items.insert (items.begin() + to, std::move (item));
    };

    reorder (trackInstruments_);
    reorder (trackArticulations_);
    reorder (trackArticulationMappers_);
    reorder (trackVelocityLayerStrengths_);

    if (bridge_ == nullptr)
        return;

    for (int track = 0; track < count; ++track)
    {
        juce::String error;
        const auto& info = trackInstruments_[static_cast<std::size_t> (track)];

        if (info.sourceType.equalsIgnoreCase ("4osc"))
            bridge_->setSynth (track, info.stateXml, error);
        else
            bridge_->setInstrument (track, info.sourceType, info.path, info.bank, info.preset,
                                    error);

        if (track < static_cast<int> (trackArticulations_.size()))
            setTrackArticulation (track, trackArticulations_[static_cast<std::size_t> (track)]);
    }

    bridge_->moveExternalPlugins (from, to, count);
}

void AppRuntime::removeLastTrack()
{
    if (instrumentTracks_ <= 0)
        return;

    if (bridge_ != nullptr)
    {
        const auto last = instrumentTracks_ - 1;

        while (bridge_->externalPluginCount (last) > 0)
            bridge_->removeExternalPlugin (last, 0);
    }

    --instrumentTracks_;

    const auto drop = [] (auto& items)
    {
        if (! items.empty())
            items.pop_back();
    };

    drop (trackInstruments_);
    drop (trackArticulations_);
    drop (trackArticulationMappers_);
    drop (trackVelocityLayerStrengths_);
}

void AppRuntime::removeTrack (int trackIndex)
{
    if (trackIndex < 0 || trackIndex >= instrumentTracks_ || bridge_ == nullptr)
        return;

    while (bridge_->externalPluginCount (trackIndex) > 0)
        bridge_->removeExternalPlugin (trackIndex, 0);

    if (! bridge_->removeTrack (trackIndex))
        return;

    const auto eraseAt = [trackIndex] (auto& items)
    {
        if (trackIndex < static_cast<int> (items.size()))
            items.erase (items.begin() + trackIndex);
    };

    eraseAt (trackInstruments_);
    eraseAt (trackArticulations_);
    eraseAt (trackArticulationMappers_);
    eraseAt (trackVelocityLayerStrengths_);
    --instrumentTracks_;
}

bool AppRuntime::setPianoNotes (int trackIndex, const std::vector<PianoNote>& notes,
                                double lengthBeats)
{
    if (bridge_ == nullptr)
        return false;

    if (lengthBeats <= 0.0 || ! std::isfinite (lengthBeats))
        return false;

    const auto clipId = "piano:" + juce::String (trackIndex);

    if (notes.empty())
    {
        bridge_->stopClip (clipId);
        return true;
    }

    std::vector<EngineBridge::MidiNoteSpec> midiNotes;
    midiNotes.reserve (notes.size());

    for (const auto& note : notes)
        midiNotes.push_back ({ note.pitch, note.startBeat, note.lengthBeats, note.velocity });

    return bridge_->recordNotesTake (midiNotes, trackIndex, 0.0, lengthBeats, clipId);
}

std::vector<AppRuntime::PianoNote> AppRuntime::lastRecordedMidiNotes (
    int trackIndex, double& lengthBeats) const
{
    std::vector<PianoNote> notes;
    lengthBeats = 0.0;

    if (bridge_ == nullptr || edit_ == nullptr)
        return notes;

    auto* track = bridge_->track (trackIndex);

    if (track == nullptr)
        return notes;

    tracktion::engine::MidiClip* latest = nullptr;
    double latestStart = -1.0;

    for (auto* clip : track->getClips())
    {
        auto* midi = dynamic_cast<tracktion::engine::MidiClip*> (clip);

        if (midi == nullptr)
            continue;

        const auto start = edit_->tempoSequence.toBeats (midi->getPosition().time)
                               .getStart().inBeats();

        if (start >= latestStart)
        {
            latestStart = start;
            latest = midi;
        }
    }

    if (latest == nullptr)
        return notes;

    for (auto* note : latest->getSequence().getNotes())
    {
        if (note == nullptr)
            continue;

        PianoNote result;
        result.pitch = note->getNoteNumber();
        result.startBeat = note->getStartBeat().inBeats();
        result.lengthBeats = note->getLengthBeats().inBeats();
        result.velocity = note->getVelocity();
        lengthBeats = juce::jmax (lengthBeats, result.startBeat + result.lengthBeats);
        notes.push_back (result);
    }

    return notes;
}

bool AppRuntime::setTrackArrangementClips (int trackIndex,
                                           const std::vector<ArrangementClipNotes>& clips)
{
    if (bridge_ == nullptr || trackIndex < 0)
        return false;

    std::vector<EngineBridge::ArrangementClipSpec> specs;
    specs.reserve (clips.size());

    for (const auto& clip : clips)
    {
        EngineBridge::ArrangementClipSpec spec;
        spec.clipId = clip.clipId;
        spec.startBeat = clip.startBeat;
        spec.lengthBeats = clip.lengthBeats;
        spec.audioFile = clip.audioFile;
        spec.fadeInBeats = clip.fadeInBeats;
        spec.fadeOutBeats = clip.fadeOutBeats;
        spec.notes.reserve (clip.notes.size());

        for (const auto& note : clip.notes)
            spec.notes.push_back ({ note.pitch, note.startBeat, note.lengthBeats,
                                    note.velocity });

        specs.push_back (std::move (spec));
    }

    return bridge_->setArrangementClips (trackIndex, specs);
}

void AppRuntime::setLoopLengthBeats (double lengthBeats)
{
    if (edit_ == nullptr || ! std::isfinite (lengthBeats) || lengthBeats <= 0.0)
        return;

    const auto beatRange = tracktion::BeatRange (
        tracktion::BeatPosition::fromBeats (0.0),
        tracktion::BeatPosition::fromBeats (lengthBeats));
    edit_->getTransport().setLoopRange (edit_->tempoSequence.toTime (beatRange));
}

void AppRuntime::applyMixer (const MixerModel& mixer)
{
    if (bridge_ != nullptr)
        bridge_->applyMixer (mixer);
}

bool AppRuntime::addEffect (int trackIndex, const juce::String& effectKind, juce::String& error)
{
    if (bridge_ == nullptr)
    {
        error = tr ("Audio engine is not available");
        return false;
    }

    return bridge_->addEffectToTrack (trackIndex, effectKind, error);
}

bool AppRuntime::addAuxReturnEffect (int busIndex, const juce::String& effectKind, juce::String& error)
{
    if (bridge_ == nullptr)
    {
        error = tr ("Audio engine is not available");
        return false;
    }

    return bridge_->addAuxReturnEffect (busIndex, effectKind, error);
}

bool AppRuntime::addExternalPlugin (int trackIndex,
                                    const juce::PluginDescription& description,
                                    juce::String& error)
{
    if (bridge_ == nullptr)
    {
        error = tr ("Audio engine is not available");
        return false;
    }

    auto& blacklist = PluginBlacklist::instance();
    const auto identifier = description.fileOrIdentifier;

    if (blacklist.isBlacklisted (identifier))
    {
        error = tr ("This VST3 is blacklisted after a previous crash. "
                    "Clear it from VST3 > Blacklist if you want to retry.");
        AppLog::write ("VST3: blocked blacklisted plugin " + identifier);
        return false;
    }

    blacklist.beginPending (identifier);
    const auto loaded = bridge_->addExternalPlugin (trackIndex, description, error);
    blacklist.endPending();

    if (! loaded && identifier.isNotEmpty())
        AppLog::write ("VST3: load failed for " + identifier + ": " + error);

    return loaded;
}

std::vector<AppRuntime::ExternalPluginInfo> AppRuntime::externalPlugins (int trackIndex) const
{
    std::vector<ExternalPluginInfo> result;

    if (bridge_ == nullptr)
        return result;

    for (const auto& plugin : bridge_->externalPlugins (trackIndex))
        result.push_back ({ plugin.name, plugin.format, plugin.descriptionXml,
                            plugin.stateXml, plugin.bypassed });

    return result;
}

int AppRuntime::externalPluginCount (int trackIndex) const
{
    return bridge_ != nullptr ? bridge_->externalPluginCount (trackIndex) : 0;
}

bool AppRuntime::setExternalPluginBypass (int trackIndex, int pluginIndex, bool bypassed)
{
    return bridge_ != nullptr && bridge_->setExternalPluginBypass (trackIndex, pluginIndex, bypassed);
}

bool AppRuntime::setExternalPluginState (int trackIndex, int pluginIndex,
                                         const juce::String& stateXml,
                                         juce::String& error)
{
    if (bridge_ == nullptr)
    {
        error = tr ("Audio engine is not available");
        return false;
    }

    return bridge_->setExternalPluginState (trackIndex, pluginIndex, stateXml, error);
}

bool AppRuntime::removeExternalPlugin (int trackIndex, int pluginIndex)
{
    return bridge_ != nullptr && bridge_->removeExternalPlugin (trackIndex, pluginIndex);
}

std::unique_ptr<tracktion::engine::Plugin::EditorComponent>
AppRuntime::createExternalPluginEditor (int trackIndex, int pluginIndex)
{
    if (bridge_ == nullptr)
        return {};

    return bridge_->createExternalPluginEditor (trackIndex, pluginIndex);
}

bool AppRuntime::exportEdit (const EditExporter::Options& options, juce::String& error)
{
    if (edit_ == nullptr)
    {
        error = tr ("Audio engine is not available");
        return false;
    }

    return EditExporter::render (*edit_, options, error);
}

std::vector<juce::String> AppRuntime::trackNames() const
{
    std::vector<juce::String> names;

    if (bridge_ == nullptr)
        return names;

    for (int index = 0; index < bridge_->numTracks(); ++index)
        if (auto* track = bridge_->track (index))
            names.push_back (track->getName());

    return names;
}

int AppRuntime::renderTrackBitIndex (int trackIndex) const
{
    if (edit_ == nullptr || bridge_ == nullptr)
        return -1;

    auto* track = bridge_->track (trackIndex);

    if (track == nullptr)
        return -1;

    return tracktion::engine::getAllTracks (*edit_).indexOf (track);
}

std::vector<AppRuntime::TakeInfo> AppRuntime::takes() const
{
    std::vector<TakeInfo> result;

    if (edit_ == nullptr || bridge_ == nullptr)
        return result;

    for (int trackIndex = 0; trackIndex < bridge_->numTracks(); ++trackIndex)
    {
        auto* track = bridge_->track (trackIndex);

        if (track == nullptr)
            continue;

        for (auto* clip : track->getClips())
        {
            if (clip == nullptr)
                continue;

            TakeInfo info;
            info.id = clip->itemID.toString();
            info.name = clip->getName();
            info.trackName = track->getName();
            info.track = trackIndex;

            const auto beats = edit_->tempoSequence.toBeats (clip->getPosition().time);
            info.startBeats = beats.getStart().inBeats();
            info.lengthBeats = beats.getLength().inBeats();
            result.push_back (std::move (info));
        }
    }

    return result;
}

bool AppRuntime::renameTake (const juce::String& id, const juce::String& newName)
{
    if (bridge_ == nullptr || id.isEmpty() || newName.trim().isEmpty())
        return false;

    for (int trackIndex = 0; trackIndex < bridge_->numTracks(); ++trackIndex)
    {
        if (auto* track = bridge_->track (trackIndex))
            for (auto* clip : track->getClips())
                if (clip != nullptr && clip->itemID.toString() == id)
                {
                    clip->setName (newName.trim());
                    return true;
                }
    }

    return false;
}

bool AppRuntime::setTrackInstrument (int trackIndex, const juce::String& sourceType,
                                     const juce::String& path, int bank, int preset,
                                     juce::String& error)
{
    if (bridge_ == nullptr)
    {
        error = tr ("Audio engine is not available");
        return false;
    }

    if (trackIndex < 0 || trackIndex >= instrumentTracks_)
    {
        error = tr ("Invalid track index");
        return false;
    }

    if (! bridge_->setInstrument (trackIndex, sourceType, path, bank, preset, error))
        return false;

    if (trackIndex >= static_cast<int> (trackInstruments_.size()))
        trackInstruments_.resize (static_cast<std::size_t> (trackIndex + 1));

    trackInstruments_[static_cast<std::size_t> (trackIndex)] = { sourceType, path, bank,
                                                                  preset, {} };
    setTrackArticulation (trackIndex, trackArticulation (trackIndex));
    return true;
}

bool AppRuntime::setTrackSynth (int trackIndex, const juce::String& stateXml, juce::String& error)
{
    if (bridge_ == nullptr)
    {
        error = tr ("Audio engine is not available");
        return false;
    }

    if (trackIndex < 0 || trackIndex >= instrumentTracks_)
    {
        error = tr ("Invalid track index");
        return false;
    }

    if (! bridge_->setSynth (trackIndex, stateXml, error))
        return false;

    if (trackIndex >= static_cast<int> (trackInstruments_.size()))
        trackInstruments_.resize (static_cast<std::size_t> (trackIndex + 1));

    auto& info = trackInstruments_[static_cast<std::size_t> (trackIndex)];
    info.sourceType = "4osc";
    info.path.clear();
    info.bank = 0;
    info.preset = 0;
    info.stateXml = stateXml;
    setTrackArticulation (trackIndex, trackArticulation (trackIndex));
    return true;
}

juce::String AppRuntime::trackSynthState (int trackIndex) const
{
    if (bridge_ == nullptr || trackIndex < 0)
        return {};

    return bridge_->synthState (trackIndex);
}

std::vector<SynthParameterInfo> AppRuntime::trackSynthParameters (int trackIndex) const
{
    if (bridge_ == nullptr || trackIndex < 0)
        return {};

    return bridge_->synthParameters (trackIndex);
}

bool AppRuntime::setTrackSynthParameter (int trackIndex, const juce::String& paramId, float value)
{
    if (bridge_ == nullptr || trackIndex < 0)
        return false;

    if (! bridge_->setSynthParameter (trackIndex, paramId, value))
        return false;

    if (trackIndex < static_cast<int> (trackInstruments_.size()))
        trackInstruments_[static_cast<std::size_t> (trackIndex)].stateXml =
            bridge_->synthState (trackIndex);

    return true;
}

void AppRuntime::setTrackArticulation (int trackIndex, Articulation articulation)
{
    if (trackIndex < 0 || trackIndex >= instrumentTracks_)
        return;

    if (trackIndex >= static_cast<int> (trackArticulations_.size()))
        trackArticulations_.resize (static_cast<std::size_t> (trackIndex + 1),
                                    Articulation::Sustain);

    trackArticulations_[static_cast<std::size_t> (trackIndex)] = articulation;

    if (bridge_ != nullptr)
        if (const auto keySwitch = trackMapper (trackIndex).keySwitchFor (articulation))
            bridge_->triggerKeySwitch (trackIndex, *keySwitch);
}

ArticulationMapper& AppRuntime::trackMapper (int trackIndex)
{
    if (trackIndex < 0)
        trackIndex = 0;

    if (trackIndex >= static_cast<int> (trackArticulationMappers_.size()))
        trackArticulationMappers_.resize (static_cast<std::size_t> (trackIndex + 1),
                                          articulationMapper_);

    return trackArticulationMappers_[static_cast<std::size_t> (trackIndex)];
}

int AppRuntime::keySwitchForTrack (int trackIndex, Articulation articulation) const
{
    if (trackIndex < 0 || trackIndex >= static_cast<int> (trackArticulationMappers_.size()))
        return articulationMapper_.keySwitchFor (articulation).value_or (-1);

    return trackArticulationMappers_[static_cast<std::size_t> (trackIndex)]
        .keySwitchFor (articulation).value_or (-1);
}

void AppRuntime::setKeySwitchForTrack (int trackIndex, Articulation articulation, int midiNote)
{
    const auto clamped = juce::jlimit (0, 127, midiNote);
    trackMapper (trackIndex).keySwitches().set (articulation, clamped);

    if (trackArticulation (trackIndex) == articulation && bridge_ != nullptr)
        bridge_->triggerKeySwitch (trackIndex, clamped);
}

std::vector<int> AppRuntime::velocityLayerBoundariesForTrack (int trackIndex) const
{
    if (trackIndex < 0 || trackIndex >= static_cast<int> (trackArticulationMappers_.size()))
        return articulationMapper_.velocityLayers().boundaries();

    return trackArticulationMappers_[static_cast<std::size_t> (trackIndex)]
        .velocityLayers().boundaries();
}

void AppRuntime::setVelocityLayerBoundariesForTrack (int trackIndex, std::vector<int> boundaries)
{
    trackMapper (trackIndex).velocityLayers().setBoundaries (std::move (boundaries));
}

int AppRuntime::velocityLayerForTrack (int trackIndex, int velocity) const
{
    if (trackIndex < 0 || trackIndex >= static_cast<int> (trackArticulationMappers_.size()))
        return articulationMapper_.velocityLayerFor (velocity);

    return trackArticulationMappers_[static_cast<std::size_t> (trackIndex)]
        .velocityLayerFor (velocity);
}

float AppRuntime::velocityLayerStrengthForTrack (int trackIndex) const
{
    if (trackIndex < 0 || trackIndex >= static_cast<int> (trackVelocityLayerStrengths_.size()))
        return defaultVelocityLayerStrength;

    return trackVelocityLayerStrengths_[static_cast<std::size_t> (trackIndex)];
}

void AppRuntime::setVelocityLayerStrengthForTrack (int trackIndex, float strength)
{
    if (trackIndex < 0)
        return;

    if (trackIndex >= static_cast<int> (trackVelocityLayerStrengths_.size()))
        trackVelocityLayerStrengths_.resize (static_cast<std::size_t> (trackIndex + 1),
                                             defaultVelocityLayerStrength);

    trackVelocityLayerStrengths_[static_cast<std::size_t> (trackIndex)]
        = juce::jlimit (0.0f, 1.0f, strength);
}

int AppRuntime::keySwitchFor (Articulation articulation) const
{
    return articulationMapper_.keySwitchFor (articulation).value_or (-1);
}

void AppRuntime::setKeySwitch (Articulation articulation, int midiNote)
{
    articulationMapper_.keySwitches().set (articulation, juce::jlimit (0, 127, midiNote));
}

std::vector<int> AppRuntime::velocityLayerBoundaries() const
{
    return articulationMapper_.velocityLayers().boundaries();
}

void AppRuntime::setVelocityLayerBoundaries (std::vector<int> boundaries)
{
    articulationMapper_.velocityLayers().setBoundaries (std::move (boundaries));
}

int AppRuntime::velocityLayerFor (int velocity) const
{
    return articulationMapper_.velocityLayerFor (velocity);
}

Articulation AppRuntime::trackArticulation (int trackIndex) const
{
    if (trackIndex < 0 || trackIndex >= static_cast<int> (trackArticulations_.size()))
        return Articulation::Sustain;

    return trackArticulations_[static_cast<std::size_t> (trackIndex)];
}

bool AppRuntime::deleteTake (const juce::String& id)
{
    if (bridge_ == nullptr || id.isEmpty())
        return false;

    for (int trackIndex = 0; trackIndex < bridge_->numTracks(); ++trackIndex)
    {
        if (auto* track = bridge_->track (trackIndex))
            for (auto* clip : track->getClips())
                if (clip != nullptr && clip->itemID.toString() == id)
                {
                    clip->removeFromParent();
                    return true;
                }
    }

    return false;
}

void AppRuntime::readLevels (std::vector<float>& out) const
{
    if (bridge_ != nullptr)
        bridge_->readLevels (out);
    else
        out.clear();
}

void AppRuntime::play()
{
    if (edit_ != nullptr)
        edit_->getTransport().playFromStart (false);
}

void AppRuntime::stop()
{
    if (edit_ != nullptr)
        edit_->getTransport().stop (false, false);

    allNotesOff();
}

void AppRuntime::allNotesOff()
{
    if (bridge_ != nullptr)
        bridge_->allNotesOff();
}

void AppRuntime::record()
{
    if (edit_ != nullptr)
        edit_->getTransport().record (false);
}

bool AppRuntime::isPlaying() const
{
    return edit_ != nullptr && edit_->getTransport().isPlaying();
}

bool AppRuntime::isRecording() const
{
    return edit_ != nullptr && edit_->getTransport().isRecording();
}

void AppRuntime::setPunchEnabled (bool enabled)
{
    if (edit_ != nullptr)
        edit_->recordingPunchInOut = enabled;
}

bool AppRuntime::isPunchEnabled() const
{
    return edit_ != nullptr && edit_->recordingPunchInOut.get();
}

bool AppRuntime::setPunchRangeBeats (double startBeats, double endBeats)
{
    if (edit_ == nullptr || ! std::isfinite (startBeats) || ! std::isfinite (endBeats)
        || startBeats < 0.0 || endBeats <= startBeats)
        return false;

    const auto start = edit_->tempoSequence.toTime (
        tracktion::BeatPosition::fromBeats (startBeats));
    const auto end = edit_->tempoSequence.toTime (
        tracktion::BeatPosition::fromBeats (endBeats));

    TransportController transport (*edit_);
    return transport.setPunchRangeSeconds (start.inSeconds(), end.inSeconds());
}

double AppRuntime::punchStartBeats() const
{
    if (edit_ == nullptr)
        return 0.0;

    return edit_->tempoSequence.toBeats (
        edit_->getTransport().getLoopRange().getStart()).inBeats();
}

double AppRuntime::punchEndBeats() const
{
    if (edit_ == nullptr)
        return 0.0;

    return edit_->tempoSequence.toBeats (
        edit_->getTransport().getLoopRange().getEnd()).inBeats();
}

void AppRuntime::setCountInMode (CountInMode mode)
{
    if (edit_ != nullptr)
    {
        TransportController transport (*edit_);
        transport.setCountInMode (mode);
    }
}

CountInMode AppRuntime::countInMode() const
{
    if (edit_ == nullptr)
        return CountInMode::None;

    TransportController transport (*edit_);
    return transport.countInMode();
}

void AppRuntime::setTempoBpm (double bpm)
{
    if (edit_ == nullptr)
        return;

    TransportController transport (*edit_);
    transport.setTempoBpm (bpm);
}

double AppRuntime::tempoBpm() const
{
    if (edit_ == nullptr)
        return 120.0;

    TransportController transport (*edit_);
    return transport.tempoBpm();
}

double AppRuntime::positionBeats() const
{
    if (edit_ == nullptr)
        return 0.0;

    return edit_->tempoSequence.toBeats (edit_->getTransport().getPosition()).inBeats();
}

double AppRuntime::positionSeconds() const
{
    if (edit_ == nullptr)
        return 0.0;

    return edit_->getTransport().getPosition().inSeconds();
}

void AppRuntime::setMetronomeEnabled (bool enabled)
{
    if (edit_ != nullptr)
        edit_->clickTrackEnabled = enabled;
}

bool AppRuntime::isMetronomeEnabled() const
{
    return edit_ != nullptr && edit_->clickTrackEnabled.get();
}

void AppRuntime::setMetronomeVolume (float gain)
{
    if (edit_ == nullptr)
        return;

    TransportController transport (*edit_);
    transport.setMetronomeVolume (gain);
}

float AppRuntime::metronomeVolume() const
{
    if (edit_ == nullptr)
        return 0.6f;

    TransportController transport (*edit_);
    return transport.metronomeVolume();
}

void AppRuntime::setMetronomeEmphasis (bool enabled)
{
    if (edit_ == nullptr)
        return;

    TransportController transport (*edit_);
    transport.setMetronomeEmphasis (enabled);
}

bool AppRuntime::metronomeEmphasis() const
{
    if (edit_ == nullptr)
        return false;

    TransportController transport (*edit_);
    return transport.metronomeEmphasis();
}

void AppRuntime::setMetronomeRecordingOnly (bool enabled)
{
    if (edit_ == nullptr)
        return;

    TransportController transport (*edit_);
    transport.setMetronomeRecordingOnly (enabled);
}

bool AppRuntime::metronomeRecordingOnly() const
{
    if (edit_ == nullptr)
        return false;

    TransportController transport (*edit_);
    return transport.metronomeRecordingOnly();
}

void AppRuntime::setMetronomeOutputDevice (const juce::String& deviceName)
{
    if (edit_ == nullptr)
        return;

    TransportController transport (*edit_);
    transport.setMetronomeOutputDevice (deviceName);
}

juce::String AppRuntime::metronomeOutputDevice() const
{
    if (edit_ == nullptr)
        return {};

    TransportController transport (*edit_);
    return transport.metronomeOutputDevice();
}

bool AppRuntime::isMetronomeOutputDefault() const
{
    if (edit_ == nullptr)
        return true;

    TransportController transport (*edit_);
    return transport.isMetronomeOutputDefault();
}

std::vector<juce::String> AppRuntime::metronomeOutputDevices() const
{
    std::vector<juce::String> result;

    if (engineCtx_ == nullptr || engineCtx_->engine() == nullptr)
        return result;

    auto& deviceManager = engineCtx_->engine()->getDeviceManager();

    for (int index = 0; index < deviceManager.getNumOutputDevices(); ++index)
        if (auto* device = deviceManager.getOutputDeviceAt (index))
            result.push_back (device->getName());

    return result;
}

bool AppRuntime::setTimeSignature (int numerator, int denominator)
{
    if (edit_ == nullptr)
        return false;

    TransportController transport (*edit_);
    return transport.setTimeSignature (numerator, denominator);
}

int AppRuntime::timeSignatureNumerator() const
{
    if (edit_ == nullptr)
        return 4;

    TransportController transport (*edit_);
    return transport.timeSignatureNumerator();
}

int AppRuntime::timeSignatureDenominator() const
{
    if (edit_ == nullptr)
        return 4;

    TransportController transport (*edit_);
    return transport.timeSignatureDenominator();
}

} // namespace prw
