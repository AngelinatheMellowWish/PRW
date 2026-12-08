// SPDX-License-Identifier: AGPL-3.0-or-later
#include "Persistence/ProjectSerializer.h"

#include <cmath>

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

double readNumber (const juce::var& value, double fallback)
{
    if (value.isInt() || value.isInt64())
        return static_cast<double> (static_cast<juce::int64> (value));

    if (value.isDouble())
    {
        const auto number = static_cast<double> (value);

        if (std::isfinite (number))
            return number;
    }

    return fallback;
}

} // namespace

juce::var ProjectTrackState::toJson() const
{
    auto* object = new juce::DynamicObject();
    object->setProperty ("sourceType", sourceType);
    object->setProperty ("path", path);
    object->setProperty ("bank", bank);
    object->setProperty ("preset", preset);
    object->setProperty ("stateXml", stateXml);
    object->setProperty ("articulation", articulationName (articulation));
    object->setProperty ("mapper", mapper.toJson());
    object->setProperty ("velocityLayerStrength", velocityLayerStrength);
    return juce::var (object);
}

std::optional<ProjectTrackState> ProjectTrackState::fromJson (const juce::var& json)
{
    if (! json.isObject())
        return std::nullopt;

    const auto* object = json.getDynamicObject();

    if (object == nullptr)
        return std::nullopt;

    ProjectTrackState state;
    const auto sourceType = object->getProperty ("sourceType").toString().trim();

    if (sourceType.isNotEmpty())
        state.sourceType = sourceType;

    state.path = object->getProperty ("path").toString();
    state.bank = readInt (object->getProperty ("bank")).value_or (0);
    state.preset = readInt (object->getProperty ("preset")).value_or (0);
    state.stateXml = object->getProperty ("stateXml").toString();

    if (const auto articulation = articulationFromName (
            object->getProperty ("articulation").toString()))
        state.articulation = *articulation;

    state.mapper = ArticulationMapper::fromJson (object->getProperty ("mapper"));
    state.velocityLayerStrength = juce::jlimit (
        0.0f, 1.0f, static_cast<float> (readNumber (
                           object->getProperty ("velocityLayerStrength"), 0.5)));
    return state;
}

juce::var ProjectPluginState::toJson() const
{
    auto* object = new juce::DynamicObject();
    object->setProperty ("track", track);
    object->setProperty ("descriptionXml", descriptionXml);
    object->setProperty ("stateXml", stateXml);
    object->setProperty ("bypassed", bypassed);
    return juce::var (object);
}

std::optional<ProjectPluginState> ProjectPluginState::fromJson (const juce::var& json)
{
    if (! json.isObject())
        return std::nullopt;

    const auto* object = json.getDynamicObject();

    if (object == nullptr)
        return std::nullopt;

    ProjectPluginState state;
    state.track = juce::jmax (0, readInt (object->getProperty ("track")).value_or (0));
    state.descriptionXml = object->getProperty ("descriptionXml").toString();
    state.stateXml = object->getProperty ("stateXml").toString();
    state.bypassed = static_cast<bool> (object->getProperty ("bypassed"));

    if (state.descriptionXml.isEmpty())
        return std::nullopt;

    return state;
}

juce::var ProjectSerializer::toJson (const ProjectData& project)
{
    juce::Array<juce::var> assets;

    for (const auto& asset : project.assetPaths)
        assets.add (asset);

    juce::Array<juce::var> collapsedGroups;

    for (const auto& group : project.collapsedGroups)
        collapsedGroups.add (group);

    juce::Array<juce::var> grooves;

    for (const auto& groove : project.grooves)
        grooves.add (groove.toJson());

    juce::Array<juce::var> instruments;

    for (const auto& instrument : project.instruments)
        instruments.add (instrument.toJson());

    juce::Array<juce::var> trackStates;

    for (const auto& track : project.trackStates)
        trackStates.add (track.toJson());

    juce::Array<juce::var> externalPlugins;

    for (const auto& plugin : project.externalPlugins)
        externalPlugins.add (plugin.toJson());

    juce::Array<juce::var> trackPianoRolls;

    for (const auto& pianoRoll : project.trackPianoRolls)
        trackPianoRolls.add (pianoRoll.toJson());

    auto* root = new juce::DynamicObject();
    root->setProperty ("schemaVersion", project.schemaVersion);
    root->setProperty ("name", project.name);
    root->setProperty ("sampleRate", project.sampleRate);
    root->setProperty ("tempoBpm", project.tempoBpm);
    root->setProperty ("timeSigNumerator", project.timeSigNumerator);
    root->setProperty ("timeSigDenominator", project.timeSigDenominator);
    root->setProperty ("metronomeVolume", project.metronomeVolume);
    root->setProperty ("metronomeEmphasis", project.metronomeEmphasis);
    root->setProperty ("metronomeRecordingOnly", project.metronomeRecordingOnly);
    root->setProperty ("metronomeOutputDevice", project.metronomeOutputDevice);
    root->setProperty ("arrangement", project.arrangement.toJson());
    root->setProperty ("sections", project.sections.toJson());
    root->setProperty ("mixer", project.mixer.toJson());
    root->setProperty ("automation", project.automation.toJson());
    root->setProperty ("session", project.session.toJson());
    root->setProperty ("steps", project.steps.toJson());
    root->setProperty ("pianoRoll", project.pianoRoll.toJson());
    root->setProperty ("trackPianoRolls", trackPianoRolls);
    root->setProperty ("assetPaths", assets);
    root->setProperty ("collapsedGroups", collapsedGroups);
    root->setProperty ("grooves", grooves);
    root->setProperty ("instruments", instruments);
    root->setProperty ("trackStates", trackStates);
    root->setProperty ("externalPlugins", externalPlugins);
    return juce::var (root);
}

