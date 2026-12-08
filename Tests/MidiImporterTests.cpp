// SPDX-License-Identifier: AGPL-3.0-or-later
#include <catch2/catch_approx.hpp>
#include <catch2/catch_test_macros.hpp>

#include <juce_core/juce_core.h>

#include "Session/MidiImporter.h"

using namespace prw;
using Catch::Approx;

namespace {

juce::File examplesDirectory()
{
    return juce::File (PRW_ASSETS_DIR).getParentDirectory().getChildFile ("examples");
}

juce::File writeMidiFile (const juce::MidiFile& midi, const juce::String& name)
{
    auto file = juce::File::getSpecialLocation (juce::File::tempDirectory).getChildFile (name);
    file.deleteFile();

    juce::FileOutputStream out (file);
    REQUIRE (out.openedOk());
    REQUIRE (midi.writeTo (out));
    out.flush();
    return file;
}

const ImportedMidiTrack* findTrack (const ImportedMidi& midi, int channel, int program)
{
    for (const auto& track : midi.tracks)
    {
        if (track.channel == channel && track.program == program)
            return &track;
    }

    return nullptr;
}

} // namespace

TEST_CASE ("midi importer parses bundled example arrangements")
{
    for (const auto* name : { "winter.mid", "ruslan.mid" })
    {
        const auto file = examplesDirectory().getChildFile (name);
        REQUIRE (file.existsAsFile());

        juce::String error;
        const auto imported = MidiImporter::parse (file, error);

        INFO (name << " error=" << error);
        REQUIRE (imported.has_value());
        REQUIRE_FALSE (imported->tracks.empty());
        REQUIRE (imported->lengthBeats > 0.0);

        const auto expectedTempo = juce::String (name) == "winter.mid" ? 68.0 : 280.0;
        REQUIRE (imported->tempoBpm == Approx (expectedTempo).epsilon (0.2));

        int noteCount = 0;

        for (const auto& track : imported->tracks)
        {
            REQUIRE (track.name.isNotEmpty());
            REQUIRE_FALSE (track.notes.empty());
            noteCount += static_cast<int> (track.notes.size());
        }

        REQUIRE (noteCount > 2500);
    }
}

TEST_CASE ("midi importer rejects missing and invalid files")
{
    juce::String error;
    REQUIRE_FALSE (MidiImporter::parse (
        juce::File::getSpecialLocation (juce::File::tempDirectory)
            .getChildFile ("prw_missing.mid"),
        error));
    REQUIRE (error.isNotEmpty());

    const auto invalid = juce::File::getSpecialLocation (juce::File::tempDirectory)
                             .getChildFile ("prw_invalid_" + juce::Uuid().toString() + ".mid");
    invalid.replaceWithText ("not a midi file");
    REQUIRE_FALSE (MidiImporter::parse (invalid, error));
    REQUIRE (error.isNotEmpty());
    invalid.deleteFile();
}

TEST_CASE ("midi importer backfills channel programs and splits by channel and program")
{
    juce::MidiFile midi;
    midi.setTicksPerQuarterNote (480);

    juce::MidiMessageSequence programs;
    programs.addEvent (juce::MidiMessage::programChange (4, 40), 0.0);

    juce::MidiMessageSequence mixed;
    mixed.addEvent (juce::MidiMessage::textMetaEvent (3, "Mixed"), 0.0);
    mixed.addEvent (juce::MidiMessage::programChange (2, 6), 0.0);
    mixed.addEvent (juce::MidiMessage::noteOn (2, 60, static_cast<juce::uint8> (100)), 0.0);
    mixed.addEvent (juce::MidiMessage::noteOff (2, 60), 480.0);
    mixed.addEvent (juce::MidiMessage::programChange (3, 48), 0.0);
    mixed.addEvent (juce::MidiMessage::noteOn (3, 67, static_cast<juce::uint8> (90)), 0.0);
    mixed.addEvent (juce::MidiMessage::noteOff (3, 67), 240.0);

    juce::MidiMessageSequence backfill;
    backfill.addEvent (juce::MidiMessage::textMetaEvent (3, "Backfill"), 0.0);
    backfill.addEvent (juce::MidiMessage::noteOn (4, 72, static_cast<juce::uint8> (80)), 0.0);
    backfill.addEvent (juce::MidiMessage::noteOff (4, 72), 480.0);

    midi.addTrack (programs);
    midi.addTrack (mixed);
    midi.addTrack (backfill);

    const auto file = writeMidiFile (midi, "prw_import_split_" + juce::Uuid().toString() + ".mid");
    juce::String error;
    const auto imported = MidiImporter::parse (file, error);
    INFO ("error=" << error);
    REQUIRE (imported.has_value());
    file.deleteFile();

    REQUIRE (imported->tracks.size() == 3);

    const auto* piano = findTrack (*imported, 2, 6);
    REQUIRE (piano != nullptr);
    REQUIRE (piano->notes.size() == 1);
    REQUIRE (piano->notes.front().pitch == 60);

    const auto* strings = findTrack (*imported, 3, 48);
    REQUIRE (strings != nullptr);
    REQUIRE (strings->notes.size() == 1);
    REQUIRE (strings->notes.front().pitch == 67);

    const auto* backfilled = findTrack (*imported, 4, 40);
    REQUIRE (backfilled != nullptr);
    REQUIRE (backfilled->notes.size() == 1);
    REQUIRE (backfilled->notes.front().pitch == 72);
}

TEST_CASE ("midi importer backfills the second winter harpsichord program")
{
    juce::String error;
    const auto imported = MidiImporter::parse (examplesDirectory().getChildFile ("winter.mid"),
                                               error);
    INFO ("error=" << error);
    REQUIRE (imported.has_value());

    int harpsichords = 0;

    for (const auto& track : imported->tracks)
    {
        if (track.name.containsIgnoreCase ("harpsichord"))
        {
            REQUIRE (track.program == 6);
            ++harpsichords;
        }
    }

    REQUIRE (harpsichords == 2);
}
