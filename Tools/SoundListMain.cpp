// SPDX-License-Identifier: AGPL-3.0-or-later
#include <algorithm>
#include <iostream>
#include <map>
#include <utility>
#include <vector>

#include <juce_core/juce_core.h>

#include "Sound/FluidSynthSource.h"
#include "Sound/StringCatalog.h"

using namespace prw;

namespace {

struct Options {
    juce::File assets;
    juce::File output;
    juce::File installedOutput;
};

struct Row {
    juce::String name;
    juce::String family;
    juce::String engine;
    juce::String license;
    juce::String source;
    juce::String location;
    juce::String packaging;
    juce::String status;
};

juce::String escapeCell (juce::String text)
{
    text = text.replaceCharacter ('|', '/');
    text = text.replaceCharacter ('\n', ' ');
    text = text.replaceCharacter ('\r', ' ');
    return text;
}

juce::String engineName (InstrumentEngine engine)
{
    return engine == InstrumentEngine::FluidSynth ? "FluidSynth" : "sfizz";
}

const StringInstrumentEntry* findEntryForPreset (const StringCatalog& catalog,
                                                 const juce::File& base,
                                                 const juce::File& file,
                                                 int bank, int preset)
{
    for (const auto& entry : catalog.entries())
    {
        if (entry.engine != InstrumentEngine::FluidSynth)
            continue;

        if (base.getChildFile (entry.path) == file && entry.bank == bank && entry.preset == preset)
            return &entry;
    }

    return nullptr;
}

const StringInstrumentEntry* findEntryForFile (const StringCatalog& catalog,
                                               const juce::File& base,
                                               const juce::File& file)
{
    for (const auto& entry : catalog.entries())
    {
        if (entry.engine != InstrumentEngine::FluidSynth)
            continue;

        if (base.getChildFile (entry.path) == file)
            return &entry;
    }

    return nullptr;
}

void append4OscPresets (const juce::File& assets, std::vector<Row>& rows)
{
    const auto presetFile = assets.getChildFile ("synth").getChildFile ("presets.json");

    if (! presetFile.existsAsFile())
        return;

    const auto parsed = juce::JSON::parse (presetFile.loadFileAsString());
    const auto* root = parsed.getDynamicObject();

    if (root == nullptr)
        return;

    const auto* presets = root->getProperty ("presets").getArray();

    if (presets == nullptr)
        return;

    for (const auto& value : *presets)
    {
        const auto* preset = value.isObject() ? value.getDynamicObject() : nullptr;

        if (preset == nullptr)
            continue;

        Row row;
        row.name = preset->getProperty ("name").toString();
        row.family = preset->getProperty ("family").toString();
        row.engine = "4OSC";
        row.license = preset->getProperty ("license").toString();
        row.source = "built-in";
        row.location = preset->getProperty ("id").toString();
        row.packaging = "bundled";
        row.status = "built-in";
        rows.push_back (std::move (row));
    }
}

bool isInstalledRow (const Row& row)
{
    return row.status == "installed" || row.status == "built-in";
}

juce::String buildAllMarkdown (const std::vector<Row>& rows)
{
    juce::String text;
    text << "# PRW Available Sounds\n\n";
    text << "Generated from `Assets/soundfonts/catalog.json`, installed `.sf2` presets and "
            "built-in 4OSC presets. This includes downloadable-but-not-installed entries.\n\n";
    text << "| Name | Family | Engine | License | Source | Location | Packaging | Status |\n";
    text << "|---|---|---|---|---|---|---|---|\n";

    for (const auto& row : rows)
    {
        text << "| " << escapeCell (row.name)
             << " | " << escapeCell (row.family)
             << " | " << escapeCell (row.engine)
             << " | " << escapeCell (row.license)
             << " | " << escapeCell (row.source)
             << " | " << escapeCell (row.location)
             << " | " << escapeCell (row.packaging)
             << " | " << escapeCell (row.status)
             << " |\n";
    }

    text << "\nTotal: " << static_cast<int> (rows.size()) << " entries.\n";
    return text;
}

juce::String buildInstalledMarkdown (const std::vector<Row>& allRows)
{
    std::vector<const Row*> installed;

    for (const auto& row : allRows)
        if (isInstalledRow (row))
            installed.push_back (&row);

    std::sort (installed.begin(), installed.end(), [] (const Row* a, const Row* b)
    {
        if (a->family != b->family)
            return a->family < b->family;

        const auto nameOrder = a->name.compareIgnoreCase (b->name);

        if (nameOrder != 0)
            return nameOrder < 0;

        return a->location < b->location;
    });

    std::map<juce::String, int> familyCounts;
    std::map<juce::String, int> engineCounts;

    for (const auto* row : installed)
    {
        ++familyCounts[row->family];
        ++engineCounts[row->engine];
    }

    juce::String text;
    text << "# PRW Installed Sounds\n\n";
    text << "This list contains only sounds that are currently installed or built in. "
            "Downloadable but uninstalled entries are in `AVAILABLE_SOUNDS.md`.\n\n";
    text << "Generated from installed `.sf2` files, installed catalog entries and built-in "
            "4OSC presets.\n\n";
    text << "## Summary\n\n";
    text << "Total: **" << static_cast<int> (installed.size()) << "** entries.\n\n";
    text << "| Family | Count |\n|---|---:|\n";

    for (const auto& [family, count] : familyCounts)
        text << "| " << escapeCell (family) << " | " << count << " |\n";

    text << "\n| Engine | Count |\n|---|---:|\n";

    for (const auto& [engine, count] : engineCounts)
        text << "| " << escapeCell (engine) << " | " << count << " |\n";

    text << "\n## Contents\n\n";

    for (const auto& [family, count] : familyCounts)
        text << "- " << escapeCell (family) << " - " << count << " entries\n";

    text << "\n## Sorted by Family\n\n";
    text << "| # | Name | Family | Engine | License | Location |\n";
    text << "|---:|---|---|---|---|---|\n";

    std::vector<std::pair<int, const Row*>> indexedRows;
    indexedRows.reserve (installed.size());
    int index = 1;

    for (const auto* row : installed)
    {
        indexedRows.emplace_back (index, row);
        text << "| " << index
             << " | " << escapeCell (row->name)
             << " | " << escapeCell (row->family)
             << " | " << escapeCell (row->engine)
             << " | " << escapeCell (row->license)
             << " | " << escapeCell (row->location)
             << " |\n";
        ++index;
    }

    auto alphabetical = indexedRows;
    std::sort (alphabetical.begin(), alphabetical.end(),
               [] (const std::pair<int, const Row*>& a,
                   const std::pair<int, const Row*>& b)
               {
                   const auto nameOrder = a.second->name.compareIgnoreCase (b.second->name);

                   if (nameOrder != 0)
                       return nameOrder < 0;

                   return a.first < b.first;
               });

    text << "\n## Name Index A-Z\n\n";
    text << "| # | Name | Family | Engine |\n";
    text << "|---:|---|---|---|\n";

    for (const auto& [rowIndex, row] : alphabetical)
    {
        text << "| " << rowIndex
             << " | " << escapeCell (row->name)
             << " | " << escapeCell (row->family)
             << " | " << escapeCell (row->engine)
             << " |\n";
    }

    return text;
}

} // namespace

