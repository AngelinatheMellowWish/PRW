// SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include <vector>

#include "Sound/InstrumentDescriptor.h"

namespace prw {

class InstrumentRegistry {
public:
    bool add (const InstrumentDescriptor& descriptor, juce::String& error);
    bool remove (const juce::String& id);

    const InstrumentDescriptor* find (const juce::String& id) const;

    std::vector<InstrumentDescriptor> all() const;
    std::size_t size() const;
    void clear();

private:
    std::vector<InstrumentDescriptor> instruments_;
};

} // namespace prw
