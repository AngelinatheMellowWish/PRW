// SPDX-License-Identifier: AGPL-3.0-or-later
#include "Pattern/GrooveLibrary.h"

#include <algorithm>
#include <utility>

namespace prw {

juce::var GroovePreset::toJson() const
{
    juce::Array<juce::var> tagArray;
    tagArray.ensureStorageAllocated (tags.size());

    for (const auto& tag : tags)
        tagArray.add (tag);

    auto* root = new juce::DynamicObject();
    root->setProperty ("version", 1);
    root->setProperty ("name", name);
    root->setProperty ("tags", tagArray);
    root->setProperty ("rhythm", rhythm.toJson());
    return juce::var (root);
}

std::optional<GroovePreset> GroovePreset::fromJson (const juce::var& json)
{
    if (! json.isObject())
        return std::nullopt;

    const auto* root = json.getDynamicObject();

    if (root == nullptr)
        return std::nullopt;

    GroovePreset preset;
    preset.name = root->getProperty ("name").toString().trim();

    if (preset.name.isEmpty())
        return std::nullopt;

    if (const auto* tagArray = root->getProperty ("tags").getArray())
    {
        for (const auto& tag : *tagArray)
        {
            const auto value = tag.toString().trim();

            if (value.isNotEmpty())
                preset.tags.addIfNotAlreadyThere (value);
        }
    }

    if (root->hasProperty ("rhythm"))
        preset.rhythm = FaderRhythm::fromJson (root->getProperty ("rhythm"));

    return preset;
}

GrooveLibrary::GrooveLibrary (juce::File directory)
    : directory_ (std::move (directory))
{
}

juce::File GrooveLibrary::defaultDirectory()
{
    return juce::File::getSpecialLocation (juce::File::userApplicationDataDirectory)
        .getChildFile ("PRW")
        .getChildFile ("Grooves");
}

const juce::File& GrooveLibrary::getDirectory() const
{
    return directory_;
}

juce::File GrooveLibrary::getFileForName (const juce::String& name) const
{
    return directory_.getChildFile (juce::File::createLegalFileName (name) + ".json");
}

bool GrooveLibrary::save (const GroovePreset& preset, juce::String& error)
{
    error.clear();

    const auto trimmed = preset.name.trim();

    if (trimmed.isEmpty())
    {
        error = "Preset name is empty";
        return false;
    }

    if (! directory_.exists())
    {
        const auto created = directory_.createDirectory();

        if (created.failed())
        {
            error = created.getErrorMessage();
            return false;
        }
    }

    const auto file = getFileForName (trimmed);

    if (file.existsAsFile())
    {
        const auto existing = GroovePreset::fromJson (juce::JSON::parse (file.loadFileAsString()));

        if (existing.has_value() && existing->name.equalsIgnoreCase (trimmed))
            error = "A preset with this name already exists";
        else
            error = "A different preset already uses the file name " + file.getFileName();

        return false;
    }

    auto copy = preset;
    copy.name = trimmed;

    if (! file.replaceWithText (juce::JSON::toString (copy.toJson(), true)))
    {
        error = "Could not write preset file: " + file.getFullPathName();
        return false;
    }

    return true;
}

std::optional<GroovePreset> GrooveLibrary::load (const juce::String& name, juce::String& error) const
{
    error.clear();

    const auto file = getFileForName (name.trim());

    if (! file.existsAsFile())
    {
        error = "Preset not found";
        return std::nullopt;
    }

    const auto preset = GroovePreset::fromJson (juce::JSON::parse (file.loadFileAsString()));

    if (! preset.has_value())
    {
        error = "Invalid preset JSON: " + file.getFileName();
        return std::nullopt;
    }

    if (! preset->name.equalsIgnoreCase (name.trim()))
    {
        error = "Preset name does not match file " + file.getFileName();
        return std::nullopt;
    }

    return preset;
}

bool GrooveLibrary::remove (const juce::String& name)
{
    const auto file = getFileForName (name.trim());
    return file.existsAsFile() && file.deleteFile();
}

std::vector<GroovePreset> GrooveLibrary::list() const
{
    std::vector<GroovePreset> presets;

    if (! directory_.isDirectory())
        return presets;

    juce::Array<juce::File> files;
    directory_.findChildFiles (files, juce::File::findFiles, false, "*.json");

    for (const auto& file : files)
    {
        if (auto preset = GroovePreset::fromJson (juce::JSON::parse (file.loadFileAsString())))
            presets.push_back (std::move (*preset));
    }

    std::sort (presets.begin(), presets.end(),
               [] (const GroovePreset& a, const GroovePreset& b)
               {
                   return a.name.compareIgnoreCase (b.name) < 0;
               });

    return presets;
}

std::vector<GroovePreset> GrooveLibrary::listByTag (const juce::String& tag) const
{
    std::vector<GroovePreset> result;
    const auto trimmed = tag.trim();

    for (auto& preset : list())
        if (preset.tags.contains (trimmed, true))
            result.push_back (std::move (preset));

    return result;
}

bool GrooveLibrary::exportPreset (const GroovePreset& preset, const juce::File& jsonFile,
                                  juce::String& error) const
{
    error.clear();

    if (preset.name.trim().isEmpty())
    {
        error = "Preset name is empty";
        return false;
    }

    const auto parent = jsonFile.getParentDirectory();

    if (parent != juce::File{} && ! parent.exists())
    {
        const auto created = parent.createDirectory();

        if (created.failed())
        {
            error = created.getErrorMessage();
            return false;
        }
    }

    if (! jsonFile.replaceWithText (juce::JSON::toString (preset.toJson(), true)))
    {
        error = "Could not write JSON file: " + jsonFile.getFullPathName();
        return false;
    }

    return true;
}

std::optional<GroovePreset> GrooveLibrary::importPreset (const juce::File& jsonFile,
                                                         juce::String& error) const
{
    error.clear();

    if (! jsonFile.existsAsFile())
    {
        error = "Preset file not found: " + jsonFile.getFullPathName();
        return std::nullopt;
    }

    const auto preset = GroovePreset::fromJson (juce::JSON::parse (jsonFile.loadFileAsString()));

    if (! preset.has_value())
    {
        error = "Invalid preset JSON: " + jsonFile.getFileName();
        return std::nullopt;
    }

    return preset;
}

} // namespace prw
