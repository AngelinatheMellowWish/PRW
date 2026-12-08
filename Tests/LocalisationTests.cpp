// SPDX-License-Identifier: AGPL-3.0-or-later
#include "UI/Localisation.h"

#include <catch2/catch_test_macros.hpp>

namespace {

juce::File translationFile()
{
    return juce::File (PRW_ASSETS_DIR).getParentDirectory()
        .getChildFile ("i18n")
        .getChildFile ("zh.json");
}

juce::var loadTranslationRoot()
{
    const auto file = translationFile();
    return file.existsAsFile() ? juce::JSON::parse (file.loadFileAsString()) : juce::var();
}

} // namespace

TEST_CASE ("Chinese translations load and apply", "[localisation]")
{
    const auto root = loadTranslationRoot();
    REQUIRE (root.isObject());

    prw::setLanguage (prw::Language::English);
    REQUIRE (prw::tr ("Play") == "Play");

    prw::setLanguage (prw::Language::Chinese);
    REQUIRE (prw::loadTranslationsFrom (translationFile()));

    const auto* object = root.getDynamicObject();
    REQUIRE (object != nullptr);

    int translated = 0;

    for (const auto& key : { "Play", "Arrangement", "Cancel", "Instrument", "Export",
                             "Audio engine is not available", "Project: ",
                             "Bar %d | Beat %.2f | %02d:%05.2f | %.0f BPM" })
    {
        const auto expected = object->getProperty (key).toString();
        INFO ("key: " << key);
        REQUIRE (expected.isNotEmpty());
        REQUIRE (prw::tr (key) == expected);

        if (expected != juce::String (key))
            ++translated;
    }

    REQUIRE (translated > 0);

    REQUIRE (prw::tr ("This key is not translated") == "This key is not translated");

    prw::setLanguage (prw::Language::English);
}

TEST_CASE ("Translation file only contains non-empty values", "[localisation]")
{
    const auto file = translationFile();
    REQUIRE (file.existsAsFile());

    const auto parsed = juce::JSON::parse (file.loadFileAsString());
    const auto* root = parsed.getDynamicObject();
    REQUIRE (root != nullptr);

    REQUIRE (root->getProperties().size() >= 100);

    for (const auto& property : root->getProperties())
    {
        const auto key = property.name.toString();
        const auto value = property.value.toString();
        INFO ("key: " << key);
        REQUIRE (key.isNotEmpty());
        REQUIRE (value.isNotEmpty());
    }
}
