// SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include <cstdint>

#include "Pattern/Pattern.h"
#include "Pattern/SectionProvider.h"
#include "Pattern/VirtualDrummer.h"

namespace prw {

struct AutoDrumRegionConfig {
    juce::String id;
    juce::String trackId;
    double startBeat = 0.0;
    double endBeat = 0.0;
    DrumStyle style = DrumStyle::Rock;
    double intensity = 0.7;
    double complexity = 0.5;
    double fillAmount = 0.0;
    int stepsPerBeat = 4;
    int beatsPerBar = 4;
    juce::String drummerPreset;
    std::uint32_t seed = 0;
    bool locked = false;
};

/**
    A section-driven auto-drum region. regenerate() renders the configured
    beat range through VirtualDrummer; when locked it refuses to overwrite the
    cached Pattern, so a user can edit the generated MIDI without losing it.
*/
class AutoDrumRegion {
public:
    AutoDrumRegion() = default;
    explicit AutoDrumRegion (const AutoDrumRegionConfig& config);

    const AutoDrumRegionConfig& config() const;
    void setConfig (const AutoDrumRegionConfig& config);
    void setLocked (bool locked);
    bool isLocked() const;

    /** Returns false (and keeps the current pattern) while locked. */
    bool regenerate (const SectionProvider& sections);

    const Pattern& pattern() const;

    juce::var toJson() const;
    static AutoDrumRegion fromJson (const juce::var& json);

private:
    AutoDrumRegionConfig config_;
    Pattern pattern_;
};

} // namespace prw
