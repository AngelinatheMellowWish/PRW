// SPDX-License-Identifier: AGPL-3.0-or-later
#include "Plugins/PluginScanner.h"

#include <algorithm>
#include <mutex>
#include <optional>

#include "Plugins/PluginBlacklist.h"
#include "Plugins/PluginSettings.h"

namespace prw {

namespace {

struct ScanCache {
    std::vector<juce::String> paths;
    std::vector<juce::int64> stamps;
    std::vector<juce::PluginDescription> plugins;
};

std::mutex& scanMutex()
{
    static std::mutex mutex;
    return mutex;
}

std::optional<ScanCache>& scanCache()
{
    static std::optional<ScanCache> cache;
    return cache;
}

std::vector<juce::String> directoryPaths (const std::vector<juce::File>& directories)
{
    std::vector<juce::String> paths;

    for (const auto& directory : directories)
        paths.push_back (directory.getFullPathName());

    return paths;
}

std::vector<juce::int64> directoryStamps (const std::vector<juce::File>& directories)
{
    std::vector<juce::int64> stamps;

    for (const auto& directory : directories)
        stamps.push_back (directory.isDirectory()
                              ? directory.getLastModificationTime().toMilliseconds()
                              : -1);

    return stamps;
}

std::vector<juce::File> collectBundles (const juce::File& directory,
                                        const juce::StringArray& blacklisted)
{
    std::vector<juce::File> result;

    if (! directory.isDirectory())
        return result;

    juce::Array<juce::File> bundles;
    directory.findChildFiles (bundles,
                              juce::File::findFiles | juce::File::findDirectories,
                              true, "*.vst3");

    for (const auto& bundle : bundles)
        if (! PluginBlacklist::matchesAny (blacklisted, bundle.getFullPathName()))
            result.push_back (bundle);

    return result;
}

std::vector<juce::PluginDescription> scanBundles (
    const std::vector<juce::File>& bundles, const PluginScanner::ScanProgress& progress)
{
    std::vector<juce::PluginDescription> result;
    juce::VST3PluginFormat format;
    const auto total = static_cast<int> (bundles.size());

    for (int index = 0; index < total; ++index)
    {
        const auto& bundle = bundles[static_cast<std::size_t> (index)];

        if (progress
            && ! progress (static_cast<double> (index) / static_cast<double> (total),
                           "Scanning " + bundle.getFileName()))
        {
            return result;
        }

        juce::OwnedArray<juce::PluginDescription> types;
        format.findAllTypesForFile (types, bundle.getFullPathName());

        for (const auto* description : types)
            if (description != nullptr)
                result.push_back (*description);
    }

    if (progress)
        progress (1.0, "Scan complete");

    return result;
}

juce::File pluginScanHostFile()
{
    const auto executable = juce::File::getSpecialLocation (juce::File::currentExecutableFile);

   #if JUCE_WINDOWS
    const auto name = juce::String ("PRW_PluginScanHost.exe");
   #else
    const auto name = juce::String ("PRW_PluginScanHost");
   #endif

    const auto sibling = executable.getSiblingFile (name);
    return sibling.existsAsFile() ? sibling : juce::File();
}

bool readScanProgress (const juce::File& progressFile, int& index, int& total,
                       juce::String& bundle)
{
    if (! progressFile.existsAsFile())
        return false;

    const auto parsed = juce::JSON::parse (progressFile.loadFileAsString());
    const auto* object = parsed.getDynamicObject();

    if (object == nullptr)
        return false;

    index = static_cast<int> (object->getProperty ("index"));
    total = static_cast<int> (object->getProperty ("total"));
    bundle = object->getProperty ("bundle").toString();
    return true;
}

std::vector<juce::PluginDescription> parseScanOutput (const juce::File& outputFile)
{
    std::vector<juce::PluginDescription> plugins;
    const auto parsed = juce::JSON::parse (outputFile.loadFileAsString());
    const auto* root = parsed.getDynamicObject();

    if (root == nullptr)
        return plugins;

    if (const auto* array = root->getProperty ("plugins").getArray())
    {
        for (const auto& item : *array)
        {
            const auto xml = juce::XmlDocument::parse (item.toString());

            if (xml == nullptr)
                continue;

            juce::PluginDescription description;

            if (description.loadFromXml (*xml))
                plugins.push_back (description);
        }
    }

    return plugins;
}

std::optional<std::vector<juce::PluginDescription>> scanBundlesOutOfProcess (
    std::vector<juce::File> bundles, const PluginScanner::ScanProgress& progress,
    bool& cancelled)
{
    cancelled = false;

    const auto host = pluginScanHostFile();

    if (! host.existsAsFile())
        return std::nullopt;

    if (progress && ! progress (0.0, "Preparing VST3 scan"))
    {
        cancelled = true;
        return std::vector<juce::PluginDescription>();
    }

    auto temp = juce::File::getSpecialLocation (juce::File::tempDirectory)
                    .getChildFile ("prw_scan_" + juce::Uuid().toString());

    if (! temp.createDirectory())
        return std::nullopt;

    const auto listFile = temp.getChildFile ("bundles.txt");
    const auto outputFile = temp.getChildFile ("plugins.json");
    const auto progressFile = temp.getChildFile ("progress.json");

    constexpr int maxAttempts = 5;

    for (int attempt = 0; attempt < maxAttempts && ! bundles.empty(); ++attempt)
    {
        juce::StringArray lines;

        for (const auto& bundle : bundles)
            lines.add (bundle.getFullPathName());

        listFile.replaceWithText (lines.joinIntoString ("\n"));
        outputFile.deleteFile();
        progressFile.deleteFile();

        juce::ChildProcess process;
        juce::StringArray command { host.getFullPathName(),
                                    "--list", listFile.getFullPathName(),
                                    "--out", outputFile.getFullPathName(),
                                    "--progress", progressFile.getFullPathName() };

        const auto started = process.start (command, 0);

        if (! started)
        {
            temp.deleteRecursively();
            return std::nullopt;
        }

        juce::String currentBundle;
        int index = 0;
        int total = 0;
        bool receivedProgress = false;
        int lastIndex = -1;
        int lastTotal = -1;
        juce::String lastBundle;
        constexpr juce::uint32 stallTimeoutMs = 20000;
        constexpr juce::uint32 totalTimeoutMs = 300000;
        const auto startedAt = juce::Time::getMillisecondCounter();
        auto lastProgressAt = startedAt;

        while (process.isRunning())
        {
            if (readScanProgress (progressFile, index, total, currentBundle)
                && currentBundle.isNotEmpty())
            {
                if (index != lastIndex || total != lastTotal || currentBundle != lastBundle)
                {
                    lastIndex = index;
                    lastTotal = total;
                    lastBundle = currentBundle;
                    lastProgressAt = juce::Time::getMillisecondCounter();
                }

                receivedProgress = true;

                if (progress)
                {
                    const auto value = total > 0 ? static_cast<double> (index)
                                                       / static_cast<double> (total)
                                                 : 0.0;

                    if (! progress (value, "Scanning "
                                               + juce::File (currentBundle).getFileName()))
                    {
                        cancelled = true;
                        process.kill();
                        process.waitForProcessToFinish (2000);
                        temp.deleteRecursively();
                        return std::vector<juce::PluginDescription>();
                    }
                }
            }

            const auto now = juce::Time::getMillisecondCounter();

            if (now - lastProgressAt >= stallTimeoutMs || now - startedAt >= totalTimeoutMs)
                break;

            juce::Thread::sleep (50);
        }

        const auto timedOut = process.isRunning();

        if (timedOut)
        {
            process.kill();
            process.waitForProcessToFinish (2000);
        }

        if (! receivedProgress)
            readScanProgress (progressFile, index, total, currentBundle);

        if (! timedOut && process.getExitCode() == 0 && outputFile.existsAsFile())
        {
            if (progress)
                progress (1.0, "Scan complete");

            auto plugins = parseScanOutput (outputFile);
            temp.deleteRecursively();
            return plugins;
        }

        if (currentBundle.isNotEmpty())
        {
            PluginBlacklist::instance().add (
                currentBundle, timedOut ? "Timed out during out-of-process scan"
                                        : "Crashed during out-of-process scan");

            const auto crashing = juce::File (currentBundle).getFullPathName();
            bundles.erase (std::remove_if (bundles.begin(), bundles.end(),
                                           [&crashing] (const juce::File& file)
                                           {
                                               return file.getFullPathName()
                                                          .equalsIgnoreCase (crashing);
                                           }),
                           bundles.end());
            continue;
        }

        temp.deleteRecursively();
        return std::nullopt;
    }

    temp.deleteRecursively();

    if (bundles.empty())
        return std::vector<juce::PluginDescription>();

    return std::nullopt;
}

} // namespace

std::vector<juce::PluginDescription> PluginScanner::scanDirectory (
    const juce::File& directory, const ScanProgress& progress)
{
    const auto bundles = collectBundles (directory, PluginBlacklist::instance().entries());
    return scanBundles (bundles, progress);
}

std::vector<juce::PluginDescription>
PluginScanner::scanDirectories (const std::vector<juce::File>& directories,
                                const ScanProgress& progress)
{
    const auto blacklisted = PluginBlacklist::instance().entries();
    std::vector<juce::File> bundles;

    for (const auto& directory : directories)
        for (const auto& bundle : collectBundles (directory, blacklisted))
            bundles.push_back (bundle);

    if (! bundles.empty())
    {
        bool cancelled = false;

        if (auto plugins = scanBundlesOutOfProcess (bundles, progress, cancelled))
            return *plugins;
    }

    return scanBundles (bundles, progress);
}

bool PluginScanner::isCacheValid (const std::vector<juce::File>& directories)
{
    const auto paths = directoryPaths (directories);
    const auto stamps = directoryStamps (directories);

    std::lock_guard<std::mutex> lock (scanMutex());
    auto& cache = scanCache();

    return cache.has_value() && cache->paths == paths && cache->stamps == stamps;
}

std::vector<juce::PluginDescription>
PluginScanner::scanDirectoriesCached (const std::vector<juce::File>& directories,
                                      const ScanProgress& progress)
{
    const auto paths = directoryPaths (directories);
    const auto stamps = directoryStamps (directories);

    {
        std::lock_guard<std::mutex> lock (scanMutex());
        auto& cache = scanCache();

        if (cache.has_value() && cache->paths == paths && cache->stamps == stamps)
        {
            if (progress)
                progress (1.0, "Using cached scan");

            return cache->plugins;
        }
    }

    bool cancelled = false;

    const auto wrapped = [&progress, &cancelled] (double value, const juce::String& message)
    {
        if (progress == nullptr)
            return true;

        if (! progress (value, message))
        {
            cancelled = true;
            return false;
        }

        return true;
    };

    auto plugins = scanDirectories (directories, wrapped);

    if (cancelled)
        return plugins;

    std::lock_guard<std::mutex> lock (scanMutex());
    scanCache() = ScanCache { paths, stamps, plugins };
    return plugins;
}

void PluginScanner::clearCache()
{
    std::lock_guard<std::mutex> lock (scanMutex());
    scanCache().reset();
}

std::vector<juce::PluginDescription> PluginScanner::scanDefaultLocations()
{
    return scanDirectories (PluginSettings::defaultDirectories());
}

} // namespace prw
