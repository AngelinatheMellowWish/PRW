// SPDX-License-Identifier: AGPL-3.0-or-later
#include <catch2/catch_approx.hpp>
#include <catch2/catch_test_macros.hpp>

#include <juce_core/juce_core.h>
#include <juce_cryptography/juce_cryptography.h>

#include "Session/MidiImporter.h"

using namespace prw;
using Catch::Approx;

namespace {

juce::File examplesDirectory()
{
    return juce::File (PRW_ASSETS_DIR).getParentDirectory().getChildFile ("examples");
}

juce::String sha256Of (const juce::File& file)
{
    return juce::SHA256 (file).toHexString();
}

} // namespace

TEST_CASE ("example MIDI manifest and hashes match")
{
    const auto directory = examplesDirectory();
    const auto manifestFile = directory.getChildFile ("manifest.json");
    REQUIRE (manifestFile.existsAsFile());

    const auto parsed = juce::JSON::parse (manifestFile.loadFileAsString());
    const auto* root = parsed.getDynamicObject();
    REQUIRE (root != nullptr);

    const auto* entries = root->getProperty ("examples").getArray();
    REQUIRE (entries != nullptr);
    REQUIRE (entries->size() >= 2);

    for (const auto& value : *entries)
    {
        const auto* entry = value.getDynamicObject();
        REQUIRE (entry != nullptr);

        const auto fileName = entry->getProperty ("file").toString();
        const auto sourceName = entry->getProperty ("sourceFile").toString();
        REQUIRE (fileName.isNotEmpty());
        REQUIRE (sourceName.isNotEmpty());

        const auto file = directory.getChildFile (fileName);
        const auto source = directory.getChildFile (sourceName);
        REQUIRE (file.existsAsFile());
        REQUIRE (source.existsAsFile());

        REQUIRE (entry->getProperty ("title").toString().isNotEmpty());
        REQUIRE (entry->getProperty ("composer").toString().isNotEmpty());
        REQUIRE (entry->getProperty ("license").toString().containsIgnoreCase ("PDMX"));

        REQUIRE (sha256Of (file).equalsIgnoreCase (entry->getProperty ("sha256").toString()));
        REQUIRE (sha256Of (source).equalsIgnoreCase (
            entry->getProperty ("sourceSha256").toString()));

        juce::String error;
        const auto imported = MidiImporter::parse (file, error);
        INFO (fileName << " midi import error=" << error);
        REQUIRE (imported.has_value());
        REQUIRE (imported->lengthBeats > 0.0);
    }
}

TEST_CASE ("example MIDI files cover the complete movements")
{
    const auto directory = examplesDirectory();
    juce::String error;

    const auto winter = MidiImporter::parse (directory.getChildFile ("winter.mid"), error);
    INFO ("winter error=" << error);
    REQUIRE (winter.has_value());
    REQUIRE (winter->tempoBpm == Approx (68.0).epsilon (0.2));
    REQUIRE (winter->tracks.size() >= 8);
    REQUIRE (winter->lengthBeats > 240.0);
    REQUIRE (winter->lengthBeats < 260.0);

    int harpsichords = 0;

    for (const auto& track : winter->tracks)
    {
        if (track.name.containsIgnoreCase ("harpsichord"))
        {
            REQUIRE (track.program == 6);
            ++harpsichords;
        }
    }

    REQUIRE (harpsichords == 2);

    const auto ruslan = MidiImporter::parse (directory.getChildFile ("ruslan.mid"), error);
    INFO ("ruslan error=" << error);
    REQUIRE (ruslan.has_value());
    REQUIRE (ruslan->tempoBpm == Approx (280.0).epsilon (0.2));
    REQUIRE (ruslan->tracks.size() >= 17);
    REQUIRE (ruslan->lengthBeats > 1500.0);
}
