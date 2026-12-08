// SPDX-License-Identifier: AGPL-3.0-or-later
#include "Sound/ArticulationMapper.h"

#include <algorithm>
#include <cmath>
#include <utility>

namespace prw {

void VelocityLayerMap::setBoundaries (std::vector<int> upperBounds)
{
    std::vector<int> cleaned;
    cleaned.reserve (upperBounds.size());

    for (const auto bound : upperBounds)
        if (bound >= 0 && bound <= 127)
            cleaned.push_back (bound);

    std::sort (cleaned.begin(), cleaned.end());
    cleaned.erase (std::unique (cleaned.begin(), cleaned.end()), cleaned.end());

    boundaries_ = std::move (cleaned);
}

const std::vector<int>& VelocityLayerMap::boundaries() const
{
    return boundaries_;
}

int VelocityLayerMap::numLayers() const
{
    return static_cast<int> (boundaries_.size()) + 1;
}

int VelocityLayerMap::layerFor (int velocity) const
{
    const auto clamped = juce::jlimit (0, 127, velocity);

    for (std::size_t i = 0; i < boundaries_.size(); ++i)
        if (clamped <= boundaries_[i])
            return static_cast<int> (i);

    return static_cast<int> (boundaries_.size());
}

std::pair<int, int> VelocityLayerMap::layerRange (int layer) const
{
    const auto count = numLayers();
    const auto clamped = juce::jlimit (0, count - 1, layer);

    if (boundaries_.empty())
        return { 0, 127 };

    if (clamped == 0)
        return { 0, boundaries_.front() };

    if (clamped == count - 1)
        return { juce::jmin (127, boundaries_.back() + 1), 127 };

    const auto index = static_cast<std::size_t> (clamped);
    return { boundaries_[index - 1] + 1, boundaries_[index] };
}

int VelocityLayerMap::layerLow (int layer) const
{
    return layerRange (layer).first;
}

int VelocityLayerMap::layerHigh (int layer) const
{
    return layerRange (layer).second;
}

int VelocityLayerMap::layerCenter (int layer) const
{
    const auto range = layerRange (layer);
    return (range.first + range.second) / 2;
}

int VelocityLayerMap::modulate (int velocity, float amount) const
{
    const auto clamped = juce::jlimit (0, 127, velocity);
    const auto target = layerCenter (layerFor (clamped));
    const auto strength = juce::jlimit (0.0f, 1.0f, amount);
    const auto blended = static_cast<double> (clamped)
                         + (static_cast<double> (target) - static_cast<double> (clamped))
                               * static_cast<double> (strength);

    return juce::jlimit (1, 127, static_cast<int> (std::lround (blended)));
}

juce::var VelocityLayerMap::toJson() const
{
    juce::Array<juce::var> array;
    array.ensureStorageAllocated (static_cast<int> (boundaries_.size()));

    for (const auto bound : boundaries_)
        array.add (bound);

    auto* object = new juce::DynamicObject();
    object->setProperty ("boundaries", array);
    return juce::var (object);
}

VelocityLayerMap VelocityLayerMap::fromJson (const juce::var& json)
{
    VelocityLayerMap map;

    const auto* array = json.isObject()
                            ? json.getDynamicObject()->getProperty ("boundaries").getArray()
                            : json.getArray();

    if (array == nullptr)
        return map;

    std::vector<int> bounds;
    bounds.reserve (static_cast<std::size_t> (array->size()));

    for (const auto& value : *array)
    {
        if (value.isInt() || value.isInt64())
            bounds.push_back (static_cast<int> (static_cast<juce::int64> (value)));
        else if (value.isDouble())
        {
            const auto number = static_cast<double> (value);

            if (std::isfinite (number) && number == std::floor (number))
                bounds.push_back (static_cast<int> (number));
        }
    }

    map.setBoundaries (std::move (bounds));
    return map;
}

KeySwitchMap& ArticulationMapper::keySwitches()
{
    return keySwitches_;
}

const KeySwitchMap& ArticulationMapper::keySwitches() const
{
    return keySwitches_;
}

VelocityLayerMap& ArticulationMapper::velocityLayers()
{
    return velocityLayers_;
}

const VelocityLayerMap& ArticulationMapper::velocityLayers() const
{
    return velocityLayers_;
}

std::optional<int> ArticulationMapper::keySwitchFor (Articulation articulation) const
{
    return keySwitches_.noteFor (articulation);
}

int ArticulationMapper::velocityLayerFor (int velocity) const
{
    return velocityLayers_.layerFor (velocity);
}

juce::var ArticulationMapper::toJson() const
{
    auto* object = new juce::DynamicObject();
    object->setProperty ("keySwitches", keySwitches_.toJson());
    object->setProperty ("velocityLayers", velocityLayers_.toJson());
    return juce::var (object);
}

ArticulationMapper ArticulationMapper::fromJson (const juce::var& json)
{
    ArticulationMapper mapper;

    if (! json.isObject())
        return mapper;

    const auto* object = json.getDynamicObject();

    if (object == nullptr)
        return mapper;

    mapper.keySwitches_ = KeySwitchMap::fromJson (object->getProperty ("keySwitches"));
    mapper.velocityLayers_ = VelocityLayerMap::fromJson (object->getProperty ("velocityLayers"));
    return mapper;
}

} // namespace prw
