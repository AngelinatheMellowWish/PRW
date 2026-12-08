// SPDX-License-Identifier: AGPL-3.0-or-later
#include "UI/Localisation.h"

#include <map>

namespace prw {

namespace {

Language activeLanguage = Language::English;
std::map<juce::String, juce::String> translations;

juce::File findTranslationFile (const juce::String& code)
{
    const auto executable = juce::File::getSpecialLocation (juce::File::currentExecutableFile)
                                .getParentDirectory();
    const juce::File candidates[] = {
        executable.getChildFile ("i18n").getChildFile (code + ".json"),
        executable.getChildFile ("Assets").getChildFile ("i18n").getChildFile (code + ".json")
    };

    for (const auto& candidate : candidates)
        if (candidate.existsAsFile())
            return candidate;

   #ifdef PRW_DEV_ASSETS_DIR
    const auto development = juce::File (PRW_DEV_ASSETS_DIR)
                                 .getParentDirectory()
                                 .getChildFile ("i18n")
                                 .getChildFile (code + ".json");

    if (development.existsAsFile())
        return development;
   #endif

    return {};
}

void loadTranslations()
{
    loadTranslationsFrom (findTranslationFile ("zh"));
}

} // namespace

bool loadTranslationsFrom (const juce::File& file)
{
    translations.clear();

    if (! file.existsAsFile())
        return false;

    const auto parsed = juce::JSON::parse (file.loadFileAsString());
    const auto* root = parsed.getDynamicObject();

    if (root == nullptr)
        return false;

    for (const auto& property : root->getProperties())
        translations[property.name.toString()] = property.value.toString();

    return ! translations.empty();
}

Language currentLanguage()
{
    return activeLanguage;
}

void setLanguage (Language language)
{
    activeLanguage = language;

    if (language == Language::Chinese)
        loadTranslations();
    else
        translations.clear();
}

juce::String tr (const juce::String& english)
{
    if (activeLanguage != Language::Chinese)
        return english;

    const auto found = translations.find (english);

    return found != translations.end() ? found->second : english;
}

} // namespace prw
