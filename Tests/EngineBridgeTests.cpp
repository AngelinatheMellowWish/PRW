// SPDX-License-Identifier: AGPL-3.0-or-later
#include <catch2/catch_approx.hpp>
#include <catch2/catch_test_macros.hpp>

#include <tracktion_engine/tracktion_engine.h>

#include "Audio/MixerModel.h"
#include "Core/EngineContext.h"
#include "Plugins/PluginScanner.h"
#include "Session/EngineBridge.h"
#include "Sound/FluidSynthEngine.h"

using namespace prw;
using Catch::Approx;

TEST_CASE ("engine bridge launches and releases a clip")
{
    EngineContext context;
    auto edit = context.createEdit ("bridge");
    REQUIRE (edit != nullptr);

    EngineBridge bridge (*edit);
    REQUIRE (bridge.numTracks() == 0);

    const auto track = bridge.ensureTrack ("Drums");
    REQUIRE (track == 0);
    REQUIRE (bridge.numTracks() == 1);

    REQUIRE (bridge.launchClip ("clip-a", track, 2.0, 4.0));
    REQUIRE (bridge.isLaunched ("clip-a"));
    REQUIRE (bridge.clipLengthBeats ("clip-a") == Approx (4.0));

    REQUIRE (bridge.stopClip ("clip-a"));
    REQUIRE_FALSE (bridge.isLaunched ("clip-a"));
    REQUIRE (bridge.clipLengthBeats ("clip-a") == Approx (-1.0));
}

TEST_CASE ("engine bridge rejects invalid clips")
{
    EngineContext context;
    auto edit = context.createEdit ("bridge");
    EngineBridge bridge (*edit);

    REQUIRE_FALSE (bridge.launchClip ("clip", 0, 0.0, 1.0));

    const auto track = bridge.ensureTrack();
    REQUIRE_FALSE (bridge.launchClip ("clip", track, 0.0, 0.0));
    REQUIRE_FALSE (bridge.launchClip ("clip", 99, 0.0, 1.0));
    REQUIRE_FALSE (bridge.stopClip ("missing"));
}

TEST_CASE ("engine bridge records a session take of expected length")
{
    EngineContext context;
    auto edit = context.createEdit ("bridge");
    EngineBridge bridge (*edit);

    const auto track = bridge.ensureTrack ("Strings");

    REQUIRE (bridge.recordSessionTake ("take-1", track, 8.0, 8.0));
    REQUIRE (bridge.isLaunched ("take-1"));
    REQUIRE (bridge.clipLengthBeats ("take-1") == Approx (8.0));
}

TEST_CASE ("engine bridge applies effect parameters")
{
    EngineContext context;
    auto edit = context.createEdit ("fx-bridge");
    REQUIRE (edit != nullptr);

    EngineBridge bridge (*edit);
    const auto track = bridge.ensureTrack ("Drums");
    REQUIRE (track >= 0);

    auto setting = makeDefaultEffectSetting ("delay");
    juce::String error;
    REQUIRE (bridge.addEffectToTrack (track, setting, error));
    REQUIRE (bridge.setEffectParameter (track, 0, "delayMs", 500.0f));
    REQUIRE (bridge.effectCount (track) == 1);
    REQUIRE_FALSE (bridge.setEffectParameter (track, 9, "delayMs", 1.0f));
}

TEST_CASE ("engine bridge reconciles effect chain changes")
{
    EngineContext context;
    auto edit = context.createEdit ("fx-chain");
    REQUIRE (edit != nullptr);

    EngineBridge bridge (*edit);
    const auto track = bridge.ensureTrack ("Drums");
    REQUIRE (track >= 0);

    MixerModel mixer;
    REQUIRE (mixer.addChannel ("drums", "Drums"));
    REQUIRE (mixer.addEffect ("drums", "eq"));
    REQUIRE (mixer.addEffect ("drums", "delay"));

    bridge.applyMixer (mixer);
    REQUIRE (bridge.effectCount (track) == 2);

    REQUIRE (mixer.moveEffect ("drums", 0, 1));
    bridge.applyMixer (mixer);
    REQUIRE (bridge.effectCount (track) == 2);

    REQUIRE (mixer.removeEffect ("drums", 0));
    bridge.applyMixer (mixer);
    REQUIRE (bridge.effectCount (track) == 1);
}

