// SPDX-License-Identifier: AGPL-3.0-or-later
#include <catch2/catch_test_macros.hpp>

#include <juce_core/juce_core.h>

#include "Sound/StringCatalog.h"

using namespace prw;

namespace {

juce::File catalogFile()
{
    return juce::File (PRW_ASSETS_DIR).getParentDirectory()
        .getChildFile ("soundfonts").getChildFile ("catalog.json");
}

} // namespace

TEST_CASE ("string catalog loads the asset catalog")
{
    const auto file = catalogFile();
    REQUIRE (file.existsAsFile());

    juce::String error;
    const auto catalog = StringCatalog::fromFile (file, error);

    INFO ("error = " << error);
    REQUIRE (error.isEmpty());
    REQUIRE (catalog.entries().size() >= 4);

    for (const auto& entry : catalog.entries())
    {
        REQUIRE (entry.id.isNotEmpty());
        REQUIRE (entry.family.isNotEmpty());
        REQUIRE (entry.license.isNotEmpty());
    }

    REQUIRE (catalog.hasAllFamilies());
}

TEST_CASE ("string catalog gates non-redistributable entries in release")
{
    juce::String error;
    const auto catalog = StringCatalog::fromFile (catalogFile(), error);
    REQUIRE (error.isEmpty());

    const auto releaseEntries = catalog.availableForLoading (true);
    const auto developmentEntries = catalog.availableForLoading (false);

    REQUIRE (releaseEntries.size() < developmentEntries.size());
    REQUIRE (developmentEntries.size() == catalog.entries().size());

    for (const auto& entry : releaseEntries)
        REQUIRE (entry.redistributable);
}

TEST_CASE ("string catalog filters by family and finds entries")
{
    juce::String error;
    const auto catalog = StringCatalog::fromFile (catalogFile(), error);
    REQUIRE (error.isEmpty());

    for (const auto family : { "Orchestral", "Plucked", "Keyboard", "Chinese" })
        REQUIRE_FALSE (catalog.entriesInFamily (family).empty());

    REQUIRE (catalog.find ("sonatina-orchestral-strings") != nullptr);
    REQUIRE (catalog.find ("does-not-exist") == nullptr);

    const auto* erhu = catalog.find ("aliexpress-erhu-long");
    REQUIRE (erhu != nullptr);
    REQUIRE (erhu->family == "Chinese");
    REQUIRE (erhu->path.endsWithIgnoreCase ("02-erhu_long.sfz"));
}

TEST_CASE ("string catalog rejects a missing file")
{
    juce::String error;
    const auto catalog = StringCatalog::fromFile (
        juce::File::getSpecialLocation (juce::File::tempDirectory)
            .getChildFile ("prw-missing-catalog.json"),
        error);

    REQUIRE (catalog.entries().empty());
    REQUIRE (error.isNotEmpty());
}

TEST_CASE ("string catalog reads optional and sha256 metadata")
{
    const auto file = juce::File::getSpecialLocation (juce::File::tempDirectory)
                          .getChildFile ("prw-catalog-" + juce::Uuid().toString() + ".json");
    file.replaceWithText (
        R"({"entries":[{"id":"synth-test","name":"Synth Test","family":"Synth","engine":"FluidSynth","path":"soundfonts/synth/test.sf2","bank":0,"preset":0,"license":"CC0-1.0","redistributable":true,"optional":true,"sha256":"ABCDEF","sourceUrl":"https://example.com"}]})");

    juce::String error;
    const auto catalog = StringCatalog::fromFile (file, error);
    file.deleteFile();

    REQUIRE (error.isEmpty());
    REQUIRE (catalog.entries().size() == 1);

    const auto& entry = catalog.entries().front();
    REQUIRE (entry.optional);
    REQUIRE (entry.sha256 == "ABCDEF");
    REQUIRE (entry.redistributable);

    juce::Array<juce::var> entries;
    entries.add (entry.toJson());
    auto* root = new juce::DynamicObject();
    root->setProperty ("entries", entries);
    const auto restored = StringCatalog::fromJson (juce::var (root));
    REQUIRE (restored.entries().size() == 1);
    REQUIRE (restored.entries().front().optional);
    REQUIRE (restored.entries().front().sha256 == "ABCDEF");
}