std::optional<ProjectData> ProjectSerializer::fromJson (const juce::var& json)
{
    if (! json.isObject())
        return std::nullopt;

    const auto* root = json.getDynamicObject();

    if (root == nullptr)
        return std::nullopt;

    const auto version = readInt (root->getProperty ("schemaVersion"))
                             .value_or (ProjectData::currentSchemaVersion);

    if (version > ProjectData::currentSchemaVersion)
        return std::nullopt;

    ProjectData project;
    project.schemaVersion = ProjectData::currentSchemaVersion;
    project.name = root->getProperty ("name").toString();

    if (project.name.isEmpty())
        project.name = "Untitled";

    project.sampleRate = readNumber (root->getProperty ("sampleRate"), 48000.0);
    project.tempoBpm = juce::jlimit (20.0, 300.0,
                                     readNumber (root->getProperty ("tempoBpm"), 120.0));
    project.timeSigNumerator = juce::jlimit (1, 32,
                                             readInt (root->getProperty ("timeSigNumerator")).value_or (4));
    project.timeSigDenominator = juce::jlimit (1, 32,
                                               readInt (root->getProperty ("timeSigDenominator")).value_or (4));
    project.metronomeVolume = juce::jlimit (0.2f, 1.0f,
                                            static_cast<float> (readNumber (root->getProperty ("metronomeVolume"), 0.6)));
    project.metronomeEmphasis = static_cast<bool> (root->getProperty ("metronomeEmphasis"));
    project.metronomeRecordingOnly = static_cast<bool> (root->getProperty ("metronomeRecordingOnly"));
    project.metronomeOutputDevice = root->getProperty ("metronomeOutputDevice").toString();
    project.arrangement = ArrangementModel::fromJson (root->getProperty ("arrangement"));
    project.sections = SectionProvider::fromJson (root->getProperty ("sections"));
    project.mixer = MixerModel::fromJson (root->getProperty ("mixer"));
    project.automation = AutomationModel::fromJson (root->getProperty ("automation"));
    project.session = ClipLauncher::fromJson (root->getProperty ("session"));
    project.steps = Pattern::fromJson (root->getProperty ("steps"));
    project.pianoRoll = PianoRollModel::fromJson (root->getProperty ("pianoRoll"));

    if (const auto* pianoRolls = root->getProperty ("trackPianoRolls").getArray())
        for (const auto& pianoRoll : *pianoRolls)
            project.trackPianoRolls.push_back (PianoRollModel::fromJson (pianoRoll));

    if (const auto* assets = root->getProperty ("assetPaths").getArray())
        for (const auto& asset : *assets)
            project.assetPaths.add (asset.toString());

    if (const auto* groups = root->getProperty ("collapsedGroups").getArray())
        for (const auto& group : *groups)
            project.collapsedGroups.addIfNotAlreadyThere (group.toString());

    if (const auto* grooves = root->getProperty ("grooves").getArray())
        for (const auto& groove : *grooves)
            project.grooves.push_back (FaderRhythm::fromJson (groove));

    if (const auto* instruments = root->getProperty ("instruments").getArray())
        for (const auto& instrument : *instruments)
            if (auto descriptor = InstrumentDescriptor::fromJson (instrument))
                project.instruments.push_back (*descriptor);

    if (const auto* trackStates = root->getProperty ("trackStates").getArray())
        for (const auto& track : *trackStates)
            if (auto state = ProjectTrackState::fromJson (track))
                project.trackStates.push_back (*state);

    if (const auto* externalPlugins = root->getProperty ("externalPlugins").getArray())
        for (const auto& plugin : *externalPlugins)
            if (auto state = ProjectPluginState::fromJson (plugin))
                project.externalPlugins.push_back (*state);

    return project;
}

bool ProjectSerializer::save (const ProjectData& project, const juce::File& file, juce::String& error)
{
    error.clear();

    const auto parent = file.getParentDirectory();

    if (parent != juce::File{} && ! parent.exists())
    {
        const auto created = parent.createDirectory();

        if (created.failed())
        {
            error = created.getErrorMessage();
            return false;
        }
    }

    if (! file.replaceWithText (juce::JSON::toString (toJson (project), true)))
    {
        error = "Could not write project file: " + file.getFullPathName();
        return false;
    }

    return true;
}

std::optional<ProjectData> ProjectSerializer::load (const juce::File& file, juce::String& error)
{
    error.clear();

    if (! file.existsAsFile())
    {
        error = "Project file not found: " + file.getFullPathName();
        return std::nullopt;
    }

    const auto parsed = juce::JSON::parse (file.loadFileAsString());

    if (! parsed.isObject())
    {
        error = "Invalid project JSON: " + file.getFileName();
        return std::nullopt;
    }

    auto project = fromJson (parsed);

    if (! project.has_value())
    {
        error = "Unsupported project schema version";
        return std::nullopt;
    }

    return project;
}

} // namespace prw