TEST_CASE ("engine bridge exposes tracks for input routing")
{
    EngineContext context;
    auto edit = context.createEdit ("input-routing");
    REQUIRE (edit != nullptr);

    EngineBridge bridge (*edit);
    REQUIRE (bridge.track (0) == nullptr);

    const auto index = bridge.ensureTrack ("MIDI");
    REQUIRE (index == 0);
    REQUIRE (bridge.track (index) != nullptr);
    REQUIRE (bridge.track (99) == nullptr);
}

TEST_CASE ("engine bridge triggers a keyswitch on an instrument track")
{
    if (! FluidSynthEngine::available())
    {
        WARN ("FluidSynth unavailable");
        return;
    }

    const auto soundFont = juce::File (PRW_ASSETS_DIR).getChildFile ("VintageDreamsWaves-v2.sf2");
    REQUIRE (soundFont.existsAsFile());

    EngineContext context;
    auto edit = context.createEdit ("keyswitch");
    REQUIRE (edit != nullptr);

    EngineBridge bridge (*edit);
    const auto track = bridge.ensureTrack ("Strings");
    REQUIRE (track >= 0);

    juce::String error;
    REQUIRE (bridge.addInstrument (track, "fluidsynth", soundFont.getFullPathName(), error));
    REQUIRE (bridge.triggerKeySwitch (track, 24));
    REQUIRE_FALSE (bridge.triggerKeySwitch (99, 24));
}

TEST_CASE ("engine bridge applies a velocity transform to pattern takes")
{
    EngineContext context;
    auto edit = context.createEdit ("velocity-transform");
    REQUIRE (edit != nullptr);

    EngineBridge bridge (*edit);
    const auto track = bridge.ensureTrack ("Strings");
    REQUIRE (track >= 0);

    bridge.setVelocityTransform ([] (int, int velocity) { return velocity / 2; });

    Pattern pattern (1, 480, 4);
    REQUIRE (pattern.addNote (0, LogicalDrum::Kick, 1.0f));
    REQUIRE (bridge.recordPatternTake (pattern, track, 0.0, 4.0, "velocity-take"));

    auto* audioTrack = bridge.track (track);
    REQUIRE (audioTrack != nullptr);

    tracktion::engine::MidiClip* midiClip = nullptr;

    for (auto* clip : audioTrack->getClips())
        if (auto* midi = dynamic_cast<tracktion::engine::MidiClip*> (clip))
            midiClip = midi;

    REQUIRE (midiClip != nullptr);

    const auto& notes = midiClip->getSequence().getNotes();
    REQUIRE (notes.size() == 1);
    REQUIRE (notes.getFirst()->getVelocity() == 63);
}

TEST_CASE ("engine bridge rejects an empty external plugin description")
{
    EngineContext context;
    auto edit = context.createEdit ("vst3-invalid");
    REQUIRE (edit != nullptr);

    EngineBridge bridge (*edit);
    const auto track = bridge.ensureTrack ("Plugins");
    REQUIRE (track >= 0);

    juce::String error;
    REQUIRE_FALSE (bridge.addExternalPlugin (track, {}, error));
    REQUIRE (error.isNotEmpty());
}

TEST_CASE ("engine bridge loads, bypasses and removes an installed VST3")
{
    const auto plugins = PluginScanner::scanDefaultLocations();

    if (plugins.empty())
    {
        WARN ("No VST3 plugins installed");
        return;
    }

    EngineContext context;
    auto edit = context.createEdit ("vst3-load");
    REQUIRE (edit != nullptr);

    EngineBridge bridge (*edit);
    const auto track = bridge.ensureTrack ("Plugins");
    REQUIRE (track >= 0);

    juce::String error;
    REQUIRE (bridge.addExternalPlugin (track, plugins.front(), error));
    REQUIRE (error.isEmpty());
    REQUIRE (bridge.externalPlugins (track).size() == 1);
    REQUIRE (bridge.externalPlugins (track).front().descriptionXml.isNotEmpty());
    REQUIRE (bridge.externalPlugins (track).front().stateXml.isNotEmpty());

    const auto stateXml = bridge.externalPlugins (track).front().stateXml;
    REQUIRE (bridge.setExternalPluginState (track, 0, stateXml, error));
    REQUIRE (error.isEmpty());

    REQUIRE_FALSE (bridge.setExternalPluginState (track, 0, "<not-valid", error));
    REQUIRE (error.isNotEmpty());

    const auto bypassed = bridge.externalPlugins (track).front().bypassed;
    REQUIRE (bridge.setExternalPluginBypass (track, 0, ! bypassed));
    REQUIRE (bridge.externalPlugins (track).front().bypassed == ! bypassed);

    REQUIRE (bridge.removeExternalPlugin (track, 0));
    REQUIRE (bridge.externalPlugins (track).empty());
}

