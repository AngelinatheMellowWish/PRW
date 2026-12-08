// SPDX-License-Identifier: AGPL-3.0-or-later
#include "Sound/KeySwitchMap.h"

#include <cmath>

namespace prw {

void KeySwitchMap::set (Articulation articulation, int midiNote)
{
    notes_[articulation] = juce::jlimit (0, 127, midiNote);
}

void KeySwitchMap::remove (Articulation articulation)
{
    notes_.erase (articulation);
}

std::optional<int> KeySwitchMap::noteFor (Articulation articulation) const
{
    const auto found = notes_.find (articulation);

    if (found == notes_.end())
        return std::nullopt;

    return found->second;
}

std::size_t KeySwitchMap::size() const
{
    return notes_.size();
}

juce::var KeySwitchMap::toJson() const
{
    auto* object = new juce::DynamicObject();

    for (const auto& entry : notes_)
        object->setProperty (articulationName (entry.first), entry.second);

    return juce::var (object);
}

KeySwitchMap KeySwitchMap::fromJson (const juce::var& json)
{
    KeySwitchMap map;

    if (! json.isObject())
        return map;

    const auto* object = json.getDynamicObject();

    if (object == nullptr)
        return map;

    for (const auto& property : object->getProperties())
    {
        const auto articulation = articulationFromName (property.name.toString());

        if (! articulation.has_value())
            continue;

        const auto& value = property.value;

        if (value.isInt() || value.isInt64())
            map.set (*articulation, static_cast<int> (static_cast<juce::int64> (value)));
        else if (value.isDouble())
        {
            const auto number = static_cast<double> (value);

            if (std::isfinite (number) && number == std::floor (number))
                map.set (*articulation, static_cast<int> (number));
        }
    }

    return map;
}

} // namespace prw
