// SPDX-License-Identifier: AGPL-3.0-or-later
#include "Pattern/SectionProvider.h"

#include <algorithm>
#include <cmath>
#include <utility>

namespace prw {

namespace {

bool isValidCollection (const std::vector<Section>& sections, juce::String& error)
{
    for (const auto& section : sections)
    {
        if (! section.isValid())
        {
            error = "Section range is invalid";
            return false;
        }
    }

    for (size_t i = 0; i < sections.size(); ++i)
    {
        for (size_t j = i + 1; j < sections.size(); ++j)
        {
            const auto& a = sections[i];
            const auto& b = sections[j];

            if (a.startBeat < b.endBeat && b.startBeat < a.endBeat)
            {
                error = "Sections overlap";
                return false;
            }
        }
    }

    return true;
}

} // namespace

bool SectionProvider::rangesOverlap (const Section& a, const Section& b)
{
    return a.startBeat < b.endBeat && b.startBeat < a.endBeat;
}

bool SectionProvider::addSection (const Section& section, juce::String& error)
{
    error.clear();

    if (! section.isValid())
    {
        error = "Section range is invalid";
        return false;
    }

    for (const auto& existing : sections_)
    {
        if (rangesOverlap (existing, section))
        {
            error = "Section overlaps an existing section";
            return false;
        }
    }

    auto copy = section;

    if (copy.id.isEmpty())
        copy.id = juce::Uuid().toString();

    sections_.push_back (std::move (copy));
    return true;
}

bool SectionProvider::setSections (std::vector<Section> sections, juce::String& error)
{
    error.clear();

    if (! isValidCollection (sections, error))
        return false;

    for (auto& section : sections)
        if (section.id.isEmpty())
            section.id = juce::Uuid().toString();

    sections_ = std::move (sections);
    return true;
}

bool SectionProvider::removeSection (const juce::String& id)
{
    const auto previousSize = sections_.size();

    sections_.erase (std::remove_if (sections_.begin(), sections_.end(),
                                     [&id] (const Section& section)
                                     {
                                         return section.id == id;
                                     }),
                     sections_.end());

    return sections_.size() != previousSize;
}

void SectionProvider::clear()
{
    sections_.clear();
}

const std::vector<Section>& SectionProvider::sections() const
{
    return sections_;
}

const Section* SectionProvider::sectionAt (double beat) const
{
    if (! std::isfinite (beat))
        return nullptr;

    for (const auto& section : sections_)
        if (beat >= section.startBeat && beat < section.endBeat)
            return &section;

    return nullptr;
}

juce::var SectionProvider::toJson() const
{
    juce::Array<juce::var> sections;
    sections.ensureStorageAllocated (static_cast<int> (sections_.size()));

    for (const auto& section : sections_)
        sections.add (section.toJson());

    auto* root = new juce::DynamicObject();
    root->setProperty ("sections", sections);
    return juce::var (root);
}

SectionProvider SectionProvider::fromJson (const juce::var& json)
{
    SectionProvider provider;

    if (! json.isObject())
        return provider;

    const auto* root = json.getDynamicObject();

    if (root == nullptr)
        return provider;

    const auto* sections = root->getProperty ("sections").getArray();

    if (sections == nullptr)
        return provider;

    juce::String error;

    for (const auto& value : *sections)
        if (const auto section = Section::fromJson (value))
            provider.addSection (*section, error);

    return provider;
}

} // namespace prw
