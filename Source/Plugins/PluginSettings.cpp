// SPDX-License-Identifier: AGPL-3.0-or-later
#include "Plugins/PluginSettings.h"

#include <utility>

namespace prw {

namespace {

juce::File localAppDataDirectory()
{
    const auto local = juce::SystemStats::getEnvironmentVariable ("LOCALAPPDATA", {});

    if (local.isNotEmpty())
        return juce::File (local);

    return juce::File::getSpecialLocation (juce::File::userApplicationDataDirectory)
        .getParentDirectory().getChildFile ("Local");
}

bool containsPath (const std::vector<juce::File>& paths, const juce::File& path)
{
    const auto full = path.getFullPathName();

    for (const auto& existing : paths)
        if (existing.getFullPathName().equalsIgnoreCase (full))
            return true;

    return false;
}

} // namespace

PluginSettings::PluginSettings()
    : PluginSettings (defaultSettingsFile())
{
}

PluginSettings::PluginSettings (juce::File settingsFile)
    : settingsFile_ (std::move (settingsFile)),
      directories_ (defaultDirectories())
{
    juce::String ignored;
    load (ignored);
}

juce::File PluginSettings::defaultSettingsFile()
{
    return juce::File::getSpecialLocation (juce::File::userApplicationDataDirectory)
        .getChildFile ("PRW").getChildFile ("vst3.json");
}

juce::File PluginSettings::commonSettingsFile()
{
    return juce::File::getSpecialLocation (juce::File::commonApplicationDataDirectory)
        .getChildFile ("PRW").getChildFile ("vst3.json");
}

juce::File PluginSettings::userVst3Directory()
{
    return localAppDataDirectory().getChildFile ("Programs")
        .getChildFile ("Common").getChildFile ("VST3");
}

std::vector<juce::File> PluginSettings::defaultDirectories()
{
    const auto shared = juce::File::getSpecialLocation (juce::File::globalApplicationsDirectory)
                            .getChildFile ("Common Files").getChildFile ("VST3");
    const auto userLocal = userVst3Directory();
    const auto userRoaming = juce::File::getSpecialLocation (
                                 juce::File::userApplicationDataDirectory)
                                 .getChildFile ("Programs").getChildFile ("Common")
                                 .getChildFile ("VST3");
    const auto portable = juce::File::getSpecialLocation (juce::File::currentExecutableFile)
                              .getParentDirectory().getChildFile ("vst3");

    std::vector<juce::File> result;

    for (const auto& directory : { shared, userLocal, userRoaming, portable })
        if (! containsPath (result, directory))
            result.push_back (directory);

    return result;
}

const std::vector<juce::File>& PluginSettings::directories() const
{
    return directories_;
}

void PluginSettings::setDirectories (std::vector<juce::File> directories)
{
    directories_.clear();

    for (auto& directory : directories)
        if (directory.getFullPathName().isNotEmpty() && ! containsPath (directories_, directory))
            directories_.push_back (directory);
}

void PluginSettings::addDirectory (const juce::File& directory)
{
    if (directory.getFullPathName().isNotEmpty() && ! containsPath (directories_, directory))
        directories_.push_back (directory);
}

bool PluginSettings::autoScanOnStartup() const
{
    return autoScanOnStartup_;
}

void PluginSettings::setAutoScanOnStartup (bool enabled)
{
    autoScanOnStartup_ = enabled;
}

bool PluginSettings::load (juce::String& error)
{
    error.clear();

    auto file = settingsFile_;

    if (! file.existsAsFile())
    {
        file = commonSettingsFile();

        if (! file.existsAsFile())
            return true;
    }

    const auto parsed = juce::JSON::parse (file.loadFileAsString());

    if (! parsed.isObject())
    {
        error = "Invalid VST3 settings JSON: " + file.getFullPathName();
        return false;
    }

    const auto* root = parsed.getDynamicObject();

    if (root == nullptr)
    {
        error = "Invalid VST3 settings object.";
        return false;
    }

    if (const auto* directories = root->getProperty ("directories").getArray())
        for (const auto& value : *directories)
            addDirectory (juce::File (value.toString()));

    if (root->hasProperty ("autoScanOnStartup"))
        autoScanOnStartup_ = static_cast<bool> (root->getProperty ("autoScanOnStartup"));

    return true;
}

bool PluginSettings::save (juce::String& error) const
{
    error.clear();

    const auto parent = settingsFile_.getParentDirectory();

    if (! parent.isDirectory() && parent.createDirectory().failed())
    {
        error = "Could not create VST3 settings folder: " + parent.getFullPathName();
        return false;
    }

    juce::Array<juce::var> directories;

    for (const auto& directory : directories_)
        directories.add (directory.getFullPathName());

    auto* root = new juce::DynamicObject();
    root->setProperty ("autoScanOnStartup", autoScanOnStartup_);
    root->setProperty ("directories", directories);

    if (! settingsFile_.replaceWithText (juce::JSON::toString (juce::var (root), true)))
    {
        error = "Could not write VST3 settings: " + settingsFile_.getFullPathName();
        return false;
    }

    return true;
}

bool PluginSettings::installBundle (const juce::File& source, juce::File& installed,
                                    juce::String& error)
{
    return installBundle (source, userVst3Directory(), installed, error);
}

bool PluginSettings::installBundle (const juce::File& source,
                                    const juce::File& destinationRoot,
                                    juce::File& installed, juce::String& error)
{
    error.clear();

    if (! source.exists())
    {
        error = "VST3 bundle not found: " + source.getFullPathName();
        return false;
    }

    if (! source.getFileName().endsWithIgnoreCase (".vst3"))
    {
        error = "Not a .vst3 bundle: " + source.getFileName();
        return false;
    }

    if (! destinationRoot.isDirectory() && destinationRoot.createDirectory().failed())
    {
        error = "Could not create VST3 folder: " + destinationRoot.getFullPathName();
        return false;
    }

    const auto target = destinationRoot.getChildFile (source.getFileName());

    if (target.exists() && ! target.deleteRecursively())
    {
        error = "Could not replace existing plugin: " + target.getFullPathName();
        return false;
    }

    const auto copied = source.isDirectory() ? source.copyDirectoryTo (target)
                                             : source.copyFileTo (target);

    if (! copied)
    {
        error = "Could not install plugin: " + source.getFullPathName();
        return false;
    }

    addDirectory (destinationRoot);

    juce::String saveError;

    if (! save (saveError))
        error = saveError;

    installed = target;
    return true;
}

} // namespace prw
