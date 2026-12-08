// SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once
#include <array>
#include <optional>
#include <juce_core/juce_core.h>

namespace prw {

enum class LogicalDrum {
    Kick, Snare, Clap, ClosedHat, PedalHat, OpenHat,
    LowTom, MidTom, HighTom, Crash, Ride, Rimshot, Cowbell, Count
};

class DrumKitMap {
public:
    DrumKitMap();

    /** Current MIDI note for the drum. */
    [[nodiscard]] int noteFor (LogicalDrum drum) const;

    /** First drum (by enum order) mapped to the given MIDI note, or nullopt. */
    [[nodiscard]] std::optional<LogicalDrum> drumFor (int midiNote) const;

    /**
        Sets a custom note for the drum. Out-of-range notes are clamped into
        0..127 (rather than ignored or rejected).
    */
    void setNote (LogicalDrum drum, int midiNote);

    /** Reverts the drum to its General MIDI default note. */
    void clearOverride (LogicalDrum drum);

    /**
        Serialises the overrides as { "overrides": { "Kick": 35, ... } }.
        Only drums that differ from their GM default (via setNote) are emitted.
    */
    [[nodiscard]] juce::var toJson() const;

    /**
        Rebuilds a map from JSON. Accepts either the wrapped form produced by
        toJson() or a flat name-to-note object (e.g. { "Kick": 35 }). Unknown
        drum names and invalid notes are ignored. An "overrides" property that
        is not an object is treated as absent, so parsing falls back to the
        flat form.

        Note the intentional asymmetry: setNote() clamps out-of-range notes,
        whereas fromJson() rejects them (leaving the GM default in place).
    */
    static DrumKitMap fromJson (const juce::var& json);

    [[nodiscard]] static int gmDefaultNote (LogicalDrum drum);

    /** Stable name used for serialisation, or an empty string for an invalid drum. */
    [[nodiscard]] static juce::String nameFor (LogicalDrum drum);

    /** Resolves a stable name to a drum, or nullopt when the name is unknown. */
    [[nodiscard]] static std::optional<LogicalDrum> drumFromName (const juce::String& name);

private:
    std::array<int, (size_t) LogicalDrum::Count> notes_{};
    std::array<bool, (size_t) LogicalDrum::Count> overridden_{};
};

} // namespace prw
