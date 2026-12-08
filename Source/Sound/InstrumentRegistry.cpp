// SPDX-License-Identifier: AGPL-3.0-or-later
#include "Sound/InstrumentRegistry.h"

#include <algorithm>
#include <utility>

namespace prw {

bool InstrumentRegistry::add (const InstrumentDescriptor& descriptor, juce::String& error)
{
    error.clear();

    const auto id = descriptor.id.trim();

    if (id.isEmpty())
    {
        error = "Instrument id must not be empty";
        return false;
    }

    if (find (id) != nullptr)
    {
        error = "An instrument with this id already exists: " + id;
        return false;
    }

    auto copy = descriptor;
    copy.id = id;
    instruments_.push_back (std::move (copy));
    return true;
}

bool InstrumentRegistry::remove (const juce::String& id)
{
    const auto previousSize = instruments_.size();

    instruments_.erase (std::remove_if (instruments_.begin(), instruments_.end(),
                                        [&id] (const InstrumentDescriptor& descriptor)
                                        {
                                            return descriptor.id == id;
                                        }),
                        instruments_.end());

    return instruments_.size() != previousSize;
}

const InstrumentDescriptor* InstrumentRegistry::find (const juce::String& id) const
{
    for (const auto& descriptor : instruments_)
        if (descriptor.id == id)
            return &descriptor;

    return nullptr;
}

std::vector<InstrumentDescriptor> InstrumentRegistry::all() const
{
    return instruments_;
}

std::size_t InstrumentRegistry::size() const
{
    return instruments_.size();
}

void InstrumentRegistry::clear()
{
    instruments_.clear();
}

} // namespace prw
