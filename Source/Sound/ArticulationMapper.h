// SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include <cstddef>
#include <optional>
#include <utility>
#include <vector>

#include "Sound/KeySwitchMap.h"

namespace prw {

class VelocityLayerMap {
public:
    /** Upper bounds (inclusive) of each layer except the last. Sorted and deduped. */
    void setBoundaries (std::vector<int> upperBounds);
    const std::vector<int>& boundaries() const;

    int numLayers() const;
    int layerFor (int velocity) const;

    /** Inclusive velocity range covered by a layer; layer is clamped to range. */
    std::pair<int, int> layerRange (int layer) const;
    int layerLow (int layer) const;
    int layerHigh (int layer) const;
    int layerCenter (int layer) const;

    /**
        Reduces dynamic range by blending a note velocity toward the centre of
        its layer. amount 0 leaves the velocity untouched, amount 1 snaps it to
        the layer centre. The result is clamped to the MIDI note-on range 1-127.
    */
    int modulate (int velocity, float amount) const;

    juce::var toJson() const;
    static VelocityLayerMap fromJson (const juce::var& json);

private:
    std::vector<int> boundaries_;
};

class ArticulationMapper {
public:
    KeySwitchMap& keySwitches();
    const KeySwitchMap& keySwitches() const;

    VelocityLayerMap& velocityLayers();
    const VelocityLayerMap& velocityLayers() const;

    std::optional<int> keySwitchFor (Articulation articulation) const;
    int velocityLayerFor (int velocity) const;

    juce::var toJson() const;
    static ArticulationMapper fromJson (const juce::var& json);

private:
    KeySwitchMap keySwitches_;
    VelocityLayerMap velocityLayers_;
};

} // namespace prw
