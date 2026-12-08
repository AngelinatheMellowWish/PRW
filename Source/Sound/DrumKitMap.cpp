// SPDX-License-Identifier: AGPL-3.0-or-later
#include "Sound/DrumKitMap.h"

#include <cmath>
#include <iterator>

namespace prw {

namespace {

constexpr int drumCount = static_cast<int> (LogicalDrum::Count);

constexpr const char* drumNames[] = {
    "Kick", "Snare", "Clap", "ClosedHat", "PedalHat", "OpenHat",
    "LowTom", "MidTom", "HighTom", "Crash", "Ride", "Rimshot", "Cowbell"
};

constexpr int gmDefaults[] = {
    36, 38, 39, 42, 44, 46, 45, 47, 50, 49, 51, 37, 56
};

static_assert (std::size (drumNames) == static_cast<size_t> (LogicalDrum::Count));
static_assert (std::size (gmDefaults) == static_cast<size_t> (LogicalDrum::Count));

bool isValidDrumIndex (int index)
{
    return index >= 0 && index < drumCount;
}

int indexForName (const juce::String& name)
{
    for (int i = 0; i < drumCount; ++i)
        if (name == drumNames[static_cast<size_t> (i)])
            return i;

    return -1;
}

int intValueOf (const juce::var& value)
{
    if (value.isInt() || value.isInt64())
    {
        const auto n = static_cast<juce::int64> (value);
        return (n >= 0 && n <= 127) ? static_cast<int> (n) : -1;
    }

    if (value.isDouble())
    {
        const auto d = static_cast<double> (value);
        return (d >= 0.0 && d <= 127.0 && d == std::floor (d)) ? static_cast<int> (d) : -1;
    }

    return -1;
}

} // namespace

DrumKitMap::DrumKitMap()
{
    for (int i = 0; i < drumCount; ++i)
    {
        notes_[static_cast<size_t> (i)] = gmDefaults[static_cast<size_t> (i)];
        overridden_[static_cast<size_t> (i)] = false;
    }
}

int DrumKitMap::gmDefaultNote (LogicalDrum drum)
{
    const auto index = static_cast<int> (drum);

    if (! isValidDrumIndex (index))
        return 0;

    return gmDefaults[static_cast<size_t> (index)];
}

juce::String DrumKitMap::nameFor (LogicalDrum drum)
{
    const auto index = static_cast<int> (drum);

    if (! isValidDrumIndex (index))
        return {};

    return drumNames[static_cast<size_t> (index)];
}

std::optional<LogicalDrum> DrumKitMap::drumFromName (const juce::String& name)
{
    const auto index = indexForName (name);

    if (! isValidDrumIndex (index))
        return std::nullopt;

    return static_cast<LogicalDrum> (index);
}

int DrumKitMap::noteFor (LogicalDrum drum) const
{
    const auto index = static_cast<int> (drum);

    if (! isValidDrumIndex (index))
        return 0;

    return notes_[static_cast<size_t> (index)];
}

std::optional<LogicalDrum> DrumKitMap::drumFor (int midiNote) const
{
    if (midiNote < 0 || midiNote > 127)
        return std::nullopt;

    for (int i = 0; i < drumCount; ++i)
        if (notes_[static_cast<size_t> (i)] == midiNote)
            return static_cast<LogicalDrum> (i);

    return std::nullopt;
}

void DrumKitMap::setNote (LogicalDrum drum, int midiNote)
{
    const auto index = static_cast<int> (drum);

    if (! isValidDrumIndex (index))
        return;

    const auto clamped = juce::jlimit (0, 127, midiNote);
    notes_[static_cast<size_t> (index)] = clamped;
    overridden_[static_cast<size_t> (index)] = true;
}

void DrumKitMap::clearOverride (LogicalDrum drum)
{
    const auto index = static_cast<int> (drum);

    if (! isValidDrumIndex (index))
        return;

    notes_[static_cast<size_t> (index)] = gmDefaults[static_cast<size_t> (index)];
    overridden_[static_cast<size_t> (index)] = false;
}

juce::var DrumKitMap::toJson() const
{
    auto* overrides = new juce::DynamicObject();

    for (int i = 0; i < drumCount; ++i)
        if (overridden_[static_cast<size_t> (i)])
            overrides->setProperty (drumNames[static_cast<size_t> (i)],
                                    notes_[static_cast<size_t> (i)]);

    auto* root = new juce::DynamicObject();
    root->setProperty ("overrides", juce::var (overrides));
    return juce::var (root);
}

DrumKitMap DrumKitMap::fromJson (const juce::var& json)
{
    DrumKitMap map;

    if (! json.isObject())
        return map;

    const auto* root = json.getDynamicObject();

    if (root == nullptr)
        return map;

    const auto* source = root;

    if (root->hasProperty ("overrides") && root->getProperty ("overrides").isObject())
        source = root->getProperty ("overrides").getDynamicObject();

    if (source == nullptr)
        return map;

    const auto& properties = source->getProperties();

    for (int i = 0; i < properties.size(); ++i)
    {
        const auto index = indexForName (properties.getName (i).toString());

        if (index < 0)
            continue;

        const auto note = intValueOf (properties.getValueAt (i));

        if (note < 0 || note > 127)
            continue;

        map.setNote (static_cast<LogicalDrum> (index), note);
    }

    return map;
}

} // namespace prw
