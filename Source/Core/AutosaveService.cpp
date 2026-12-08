// SPDX-License-Identifier: AGPL-3.0-or-later
#include "Core/AutosaveService.h"

#include <algorithm>
#include <utility>

namespace prw {

AutosaveService::AutosaveService (juce::File directory, int maxSnapshots)
    : directory_ (std::move (directory)),
      maxSnapshots_ (juce::jmax (1, maxSnapshots))
{
}

const juce::File& AutosaveService::getDirectory() const
{
    return directory_;
}

int AutosaveService::getMaxSnapshots() const
{
    return maxSnapshots_;
}

void AutosaveService::markDirty()
{
    dirty_ = true;
}

bool AutosaveService::isDirty() const
{
    return dirty_;
}

void AutosaveService::clearDirty()
{
    dirty_ = false;
}

bool AutosaveService::saveSnapshot (const ProjectData& project, juce::String& error)
{
    if (! directory_.isDirectory())
    {
        const auto created = directory_.createDirectory();

        if (created.failed())
        {
            error = created.getErrorMessage();
            return false;
        }
    }

    juce::File file;

    do
    {
        file = directory_.getChildFile ("autosave-" + juce::String (counter_).paddedLeft ('0', 6) + ".json");
        ++counter_;
    }
    while (file.existsAsFile());

    if (! ProjectSerializer::save (project, file, error))
        return false;

    dirty_ = false;

    auto all = snapshots();

    while (static_cast<int> (all.size()) > maxSnapshots_)
    {
        all.front().deleteFile();
        all.erase (all.begin());
    }

    return true;
}

std::vector<juce::File> AutosaveService::snapshots() const
{
    std::vector<juce::File> result;

    if (! directory_.isDirectory())
        return result;

    juce::Array<juce::File> files;
    directory_.findChildFiles (files, juce::File::findFiles, false, "autosave-*.json");

    for (const auto& file : files)
        result.push_back (file);

    std::sort (result.begin(), result.end(),
               [] (const juce::File& a, const juce::File& b)
               {
                   return a.getFileName() < b.getFileName();
               });

    return result;
}

juce::File AutosaveService::latestSnapshot() const
{
    const auto all = snapshots();
    return all.empty() ? juce::File() : all.back();
}

juce::File AutosaveService::markerFile() const
{
    return directory_.getChildFile ("session.lock");
}

void AutosaveService::beginSession()
{
    if (! directory_.isDirectory())
        directory_.createDirectory();

    markerFile().replaceWithText ("active");
}

void AutosaveService::endSession()
{
    markerFile().deleteFile();
}

bool AutosaveService::hasCrashMarker() const
{
    return markerFile().existsAsFile();
}

} // namespace prw
