// SPDX-License-Identifier: AGPL-3.0-or-later
#include "Plugins/PluginBlacklist.h"

#include <utility>

namespace prw {

namespace {

juce::String normalisedPath (const juce::String& path)
{
    if (path.isEmpty())
        return {};

    return juce::File (path).getFullPathName();
}

bool writeJsonFile (const juce::File& file, const juce::var& value)
{
    const auto parent = file.getParentDirectory();

    if (! parent.isDirectory() && parent.createDirectory().failed())
        return false;

    return file.replaceWithText (juce::JSON::toString (value, true));
}

} // namespace

PluginBlacklist::PluginBlacklist()
    : PluginBlacklist (defaultFile(), defaultPendingFile())
{
}

PluginBlacklist::PluginBlacklist (juce::File blacklistFile, juce::File pendingFile)
    : blacklistFile_ (std::move (blacklistFile)),
      pendingFile_ (std::move (pendingFile))
{
}

PluginBlacklist& PluginBlacklist::instance()
{
    static PluginBlacklist blacklist;
    return blacklist;
}

juce::File PluginBlacklist::defaultFile()
{
    return juce::File::getSpecialLocation (juce::File::userApplicationDataDirectory)
        .getChildFile ("PRW").getChildFile ("vst3-blacklist.json");
}

juce::File PluginBlacklist::defaultPendingFile()
{
    return juce::File::getSpecialLocation (juce::File::userApplicationDataDirectory)
        .getChildFile ("PRW").getChildFile ("vst3-loading.json");
}

juce::StringArray PluginBlacklist::entries() const
{
    juce::StringArray result;

    if (! blacklistFile_.existsAsFile())
        return result;

    const auto parsed = juce::JSON::parse (blacklistFile_.loadFileAsString());
    const auto* root = parsed.getDynamicObject();

    if (root == nullptr)
        return result;

    if (const auto* items = root->getProperty ("blacklist").getArray())
    {
        for (const auto& item : *items)
        {
            juce::String path;

            if (const auto* object = item.getDynamicObject())
                path = object->getProperty ("path").toString();
            else
                path = item.toString();

            if (path.isNotEmpty())
                result.addIfNotAlreadyThere (path);
        }
    }

    return result;
}

bool PluginBlacklist::matches (const juce::String& entry, const juce::String& fileOrIdentifier)
{
    const auto blacklisted = normalisedPath (entry);
    const auto candidate = normalisedPath (fileOrIdentifier);

    if (blacklisted.isEmpty() || candidate.isEmpty())
        return false;

    if (blacklisted.equalsIgnoreCase (candidate))
        return true;

    const auto separator = juce::String (juce::File::getSeparatorString());

    return candidate.startsWithIgnoreCase (blacklisted + separator)
        || blacklisted.startsWithIgnoreCase (candidate + separator);
}

bool PluginBlacklist::matchesAny (const juce::StringArray& entries,
                                  const juce::String& fileOrIdentifier)
{
    for (const auto& entry : entries)
        if (matches (entry, fileOrIdentifier))
            return true;

    return false;
}

bool PluginBlacklist::isBlacklisted (const juce::String& fileOrIdentifier) const
{
    return matchesAny (entries(), fileOrIdentifier);
}

bool PluginBlacklist::add (const juce::String& fileOrIdentifier, const juce::String& reason)
{
    const auto path = normalisedPath (fileOrIdentifier);

    if (path.isEmpty())
        return false;

    auto current = entries();

    if (matchesAny (current, path))
        return true;

    juce::Array<juce::var> items;

    for (const auto& entry : current)
    {
        auto* object = new juce::DynamicObject();
        object->setProperty ("path", entry);
        items.add (juce::var (object));
    }

    auto* added = new juce::DynamicObject();
    added->setProperty ("path", path);
    added->setProperty ("reason", reason);
    added->setProperty ("time", juce::Time::getCurrentTime().toISO8601 (true));
    items.add (juce::var (added));

    auto* root = new juce::DynamicObject();
    root->setProperty ("blacklist", items);
    return writeJsonFile (blacklistFile_, juce::var (root));
}

void PluginBlacklist::clear()
{
    blacklistFile_.deleteFile();
}

void PluginBlacklist::beginPending (const juce::String& fileOrIdentifier)
{
    auto* root = new juce::DynamicObject();
    root->setProperty ("path", fileOrIdentifier);
    root->setProperty ("time", juce::Time::getCurrentTime().toISO8601 (true));
    writeJsonFile (pendingFile_, juce::var (root));
}

void PluginBlacklist::endPending()
{
    pendingFile_.deleteFile();
}

bool PluginBlacklist::hasPending() const
{
    return pendingFile_.existsAsFile();
}

bool PluginBlacklist::promotePending()
{
    if (! pendingFile_.existsAsFile())
        return false;

    juce::String path;
    const auto parsed = juce::JSON::parse (pendingFile_.loadFileAsString());

    if (const auto* root = parsed.getDynamicObject())
        path = root->getProperty ("path").toString();

    pendingFile_.deleteFile();

    if (path.isEmpty())
        return false;

    return add (path, "Previous session ended while loading this plugin");
}

} // namespace prw