TEST_CASE ("engine bridge moves external plugins with a track reorder")
{
    const auto plugins = PluginScanner::scanDefaultLocations();

    if (plugins.empty())
    {
        WARN ("No VST3 plugins installed; skipping plugin move test");
        return;
    }

    EngineContext context;
    auto edit = context.createEdit ("vst3-move");
    REQUIRE (edit != nullptr);

    EngineBridge bridge (*edit);
    REQUIRE (bridge.ensureTrack ("A") >= 0);
    REQUIRE (bridge.ensureTrack ("B") >= 0);

    juce::String error;
    REQUIRE (bridge.addExternalPlugin (0, plugins.front(), error));
    REQUIRE (error.isEmpty());
    REQUIRE (bridge.setExternalPluginBypass (0, 0, true));

    const auto pluginName = bridge.externalPlugins (0).front().name;
    REQUIRE (bridge.externalPlugins (1).empty());

    bridge.moveExternalPlugins (0, 1, 2);
    REQUIRE (bridge.externalPlugins (0).empty());
    REQUIRE (bridge.externalPlugins (1).size() == 1);
    REQUIRE (bridge.externalPlugins (1).front().name == pluginName);
    REQUIRE (bridge.externalPlugins (1).front().bypassed);

    bridge.moveExternalPlugins (1, 0, 2);
    REQUIRE (bridge.externalPlugins (0).size() == 1);
    REQUIRE (bridge.externalPlugins (0).front().name == pluginName);
    REQUIRE (bridge.externalPlugins (1).empty());
}

TEST_CASE ("engine bridge plugin move is safe without external plugins")
{
    EngineContext context;
    auto edit = context.createEdit ("vst3-move-empty");
    REQUIRE (edit != nullptr);

    EngineBridge bridge (*edit);
    REQUIRE (bridge.ensureTrack ("A") >= 0);
    REQUIRE (bridge.ensureTrack ("B") >= 0);

    bridge.moveExternalPlugins (0, 1, 2);
    REQUIRE (bridge.externalPlugins (0).empty());
    REQUIRE (bridge.externalPlugins (1).empty());

    bridge.moveExternalPlugins (1, 0, 2);
    REQUIRE (bridge.externalPlugins (0).empty());
    REQUIRE (bridge.externalPlugins (1).empty());
}

TEST_CASE ("engine bridge materialises arbitrary midi notes")
{
    EngineContext context;
    auto edit = context.createEdit ("midi-notes");
    REQUIRE (edit != nullptr);

    EngineBridge bridge (*edit);
    const auto track = bridge.ensureTrack ("Melody");
    REQUIRE (track >= 0);

    const std::vector<EngineBridge::MidiNoteSpec> notes {
        { 60, 0.0, 1.0, 100 },
        { 64, 1.0, 1.0, 90 },
        { 67, 2.0, 2.0, 80 },
    };

    REQUIRE (bridge.recordNotesTake (notes, track, 0.0, 4.0, "piano:0"));

    auto* audioTrack = bridge.track (track);
    REQUIRE (audioTrack != nullptr);

    tracktion::engine::MidiClip* midiClip = nullptr;

    for (auto* clip : audioTrack->getClips())
        if (auto* midi = dynamic_cast<tracktion::engine::MidiClip*> (clip))
            midiClip = midi;

    REQUIRE (midiClip != nullptr);
    REQUIRE (midiClip->getSequence().getNumNotes() == 3);

    const auto& clipNotes = midiClip->getSequence().getNotes();
    REQUIRE (clipNotes[0]->getNoteNumber() == 60);
    REQUIRE (clipNotes[0]->getVelocity() == 100);

    REQUIRE (bridge.recordNotesTake ({ { 72, 0.0, 1.0, 70 } }, track, 0.0, 4.0, "piano:0"));

    tracktion::engine::MidiClip* replacedClip = nullptr;

    for (auto* clip : audioTrack->getClips())
        if (auto* midi = dynamic_cast<tracktion::engine::MidiClip*> (clip))
            replacedClip = midi;

    REQUIRE (replacedClip != nullptr);
    REQUIRE (replacedClip->getSequence().getNumNotes() == 1);
    REQUIRE (replacedClip->getSequence().getNotes()[0]->getNoteNumber() == 72);
}

