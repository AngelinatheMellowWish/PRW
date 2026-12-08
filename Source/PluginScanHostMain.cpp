// SPDX-License-Identifier: AGPL-3.0-or-later
#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_core/juce_core.h>
#include <juce_gui_basics/juce_gui_basics.h>

namespace {

juce::String argumentValue (const juce::StringArray& arguments, const juce::String& key)
{
    for (int index = 0; index < arguments.size() - 1; ++index)
        if (arguments[index] == key)
            return arguments[index + 1];

    return {};
}

void writeProgress (const juce::File& file, int index, int total, const juce::String& bundle)
{
    auto* object = new juce::DynamicObject();
    object->setProperty ("index", index);
    object->setProperty ("total", total);
    object->setProperty ("bundle", bundle);
    file.replaceWithText (juce::JSON::toString (juce::var (object), true));
}

} // namespace

int main (int argc, char* argv[])
{
    juce::ScopedJuceInitialiser_GUI guiInitialiser;

    juce::StringArray arguments;

    for (int index = 1; index < argc; ++index)
        arguments.add (juce::String (argv[index]));

    const auto listPath = argumentValue (arguments, "--list");
    const auto outputPath = argumentValue (arguments, "--out");
    const auto progressPath = argumentValue (arguments, "--progress");

    if (listPath.isEmpty() || outputPath.isEmpty() || progressPath.isEmpty())
        return 2;

    const juce::File listFile (listPath);
    const juce::File outputFile (outputPath);
    const juce::File progressFile (progressPath);

    juce::StringArray lines;
    listFile.readLines (lines);

    juce::StringArray bundles;

    for (const auto& line : lines)
        if (line.trim().isNotEmpty())
            bundles.add (line.trim());

    const auto total = bundles.size();

    if (! outputFile.getParentDirectory().isDirectory())
        outputFile.getParentDirectory().createDirectory();

    writeProgress (progressFile, 0, total, {});

    juce::VST3PluginFormat format;
    juce::Array<juce::var> plugins;

    for (int index = 0; index < total; ++index)
    {
        const auto& bundle = bundles[index];
        writeProgress (progressFile, index, total, bundle);

        juce::OwnedArray<juce::PluginDescription> types;
        format.findAllTypesForFile (types, bundle);

        for (const auto* description : types)
            if (description != nullptr)
                if (const auto xml = description->createXml())
                    plugins.add (xml->toString());
    }

    auto* root = new juce::DynamicObject();
    root->setProperty ("plugins", plugins);
    outputFile.replaceWithText (juce::JSON::toString (juce::var (root), true));
    writeProgress (progressFile, total, total, {});

    return 0;
}
