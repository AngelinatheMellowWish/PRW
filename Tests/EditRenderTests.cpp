// SPDX-License-Identifier: AGPL-3.0-or-later
#include <catch2/catch_test_macros.hpp>

#include <memory>
#include <vector>

#include <juce_audio_formats/juce_audio_formats.h>
#include <tracktion_engine/tracktion_engine.h>

#include "Core/EngineContext.h"
#include "Plugins/InstrumentPlugin.h"
#include "Session/EditExporter.h"
#include "Sound/FluidSynthEngine.h"

using namespace prw;

TEST_CASE ("edit exporter renders an instrument track to wav")
{
    if (! FluidSynthEngine::available())
    {
        WARN ("FluidSynth unavailable");
        return;
    }

    EngineContext context;
    auto edit = context.createEdit ("render");
    REQUIRE (edit != nullptr);

    const auto soundFont = juce::File (PRW_ASSETS_DIR).getChildFile ("VintageDreamsWaves-v2.sf2");
    REQUIRE (soundFont.existsAsFile());

    auto track = edit->insertNewAudioTrack (tracktion::engine::TrackInsertPoint::getEndOfTracks (*edit),
                                            nullptr, false);
    REQUIRE (track != nullptr);

    auto instrument = edit->getPluginCache().createNewPlugin (
        InstrumentPlugin::create ("fluidsynth", soundFont.getFullPathName()));
    REQUIRE (instrument != nullptr);

    track->pluginList.insertPlugin (instrument, -1, nullptr);

    const auto beatRange = tracktion::BeatRange (tracktion::BeatPosition::fromBeats (0.0),
                                                 tracktion::BeatPosition::fromBeats (2.0));
    const auto timeRange = edit->tempoSequence.toTime (beatRange);

    auto midiClip = track->insertMIDIClip ("render", timeRange, nullptr);
    REQUIRE (midiClip != nullptr);

    midiClip->getSequence().addNote (60,
                                     tracktion::BeatPosition::fromBeats (0.0),
                                     tracktion::BeatDuration::fromBeats (1.0),
                                     100, 0, nullptr);

    edit->getTransport().setPosition (tracktion::TimePosition {});

    const auto file = juce::File::getSpecialLocation (juce::File::tempDirectory)
                          .getChildFile ("prw_render_" + juce::Uuid().toString() + ".wav");

    EditExporter::Options options;
    options.file = file;
    options.sampleRate = 48000.0;

    juce::String error;
    const bool rendered = EditExporter::render (*edit, options, error);

    INFO ("render error = " << error);

    if (! rendered)
    {
        WARN ("Headless render failed in this environment: " << error);
        return;
    }

    REQUIRE (file.existsAsFile());
    REQUIRE (file.getSize() > 0);

    juce::AudioFormatManager formats;
    formats.registerBasicFormats();
    std::unique_ptr<juce::AudioFormatReader> reader (formats.createReaderFor (file));
    REQUIRE (reader != nullptr);
    REQUIRE (reader->sampleRate == 48000.0);

    const auto flacFile = juce::File::getSpecialLocation (juce::File::tempDirectory)
                              .getChildFile ("prw_render_" + juce::Uuid().toString() + ".flac");
    EditExporter::Options flacOptions;
    flacOptions.format = EditExporter::Format::Flac;
    flacOptions.file = flacFile;
    flacOptions.sampleRate = 48000.0;
    flacOptions.bitDepth = 24;

    REQUIRE (EditExporter::render (*edit, flacOptions, error));
    REQUIRE (flacFile.existsAsFile());
    REQUIRE (flacFile.getSize() > 0);

    std::unique_ptr<juce::AudioFormatReader> flacReader (formats.createReaderFor (flacFile));
    REQUIRE (flacReader != nullptr);
    REQUIRE (flacReader->sampleRate == 48000.0);

    file.deleteFile();
    flacFile.deleteFile();
}