TEST_CASE ("engine bridge creates and restores a 4OSC synth")
{
    EngineContext context;
    auto edit = context.createEdit ("synth-bridge");
    REQUIRE (edit != nullptr);

    EngineBridge bridge (*edit);
    const auto track = bridge.ensureTrack ("Synth");
    REQUIRE (track >= 0);

    juce::String error;
    REQUIRE (bridge.setSynth (track, {}, error));
    const auto state = bridge.synthState (track);
    REQUIRE (state.isNotEmpty());

    const auto parameters = bridge.synthParameters (track);
    REQUIRE_FALSE (parameters.empty());
    REQUIRE (bridge.setSynthParameter (track, parameters.front().id, parameters.front().minValue));

    const auto second = bridge.ensureTrack ("Synth 2");
    REQUIRE (second >= 0);
    REQUIRE (bridge.setSynth (second, state, error));
    REQUIRE (bridge.synthState (second).isNotEmpty());

    REQUIRE (bridge.setInstrument (second, "fluidsynth", "", 0, 0, error));
    REQUIRE (bridge.synthState (second).isEmpty());
}

TEST_CASE ("engine bridge materializes and replaces arrangement clips")
{
    EngineContext context;
    auto edit = context.createEdit ("arrangement-playback");
    REQUIRE (edit != nullptr);

    EngineBridge bridge (*edit);
    const auto track = bridge.ensureTrack ("Arrangement");
    REQUIRE (track >= 0);

    EngineBridge::ArrangementClipSpec first;
    first.clipId = "arrangement:0:first";
    first.startBeat = 4.0;
    first.lengthBeats = 4.0;
    first.notes = { { 60, 0.0, 1.0, 100 }, { 64, 2.0, 1.0, 90 } };

    REQUIRE (bridge.setArrangementClips (track, { first }));

    auto countMidiClips = [&bridge, track]
    {
        int count = 0;

        if (auto* audioTrack = bridge.track (track))
            for (auto* clip : audioTrack->getClips())
                if (dynamic_cast<tracktion::engine::MidiClip*> (clip) != nullptr)
                    ++count;

        return count;
    };

    REQUIRE (countMidiClips() == 1);

    EngineBridge::ArrangementClipSpec second;
    second.clipId = "arrangement:0:second";
    second.startBeat = 8.0;
    second.lengthBeats = 2.0;
    second.notes = { { 67, 0.0, 0.5, 80 } };
    REQUIRE (bridge.setArrangementClips (track, { second }));
    REQUIRE (countMidiClips() == 1);

    REQUIRE (bridge.setArrangementClips (track, {}));
    REQUIRE (countMidiClips() == 0);
}

TEST_CASE ("engine bridge creates arrangement audio clips")
{
    EngineContext context;
    auto edit = context.createEdit ("arrangement-audio");
    REQUIRE (edit != nullptr);

    EngineBridge bridge (*edit);
    const auto track = bridge.ensureTrack ("Audio");
    REQUIRE (track >= 0);

    const auto audio = juce::File (PRW_ASSETS_DIR).getChildFile ("tone.wav");
    REQUIRE (audio.existsAsFile());

    EngineBridge::ArrangementClipSpec spec;
    spec.clipId = "arrangement:0:audio";
    spec.startBeat = 0.0;
    spec.lengthBeats = 1.0;
    spec.audioFile = audio.getFullPathName();

    REQUIRE (bridge.setArrangementClips (track, { spec }));

    auto countWaveClips = [&bridge, track]
    {
        int count = 0;

        if (auto* audioTrack = bridge.track (track))
            for (auto* clip : audioTrack->getClips())
                if (dynamic_cast<tracktion::engine::WaveAudioClip*> (clip) != nullptr)
                    ++count;

        return count;
    };

    REQUIRE (countWaveClips() == 1);
    REQUIRE (bridge.setArrangementClips (track, {}));
    REQUIRE (countWaveClips() == 0);
}
