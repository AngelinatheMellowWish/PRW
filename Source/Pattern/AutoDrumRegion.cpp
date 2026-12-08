// SPDX-License-Identifier: AGPL-3.0-or-later
#include "Pattern/AutoDrumRegion.h"

#include <cmath>
#include <optional>

namespace prw {

namespace {

juce::String styleName (DrumStyle style)
{
    switch (style)
    {
        case DrumStyle::FourOnFloor: return "FourOnFloor";
        case DrumStyle::Rock:        return "Rock";
        case DrumStyle::Funk:        return "Funk";
        case DrumStyle::Electronic:  return "Electronic";
        case DrumStyle::HipHop:      return "HipHop";
        case DrumStyle::Latin:       return "Latin";
        case DrumStyle::Jazz:        return "Jazz";
    }

    return "Rock";
}

std::optional<DrumStyle> styleFromName (const juce::String& name)
{
    const auto trimmed = name.trim();

    for (const auto style : { DrumStyle::FourOnFloor, DrumStyle::Rock, DrumStyle::Funk,
                              DrumStyle::Electronic, DrumStyle::HipHop, DrumStyle::Latin,
                              DrumStyle::Jazz })
    {
        if (trimmed.equalsIgnoreCase (styleName (style)))
            return style;
    }

    return std::nullopt;
}

std::optional<double> readFiniteDouble (const juce::var& value)
{
    if (value.isInt() || value.isInt64())
        return static_cast<double> (static_cast<juce::int64> (value));

    if (value.isDouble())
    {
        const auto number = static_cast<double> (value);

        if (std::isfinite (number))
            return number;
    }

    return std::nullopt;
}

std::optional<int> readInt (const juce::var& value)
{
    if (value.isInt() || value.isInt64())
        return static_cast<int> (static_cast<juce::int64> (value));

    if (value.isDouble())
    {
        const auto number = static_cast<double> (value);

        if (std::isfinite (number) && number == std::floor (number))
            return static_cast<int> (number);
    }

    return std::nullopt;
}

} // namespace

AutoDrumRegion::AutoDrumRegion (const AutoDrumRegionConfig& config)
    : config_ (config)
{
}

const AutoDrumRegionConfig& AutoDrumRegion::config() const
{
    return config_;
}

void AutoDrumRegion::setConfig (const AutoDrumRegionConfig& config)
{
    config_ = config;
}

void AutoDrumRegion::setLocked (bool locked)
{
    config_.locked = locked;
}

bool AutoDrumRegion::isLocked() const
{
    return config_.locked;
}

bool AutoDrumRegion::regenerate (const SectionProvider& sections)
{
    if (config_.locked)
        return false;

    VirtualDrummerSettings settings;
    settings.style = config_.style;
    settings.stepsPerBeat = config_.stepsPerBeat;
    settings.beatsPerBar = config_.beatsPerBar;
    settings.baseIntensity = config_.intensity;
    settings.complexity = config_.complexity;
    settings.fillAmount = config_.fillAmount;
    settings.seed = config_.seed;

    pattern_ = VirtualDrummer{}.generate (sections, config_.startBeat, config_.endBeat, settings);
    return true;
}

const Pattern& AutoDrumRegion::pattern() const
{
    return pattern_;
}

juce::var AutoDrumRegion::toJson() const
{
    auto* object = new juce::DynamicObject();
    object->setProperty ("id", config_.id);
    object->setProperty ("trackId", config_.trackId);
    object->setProperty ("startBeat", config_.startBeat);
    object->setProperty ("endBeat", config_.endBeat);
    object->setProperty ("style", styleName (config_.style));
    object->setProperty ("intensity", config_.intensity);
    object->setProperty ("complexity", config_.complexity);
    object->setProperty ("fillAmount", config_.fillAmount);
    object->setProperty ("stepsPerBeat", config_.stepsPerBeat);
    object->setProperty ("beatsPerBar", config_.beatsPerBar);
    object->setProperty ("drummerPreset", config_.drummerPreset);
    object->setProperty ("seed", static_cast<juce::int64> (config_.seed));
    object->setProperty ("locked", config_.locked);
    object->setProperty ("pattern", pattern_.toJson());
    return juce::var (object);
}

AutoDrumRegion AutoDrumRegion::fromJson (const juce::var& json)
{
    AutoDrumRegion region;

    if (! json.isObject())
        return region;

    const auto* object = json.getDynamicObject();

    if (object == nullptr)
        return region;

    auto config = region.config_;

    config.id = object->getProperty ("id").toString();
    config.trackId = object->getProperty ("trackId").toString();
    config.drummerPreset = object->getProperty ("drummerPreset").toString();

    if (const auto value = readFiniteDouble (object->getProperty ("startBeat")))
        config.startBeat = *value;

    if (const auto value = readFiniteDouble (object->getProperty ("endBeat")))
        config.endBeat = *value;

    if (const auto value = readFiniteDouble (object->getProperty ("intensity")))
        config.intensity = juce::jlimit (0.0, 1.0, *value);

    if (const auto value = readFiniteDouble (object->getProperty ("complexity")))
        config.complexity = juce::jlimit (0.0, 1.0, *value);

    if (const auto value = readFiniteDouble (object->getProperty ("fillAmount")))
        config.fillAmount = juce::jlimit (0.0, 1.0, *value);

    if (const auto value = readInt (object->getProperty ("stepsPerBeat")))
        config.stepsPerBeat = *value;

    if (const auto value = readInt (object->getProperty ("beatsPerBar")))
        config.beatsPerBar = *value;

    if (const auto style = styleFromName (object->getProperty ("style").toString()))
        config.style = *style;

    if (object->hasProperty ("seed"))
        config.seed = static_cast<std::uint32_t> (static_cast<juce::int64> (object->getProperty ("seed")));

    if (object->hasProperty ("locked"))
        config.locked = static_cast<bool> (object->getProperty ("locked"));

    region.setConfig (config);

    if (object->hasProperty ("pattern"))
        region.pattern_ = Pattern::fromJson (object->getProperty ("pattern"));

    return region;
}

} // namespace prw
