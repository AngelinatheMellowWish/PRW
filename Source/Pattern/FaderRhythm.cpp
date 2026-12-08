// SPDX-License-Identifier: AGPL-3.0-or-later
#include "Pattern/FaderRhythm.h"

#include <cmath>
#include <limits>
#include <map>
#include <utility>

namespace prw {

FaderRhythm::FaderRhythm() = default;

int FaderRhythm::clampSlot (int slot)
{
    return juce::jlimit (0, numSlots - 1, slot);
}

void FaderRhythm::setPattern (int slot, const Pattern& pattern)
{
    slots_[static_cast<size_t> (clampSlot (slot))] = pattern;
}

const Pattern& FaderRhythm::getPattern (int slot) const
{
    return slots_[static_cast<size_t> (clampSlot (slot))];
}

void FaderRhythm::setActiveSlot (int slot)
{
    activeSlot_ = clampSlot (slot);
}

int FaderRhythm::getActiveSlot() const
{
    return activeSlot_;
}

Pattern FaderRhythm::morph (int slotA, int slotB, double t) const
{
    const auto& a = getPattern (slotA);
    const auto& b = getPattern (slotB);

    if (! std::isfinite (t) || t <= 0.0)
        return a;

    if (t >= 1.0)
        return b;

    Pattern result (a.getBars(), a.getPpq(), a.getStepsPerBeat(), a.getSwing());
    result.setBeatsPerBar (a.getBeatsPerBar());

    using Key = std::pair<int, int>; // step, drum
    std::map<Key, std::pair<const PatternStep*, const PatternStep*>> merged;

    for (const auto& note : a.notes())
        merged[{ note.step, static_cast<int> (note.drum) }].first = &note;

    for (const auto& note : b.notes())
        merged[{ note.step, static_cast<int> (note.drum) }].second = &note;

    for (const auto& entry : merged)
    {
        const auto* fromA = entry.second.first;
        const auto* fromB = entry.second.second;

        auto velocity = 0.0f;
        auto probability = 1.0f;
        auto offset = 0.0;

        if (fromA != nullptr && fromB != nullptr)
        {
            velocity = (fromA->velocity + fromB->velocity) * 0.5f;
            probability = (fromA->probability + fromB->probability) * 0.5f;
            offset = (fromA->microOffsetBeats + fromB->microOffsetBeats) * 0.5;
        }
        else if (fromA != nullptr)
        {
            velocity = fromA->velocity * static_cast<float> (1.0 - t);
            probability = fromA->probability;
            offset = fromA->microOffsetBeats;
        }
        else if (fromB != nullptr)
        {
            velocity = fromB->velocity * static_cast<float> (t);
            probability = fromB->probability;
            offset = fromB->microOffsetBeats;
        }

        if (velocity <= 0.0f)
            continue;

        result.addNote (entry.first.first,
                        static_cast<LogicalDrum> (entry.first.second),
                        velocity, probability, offset);
    }

    return result;
}

juce::var FaderRhythm::toJson() const
{
    juce::Array<juce::var> slots;
    slots.ensureStorageAllocated (numSlots);

    for (const auto& slot : slots_)
        slots.add (slot.toJson());

    auto* root = new juce::DynamicObject();
    root->setProperty ("activeSlot", activeSlot_);
    root->setProperty ("slots", slots);
    return juce::var (root);
}

FaderRhythm FaderRhythm::fromJson (const juce::var& json)
{
    FaderRhythm rhythm;

    if (! json.isObject())
        return rhythm;

    const auto* root = json.getDynamicObject();

    if (root == nullptr)
        return rhythm;

    if (const auto* slots = root->getProperty ("slots").getArray())
    {
        int index = 0;

        for (const auto& slotValue : *slots)
        {
            if (index >= numSlots)
                break;

            rhythm.setPattern (index, Pattern::fromJson (slotValue));
            ++index;
        }
    }

    if (root->hasProperty ("activeSlot"))
    {
        const auto slotValue = root->getProperty ("activeSlot");

        if (slotValue.isInt() || slotValue.isInt64())
        {
            rhythm.setActiveSlot (static_cast<int> (slotValue));
        }
        else if (slotValue.isDouble())
        {
            const auto raw = static_cast<double> (slotValue);

            if (std::isfinite (raw) && raw == std::floor (raw)
                && raw >= static_cast<double> (std::numeric_limits<int>::min())
                && raw <= static_cast<double> (std::numeric_limits<int>::max()))
                rhythm.setActiveSlot (static_cast<int> (raw));
        }
    }

    return rhythm;
}

} // namespace prw
