// SPDX-License-Identifier: AGPL-3.0-or-later
#include "Plugins/PluginManager.h"

#include <algorithm>
#include <utility>

namespace prw {

bool PluginManager::addPlugin (const PluginSlot& slot, juce::String& error)
{
    error.clear();

    const auto id = slot.id.trim();

    if (id.isEmpty())
    {
        error = "Plugin id must not be empty";
        return false;
    }

    if (findPlugin (id) != nullptr)
    {
        error = "A plugin with this id already exists: " + id;
        return false;
    }

    auto copy = slot;
    copy.id = id;
    plugins_.push_back (std::move (copy));
    return true;
}

bool PluginManager::removePlugin (const juce::String& id)
{
    const auto previousSize = plugins_.size();

    plugins_.erase (std::remove_if (plugins_.begin(), plugins_.end(),
                                    [&id] (const PluginSlot& slot)
                                    {
                                        return slot.id == id;
                                    }),
                    plugins_.end());

    return plugins_.size() != previousSize;
}

const PluginSlot* PluginManager::findPlugin (const juce::String& id) const
{
    for (const auto& slot : plugins_)
        if (slot.id == id)
            return &slot;

    return nullptr;
}

PluginSlot* PluginManager::findPlugin (const juce::String& id)
{
    for (auto& slot : plugins_)
        if (slot.id == id)
            return &slot;

    return nullptr;
}

int PluginManager::size() const
{
    return static_cast<int> (plugins_.size());
}

const std::vector<PluginSlot>& PluginManager::plugins() const
{
    return plugins_;
}

bool PluginManager::setBypass (const juce::String& id, bool bypass)
{
    if (auto* slot = findPlugin (id))
    {
        slot->bypassed = bypass;
        return true;
    }

    return false;
}

bool PluginManager::setBlacklisted (const juce::String& id, bool blacklisted)
{
    if (auto* slot = findPlugin (id))
    {
        slot->blacklisted = blacklisted;
        return true;
    }

    return false;
}

bool PluginManager::markCrashed (const juce::String& id)
{
    return setBlacklisted (id, true);
}

juce::var PluginManager::toJson() const
{
    juce::Array<juce::var> entries;
    entries.ensureStorageAllocated (size());

    for (const auto& slot : plugins_)
    {
        auto* object = new juce::DynamicObject();
        object->setProperty ("id", slot.id);
        object->setProperty ("name", slot.name);
        object->setProperty ("manufacturer", slot.manufacturer);
        object->setProperty ("fileOrIdentifier", slot.fileOrIdentifier);
        object->setProperty ("format", slot.format);
        object->setProperty ("bypassed", slot.bypassed);
        object->setProperty ("blacklisted", slot.blacklisted);
        entries.add (juce::var (object));
    }

    auto* root = new juce::DynamicObject();
    root->setProperty ("plugins", entries);
    return juce::var (root);
}

PluginManager PluginManager::fromJson (const juce::var& json)
{
    PluginManager manager;

    if (! json.isObject())
        return manager;

    const auto* root = json.getDynamicObject();

    if (root == nullptr)
        return manager;

    const auto* entries = root->getProperty ("plugins").getArray();

    if (entries == nullptr)
        return manager;

    for (const auto& value : *entries)
    {
        if (! value.isObject())
            continue;

        const auto* object = value.getDynamicObject();

        if (object == nullptr)
            continue;

        const auto id = object->getProperty ("id").toString().trim();

        if (id.isEmpty() || manager.findPlugin (id) != nullptr)
            continue;

        PluginSlot slot;
        slot.id = id;
        slot.name = object->getProperty ("name").toString();
        slot.manufacturer = object->getProperty ("manufacturer").toString();
        slot.fileOrIdentifier = object->getProperty ("fileOrIdentifier").toString();
        slot.format = object->getProperty ("format").toString();
        slot.bypassed = static_cast<bool> (object->getProperty ("bypassed"));
        slot.blacklisted = static_cast<bool> (object->getProperty ("blacklisted"));
        manager.plugins_.push_back (std::move (slot));
    }

    return manager;
}

} // namespace prw
