// SPDX-License-Identifier: AGPL-3.0-or-later
#include "Pattern/Section.h"

#include <cmath>

namespace prw {

namespace {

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

} // namespace

juce::String sectionTypeName (SectionType type)
{
    switch (type)
    {
        case SectionType::Intro:   return "Intro";
        case SectionType::Verse:   return "Verse";
        case SectionType::Chorus:  return "Chorus";
        case SectionType::Bridge:  return "Bridge";
        case SectionType::Fill:    return "Fill";
        case SectionType::Outro:   return "Outro";
        case SectionType::Custom:  return "Custom";
    }

    return "Custom";
}

std::optional<SectionType> sectionTypeFromName (const juce::String& name)
{
    const auto trimmed = name.trim();

    for (const auto type : { SectionType::Intro, SectionType::Verse, SectionType::Chorus,
                             SectionType::Bridge, SectionType::Fill, SectionType::Outro,
                             SectionType::Custom })
    {
        if (trimmed.equalsIgnoreCase (sectionTypeName (type)))
            return type;
    }

    return std::nullopt;
}

bool Section::isValid() const
{
    return std::isfinite (startBeat)
           && std::isfinite (endBeat)
           && startBeat >= 0.0
           && endBeat > startBeat;
}

double Section::lengthBeats() const
{
    return endBeat - startBeat;
}

juce::var Section::toJson() const
{
    juce::Array<juce::var> tagArray;
    tagArray.ensureStorageAllocated (tags.size());

    for (const auto& tag : tags)
        tagArray.add (tag);

    auto* object = new juce::DynamicObject();
    object->setProperty ("id", id);
    object->setProperty ("name", name);
    object->setProperty ("type", sectionTypeName (type));
    object->setProperty ("startBeat", startBeat);
    object->setProperty ("endBeat", endBeat);
    object->setProperty ("intensity", intensity);
    object->setProperty ("tags", tagArray);
    return juce::var (object);
}

std::optional<Section> Section::fromJson (const juce::var& json)
{
    if (! json.isObject())
        return std::nullopt;

    const auto* object = json.getDynamicObject();

    if (object == nullptr)
        return std::nullopt;

    const auto start = readFiniteDouble (object->getProperty ("startBeat"));
    const auto end = readFiniteDouble (object->getProperty ("endBeat"));

    if (! start.has_value() || ! end.has_value())
        return std::nullopt;

    Section section;
    section.startBeat = *start;
    section.endBeat = *end;

    if (! section.isValid())
        return std::nullopt;

    section.id = object->getProperty ("id").toString();
    section.name = object->getProperty ("name").toString();

    if (const auto type = sectionTypeFromName (object->getProperty ("type").toString()))
        section.type = *type;

    if (const auto intensity = readFiniteDouble (object->getProperty ("intensity")))
        section.intensity = juce::jlimit (0.0, 1.0, *intensity);

    if (const auto* tagArray = object->getProperty ("tags").getArray())
    {
        for (const auto& tag : *tagArray)
        {
            const auto value = tag.toString().trim();

            if (value.isNotEmpty())
                section.tags.addIfNotAlreadyThere (value);
        }
    }

    return section;
}

} // namespace prw
