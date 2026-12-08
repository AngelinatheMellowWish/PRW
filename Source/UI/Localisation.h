// SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include <juce_core/juce_core.h>

namespace prw {

enum class Language {
    English,
    Chinese
};

Language currentLanguage();
void setLanguage (Language language);

bool loadTranslationsFrom (const juce::File& file);

juce::String tr (const juce::String& english);

} // namespace prw
