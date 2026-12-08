// SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include <cstddef>
#include <map>
#include <optional>

#include "Sound/Articulation.h"

namespace prw {

class KeySwitchMap {
public:
    void set (Articulation articulation, int midiNote);
    void remove (Articulation articulation);
    std::optional<int> noteFor (Articulation articulation) const;
    std::size_t size() const;

    juce::var toJson() const;
    static KeySwitchMap fromJson (const juce::var& json);

private:
    std::map<Articulation, int> notes_;
};

} // namespace prw
