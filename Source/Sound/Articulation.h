// SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include <optional>

#include <juce_core/juce_core.h>

namespace prw {

enum class Articulation {
    Sustain,
    Legato,
    Staccato,
    Pizzicato,
    Tremolo
};

inline juce::String articulationName (Articulation articulation)
{
    switch (articulation)
    {
        case Articulation::Sustain:   return "Sustain";
        case Articulation::Legato:    return "Legato";
        case Articulation::Staccato:  return "Staccato";
        case Articulation::Pizzicato: return "Pizzicato";
        case Articulation::Tremolo:   return "Tremolo";
    }

    return "Sustain";
}

inline std::optional<Articulation> articulationFromName (const juce::String& name)
{
    const auto trimmed = name.trim();

    for (const auto articulation : { Articulation::Sustain, Articulation::Legato,
                                     Articulation::Staccato, Articulation::Pizzicato,
                                     Articulation::Tremolo })
    {
        if (trimmed.equalsIgnoreCase (articulationName (articulation)))
            return articulation;
    }

    return std::nullopt;
}

} // namespace prw
