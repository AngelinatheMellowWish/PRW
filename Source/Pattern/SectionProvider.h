// SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include <vector>

#include "Pattern/Section.h"

namespace prw {

/**
    Ordered set of song sections. Sections may touch but must not overlap, and
    lookup uses the half-open range [startBeat, endBeat).
*/
class SectionProvider {
public:
    bool addSection (const Section& section, juce::String& error);
    bool setSections (std::vector<Section> sections, juce::String& error);
    bool removeSection (const juce::String& id);
    void clear();

    const std::vector<Section>& sections() const;
    const Section* sectionAt (double beat) const;

    juce::var toJson() const;
    static SectionProvider fromJson (const juce::var& json);

private:
    static bool rangesOverlap (const Section& a, const Section& b);

    std::vector<Section> sections_;
};

} // namespace prw
