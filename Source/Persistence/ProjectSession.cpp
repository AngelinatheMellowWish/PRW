// SPDX-License-Identifier: AGPL-3.0-or-later
#include "Persistence/ProjectSession.h"

#include <cmath>
#include <utility>

namespace prw {

namespace {

constexpr int maxRecentFiles = 8;

juce::String projectNameFromFile (const juce::File& file)
{
    auto name = file.getFileNameWithoutExtension();

    if (name.endsWithIgnoreCase (".prw"))
        name = name.dropLastCharacters (4);

    return name.isNotEmpty() ? name : juce::String ("Untitled");
}

} // namespace

ProjectSession::ProjectSession (juce::File settingsFile, juce::File autosaveDirectory,
                                int maxSnapshots)
    : settingsFile_ (std::move (settingsFile)),
      autosave_ (std::move (autosaveDirectory), maxSnapshots)
{
    loadSettings();
}

juce::File ProjectSession::defaultSettingsFile()
{
    return juce::File::getSpecialLocation (juce::File::userApplicationDataDirectory)
        .getChildFile ("PRW").getChildFile ("settings.json");
}

juce::File ProjectSession::defaultAutosaveDirectory()
{
    return juce::File::getSpecialLocation (juce::File::userApplicationDataDirectory)
        .getChildFile ("PRW").getChildFile ("Autosave");
}

void ProjectSession::reset()
{
    currentFile_ = juce::File();
    projectName_ = "Untitled";
    dirty_ = false;
}

bool ProjectSession::isDirty() const
{
    return dirty_;
}

void ProjectSession::markDirty()
{
    dirty_ = true;
}

void ProjectSession::clearDirty()
{
    dirty_ = false;
}

const juce::File& ProjectSession::currentFile() const
{
    return currentFile_;
}

juce::String ProjectSession::projectName() const
{
    return projectName_;
}

void ProjectSession::setProjectName (const juce::String& name)
{
    projectName_ = name.trim().isNotEmpty() ? name.trim() : juce::String ("Untitled");
}

bool ProjectSession::open (const juce::File& file, ProjectData& out, juce::String& error)
{
    auto project = ProjectSerializer::load (file, error);

    if (! project.has_value())
        return false;

    out = std::move (*project);
    currentFile_ = file;
    projectName_ = projectNameFromFile (file);
    dirty_ = false;
    addRecent (file);

    const auto projectDir = file.getParentDirectory();

    for (const auto& clip : out.arrangement.clips())
    {
        if (clip.audioFile.isEmpty() || juce::File::isAbsolutePath (clip.audioFile))
            continue;

        const auto resolved = projectDir.getChildFile (clip.audioFile);

        if (resolved.existsAsFile())
            out.arrangement.setClipAudioFile (clip.id, resolved.getFullPathName());
    }

    return true;
}

bool ProjectSession::save (const ProjectData& project, const juce::File& file,
                           juce::String& error)
{
    auto copy = project;
    copy.name = projectNameFromFile (file);

    const auto projectDir = file.getParentDirectory();

    for (const auto& clip : project.arrangement.clips())
    {
        if (clip.audioFile.isEmpty() || ! juce::File::isAbsolutePath (clip.audioFile))
            continue;

        const auto relative = juce::File (clip.audioFile).getRelativePathFrom (projectDir);

        if (! relative.startsWith ("..") && ! juce::File::isAbsolutePath (relative))
            copy.arrangement.setClipAudioFile (clip.id, relative);
    }

    if (! ProjectSerializer::save (copy, file, error))
        return false;

    currentFile_ = file;
    projectName_ = copy.name;
    dirty_ = false;
    addRecent (file);
    return true;
}

bool ProjectSession::saveCurrent (const ProjectData& project, juce::String& error)
{
    if (! currentFile_.existsAsFile())
    {
        error = "No project file selected. Use Save As.";
        return false;
    }

    return save (project, currentFile_, error);
}

juce::StringArray ProjectSession::recentFiles() const
{
    return recentFiles_;
}

void ProjectSession::addRecent (const juce::File& file)
{
    if (! file.existsAsFile())
        return;

    const auto path = file.getFullPathName();
    recentFiles_.removeString (path, true);
    recentFiles_.insert (0, path);

    while (recentFiles_.size() > maxRecentFiles)
        recentFiles_.remove (recentFiles_.size() - 1);

    saveSettings();
}

juce::String ProjectSession::language() const
{
    return language_;
}

void ProjectSession::setLanguage (const juce::String& language)
{
    const auto trimmed = language.trim().toLowerCase();

    if (trimmed.isEmpty() || trimmed == language_)
        return;

    language_ = trimmed;
    saveSettings();
}

float ProjectSession::uiScale() const
{
    return uiScale_;
}

void ProjectSession::setUiScale (float scale)
{
    const auto clamped = juce::jlimit (0.75f, 3.0f, scale);

    if (std::abs (clamped - uiScale_) < 1.0e-4f)
        return;

    uiScale_ = clamped;
    saveSettings();
}

int ProjectSession::autosaveSeconds() const
{
    return autosaveSeconds_;
}

void ProjectSession::setAutosaveSeconds (int seconds)
{
    const auto clamped = juce::jlimit (0, 3600, seconds);

    if (clamped == autosaveSeconds_)
        return;

    autosaveSeconds_ = clamped;
    saveSettings();
}

AutosaveService& ProjectSession::autosaveService()
{
    return autosave_;
}

const AutosaveService& ProjectSession::autosaveService() const
{
    return autosave_;
}

bool ProjectSession::autosave (const ProjectData& project, juce::String& error)
{
    if (! dirty_)
        return true;

    return autosave_.saveSnapshot (project, error);
}

bool ProjectSession::hasRecoverableSnapshot() const
{
    return autosave_.latestSnapshot().existsAsFile();
}

bool ProjectSession::loadLatestSnapshot (ProjectData& out, juce::String& error) const
{
    auto project = ProjectSerializer::load (autosave_.latestSnapshot(), error);

    if (! project.has_value())
        return false;

    out = std::move (*project);
    return true;
}

void ProjectSession::beginSession()
{
    autosave_.beginSession();
}

void ProjectSession::endSession()
{
    autosave_.endSession();
}

bool ProjectSession::hasCrashMarker() const
{
    return autosave_.hasCrashMarker();
}

void ProjectSession::loadSettings()
{
    if (! settingsFile_.existsAsFile())
        return;

    const auto parsed = juce::JSON::parse (settingsFile_.loadFileAsString());

    if (! parsed.isObject())
        return;

    const auto* root = parsed.getDynamicObject();

    if (root == nullptr)
        return;

    const auto savedLanguage = root->getProperty ("language").toString().trim().toLowerCase();

    if (savedLanguage.isNotEmpty())
        language_ = savedLanguage;

    const auto savedScale = static_cast<double> (root->getProperty ("uiScale"));

    if (savedScale > 0.0)
        uiScale_ = juce::jlimit (0.75f, 3.0f, static_cast<float> (savedScale));

    if (root->hasProperty ("autosaveSeconds"))
        autosaveSeconds_ = juce::jlimit (0, 3600,
                                         static_cast<int> (root->getProperty ("autosaveSeconds")));

    if (const auto* recent = root->getProperty ("recent").getArray())
    {
        for (const auto& value : *recent)
        {
            const auto path = value.toString();

            if (path.isNotEmpty() && ! recentFiles_.contains (path))
                recentFiles_.add (path);
        }
    }
}

void ProjectSession::saveSettings() const
{
    const auto parent = settingsFile_.getParentDirectory();

    if (! parent.isDirectory())
        parent.createDirectory();

    juce::Array<juce::var> recent;

    for (const auto& path : recentFiles_)
        recent.add (path);

    auto* root = new juce::DynamicObject();
    root->setProperty ("language", language_);
    root->setProperty ("uiScale", uiScale_);
    root->setProperty ("autosaveSeconds", autosaveSeconds_);
    root->setProperty ("recent", recent);
    settingsFile_.replaceWithText (juce::JSON::toString (juce::var (root), true));
}

} // namespace prw