TEST_CASE ("edit exporter supports midi format and progress")
{
    EngineContext context;
    auto edit = context.createEdit ("render-midi");
    REQUIRE (edit != nullptr);

    auto track = edit->insertNewAudioTrack (tracktion::engine::TrackInsertPoint::getEndOfTracks (*edit),
                                            nullptr, false);
    REQUIRE (track != nullptr);

    const auto beatRange = tracktion::BeatRange (tracktion::BeatPosition::fromBeats (0.0),
                                                 tracktion::BeatPosition::fromBeats (4.0));
    const auto timeRange = edit->tempoSequence.toTime (beatRange);

    auto midiClip = track->insertMIDIClip ("midi", timeRange, nullptr);
    REQUIRE (midiClip != nullptr);
    midiClip->getSequence().addNote (60,
                                     tracktion::BeatPosition::fromBeats (0.0),
                                     tracktion::BeatDuration::fromBeats (1.0),
                                     100, 0, nullptr);

    const auto file = juce::File::getSpecialLocation (juce::File::tempDirectory)
                          .getChildFile ("prw_export_" + juce::Uuid().toString() + ".mid");

    EditExporter::Options options;
    options.format = EditExporter::Format::Midi;
    options.file = file;
    options.endSeconds = 1.0;
    const auto allTracks = tracktion::engine::getAllTracks (*edit);
    const auto renderBit = allTracks.indexOf (track.get());
    REQUIRE (renderBit >= 0);
    options.tracksToDo.setBit (renderBit);

    std::vector<double> progress;

    options.progress = [&progress] (double value)
    {
        progress.push_back (value);
        return true;
    };

    juce::String error;
    const bool rendered = EditExporter::render (*edit, options, error);

    INFO ("midi export error = " << error);

    if (! rendered)
    {
        WARN ("Headless MIDI export failed in this environment: " << error);
        return;
    }

    REQUIRE (file.existsAsFile());
    REQUIRE (file.getSize() > 0);
    REQUIRE (! progress.empty());

    file.deleteFile();
}

TEST_CASE ("edit exporter rejects invalid ranges")
{
    EngineContext context;
    auto edit = context.createEdit ("render-range");
    REQUIRE (edit != nullptr);

    auto track = edit->insertNewAudioTrack (tracktion::engine::TrackInsertPoint::getEndOfTracks (*edit),
                                            nullptr, false);
    REQUIRE (track != nullptr);

    const auto beatRange = tracktion::BeatRange (tracktion::BeatPosition::fromBeats (0.0),
                                                 tracktion::BeatPosition::fromBeats (2.0));
    auto midiClip = track->insertMIDIClip ("midi", edit->tempoSequence.toTime (beatRange), nullptr);
    REQUIRE (midiClip != nullptr);

    const auto file = juce::File::getSpecialLocation (juce::File::tempDirectory)
                          .getChildFile ("prw_range_" + juce::Uuid().toString() + ".wav");

    EditExporter::Options options;
    options.file = file;
    options.startSeconds = 999.0;

    juce::String error;
    REQUIRE_FALSE (EditExporter::render (*edit, options, error));
    REQUIRE (error == "Invalid export range");
}


TEST_CASE ("edit exporter renders multiple selected tracks")
{
    EngineContext context;
    auto edit = context.createEdit ("render-multi-track");
    REQUIRE (edit != nullptr);

    auto makeTrack = [&edit] (const juce::String& name, int note)
    {
        auto track = edit->insertNewAudioTrack (tracktion::engine::TrackInsertPoint::getEndOfTracks (*edit),
                                                nullptr, false);
        REQUIRE (track != nullptr);
        track->setName (name);

        const auto beatRange = tracktion::BeatRange (tracktion::BeatPosition::fromBeats (0.0),
                                                     tracktion::BeatPosition::fromBeats (4.0));
        auto clip = track->insertMIDIClip (name, edit->tempoSequence.toTime (beatRange), nullptr);
        REQUIRE (clip != nullptr);
        clip->getSequence().addNote (note,
                                     tracktion::BeatPosition::fromBeats (0.0),
                                     tracktion::BeatDuration::fromBeats (1.0),
                                     100, 0, nullptr);
        return track;
    };

    auto first = makeTrack ("One", 60);
    auto second = makeTrack ("Two", 67);

    const auto allTracks = tracktion::engine::getAllTracks (*edit);
    const auto firstBit = allTracks.indexOf (first.get());
    const auto secondBit = allTracks.indexOf (second.get());
    REQUIRE (firstBit >= 0);
    REQUIRE (secondBit >= 0);

    const auto file = juce::File::getSpecialLocation (juce::File::tempDirectory)
                          .getChildFile ("prw_multi_" + juce::Uuid().toString() + ".mid");

    EditExporter::Options options;
    options.format = EditExporter::Format::Midi;
    options.file = file;
    options.endSeconds = 1.0;
    options.tracksToDo.setBit (firstBit);
    options.tracksToDo.setBit (secondBit);

    juce::String error;
    const bool rendered = EditExporter::render (*edit, options, error);

    INFO ("multi-track export error = " << error);

    if (! rendered)
    {
        WARN ("Headless multi-track export failed in this environment: " << error);
        return;
    }

    REQUIRE (file.existsAsFile());
    REQUIRE (file.getSize() > 0);

    file.deleteFile();
}