int main (int argc, char* argv[])
{
    Options options;

    for (int index = 1; index < argc; ++index)
    {
        const juce::String argument (argv[index]);

        if (argument == "--assets" && index + 1 < argc)
            options.assets = juce::File::getCurrentWorkingDirectory().getChildFile (argv[++index]);
        else if (argument == "--out" && index + 1 < argc)
            options.output = juce::File::getCurrentWorkingDirectory().getChildFile (argv[++index]);
        else if (argument == "--installed-out" && index + 1 < argc)
            options.installedOutput = juce::File::getCurrentWorkingDirectory().getChildFile (argv[++index]);
        else if (argument == "--help" || argument == "-h")
        {
            std::cout << "Usage: PRW_SoundList --assets <Assets> [--out <file>] "
                         "[--installed-out <file>]\n";
            return 0;
        }
    }

    if (! options.assets.isDirectory())
    {
        std::cerr << "Assets directory not found: " << options.assets.getFullPathName() << "\n";
        return 1;
    }

    const auto catalogFile = options.assets.getChildFile ("soundfonts").getChildFile ("catalog.json");
    juce::String catalogError;
    const auto catalog = StringCatalog::fromFile (catalogFile, catalogError);

    if (catalogError.isNotEmpty())
        std::cerr << "Catalog warning: " << catalogError << "\n";

    const auto catalogBase = options.assets;
    const auto soundFontDirectory = options.assets.getChildFile ("soundfonts");
    std::vector<Row> rows;

    auto files = soundFontDirectory.findChildFiles (juce::File::findFiles, true, "*.sf2");
    files.sort();

    for (const auto& file : files)
    {
        const auto* fileEntry = findEntryForFile (catalog, catalogBase, file);
        const auto presets = FluidSynthSource::listPresets (file);

        for (const auto& preset : presets)
        {
            const auto* entry = findEntryForPreset (catalog, catalogBase, file,
                                                    preset.bank, preset.preset);

            Row row;
            row.name = entry != nullptr ? entry->name : preset.name;
            row.family = entry != nullptr ? entry->family : "GM";
            row.engine = "FluidSynth";
            row.license = fileEntry != nullptr ? fileEntry->license : "Unknown";
            row.source = fileEntry != nullptr ? fileEntry->sourceUrl : juce::String();
            row.location = file.getRelativePathFrom (soundFontDirectory) + " | "
                         + juce::String (preset.bank) + ":" + juce::String (preset.preset);
            row.packaging = fileEntry != nullptr && fileEntry->optional ? "optional" : "bundled";
            row.status = "installed";
            rows.push_back (std::move (row));
        }
    }

    for (const auto& entry : catalog.entries())
    {
        const auto file = catalogBase.getChildFile (entry.path);

        if (entry.engine == InstrumentEngine::FluidSynth && file.existsAsFile())
            continue;

        Row row;
        row.name = entry.name;
        row.family = entry.family;
        row.engine = engineName (entry.engine);
        row.license = entry.license;
        row.source = entry.sourceUrl;
        row.location = entry.path;
        row.packaging = entry.optional ? "optional" : "bundled";
        row.status = file.existsAsFile() ? "installed" : "not installed";
        rows.push_back (std::move (row));
    }

    append4OscPresets (options.assets, rows);

    std::sort (rows.begin(), rows.end(), [] (const Row& a, const Row& b)
    {
        if (a.family != b.family)
            return a.family < b.family;

        if (a.name != b.name)
            return a.name < b.name;

        return a.location < b.location;
    });

    const auto allText = buildAllMarkdown (rows);
    const auto installedText = buildInstalledMarkdown (rows);
    bool wroteFile = false;

    if (options.output != juce::File())
    {
        options.output.getParentDirectory().createDirectory();
        options.output.replaceWithText (allText);
        std::cout << "Wrote " << options.output.getFullPathName() << " ("
                  << static_cast<int> (rows.size()) << " entries)\n";
        wroteFile = true;
    }

    if (options.installedOutput != juce::File())
    {
        options.installedOutput.getParentDirectory().createDirectory();
        options.installedOutput.replaceWithText (installedText);
        std::cout << "Wrote " << options.installedOutput.getFullPathName() << "\n";
        wroteFile = true;
    }

    if (! wroteFile)
        std::cout << allText;

    return 0;
}
