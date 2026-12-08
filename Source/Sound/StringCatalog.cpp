// SPDX-License-Identifier: AGPL-3.0-or-later
#include "Sound/StringCatalog.h"

#include <cmath>
#include <utility>

namespace prw {

namespace {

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

juce::var StringInstrumentEntry::toJson() const
{
    auto* object = new juce::DynamicObject();
    object->setProperty ("id", id);
    object->setProperty ("name", name);
    object->setProperty ("family", family);
    object->setProperty ("engine", instrumentEngineName (engine));
    object->setProperty ("path", path);
    object->setProperty ("bank", bank);
    object->setProperty ("preset", preset);
    object->setProperty ("license", license);
    object->setProperty ("redistributable", redistributable);
    object->setProperty ("sourceUrl", sourceUrl);
    object->setProperty ("sha256", sha256);
    object->setProperty ("optional", optional);
    return juce::var (object);
}

std::optional<StringInstrumentEntry> StringInstrumentEntry::fromJson (const juce::var& json)
{
    if (! json.isObject())
        return std::nullopt;

    const auto* object = json.getDynamicObject();

    if (object == nullptr)
        return std::nullopt;

    StringInstrumentEntry entry;
    entry.id = object->getProperty ("id").toString().trim();
    entry.name = object->getProperty ("name").toString();
    entry.family = object->getProperty ("family").toString().trim();
    entry.path = object->getProperty ("path").toString();
    entry.license = object->getProperty ("license").toString().trim();
    entry.sourceUrl = object->getProperty ("sourceUrl").toString();
    entry.sha256 = object->getProperty ("sha256").toString().trim();

    if (entry.id.isEmpty() || entry.family.isEmpty() || entry.license.isEmpty())
        return std::nullopt;

    if (const auto engine = instrumentEngineFromName (object->getProperty ("engine").toString()))
        entry.engine = *engine;

    if (const auto value = readInt (object->getProperty ("bank")))
        entry.bank = *value;

    if (const auto value = readInt (object->getProperty ("preset")))
        entry.preset = *value;

    if (object->hasProperty ("redistributable"))
        entry.redistributable = static_cast<bool> (object->getProperty ("redistributable"));

    if (object->hasProperty ("optional"))
        entry.optional = static_cast<bool> (object->getProperty ("optional"));

    return entry;
}

StringCatalog StringCatalog::fromJson (const juce::var& json)
{
    StringCatalog catalog;

    if (! json.isObject())
        return catalog;

    const auto* object = json.getDynamicObject();

    if (object == nullptr)
        return catalog;

    const auto* entries = object->getProperty ("entries").getArray();

    if (entries == nullptr)
        return catalog;

    for (const auto& value : *entries)
        if (auto entry = StringInstrumentEntry::fromJson (value))
            catalog.entries_.push_back (std::move (*entry));

    return catalog;
}

StringCatalog StringCatalog::fromFile (const juce::File& jsonFile, juce::String& error)
{
    error.clear();

    if (! jsonFile.existsAsFile())
    {
        error = "Catalog file not found: " + jsonFile.getFullPathName();
        return {};
    }

    const auto parsed = juce::JSON::parse (jsonFile.loadFileAsString());

    if (! parsed.isObject())
    {
        error = "Invalid catalog JSON: " + jsonFile.getFileName();
        return {};
    }

    return fromJson (parsed);
}

const std::vector<StringInstrumentEntry>& StringCatalog::entries() const
{
    return entries_;
}

std::vector<StringInstrumentEntry> StringCatalog::entriesInFamily (const juce::String& family) const
{
    std::vector<StringInstrumentEntry> result;

    for (const auto& entry : entries_)
        if (entry.family.equalsIgnoreCase (family.trim()))
            result.push_back (entry);

    return result;
}

std::vector<StringInstrumentEntry> StringCatalog::availableForLoading (bool releaseBuild) const
{
    if (! releaseBuild)
        return entries_;

    std::vector<StringInstrumentEntry> result;

    for (const auto& entry : entries_)
        if (entry.redistributable)
            result.push_back (entry);

    return result;
}

const StringInstrumentEntry* StringCatalog::find (const juce::String& id) const
{
    for (const auto& entry : entries_)
        if (entry.id == id)
            return &entry;

    return nullptr;
}

bool StringCatalog::hasAllFamilies() const
{
    for (const auto& family : families())
        if (entriesInFamily (family).empty())
            return false;

    return true;
}

juce::StringArray StringCatalog::families()
{
    return { "Orchestral", "Plucked", "Keyboard", "Chinese" };
}

} // namespace prw
