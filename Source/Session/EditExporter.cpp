// SPDX-License-Identifier: AGPL-3.0-or-later
#include "Session/EditExporter.h"

#include <atomic>
#include <cmath>

namespace prw {

namespace {

bool prepareTargetFile (const juce::File& file, juce::String& error)
{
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

    if (file.existsAsFile() && ! file.deleteFile())
    {
        error = "Could not overwrite file: " + file.getFullPathName();
        return false;
    }

    return true;
}

} // namespace

bool EditExporter::renderToWav (tracktion::engine::Edit& edit,
                                const juce::File& file,
                                juce::String& error)
{
    Options options;
    options.file = file;
    return render (edit, options, error);
}

bool EditExporter::render (tracktion::engine::Edit& edit,
                           const Options& options,
                           juce::String& error)
{
    error.clear();

    if (! prepareTargetFile (options.file, error))
        return false;

    const auto fullLength = edit.getLength().inSeconds();

    if (! std::isfinite (fullLength) || fullLength <= 0.0)
    {
        error = "Edit is empty";
        return false;
    }

    const auto start = (std::isfinite (options.startSeconds) && options.startSeconds > 0.0)
                           ? options.startSeconds
                           : 0.0;

    if (start >= fullLength)
    {
        error = "Invalid export range";
        return false;
    }

    const auto requestedEnd = (std::isfinite (options.endSeconds) && options.endSeconds > 0.0)
                                  ? options.endSeconds
                                  : fullLength;

    if (requestedEnd <= start)
    {
        error = "Invalid export range";
        return false;
    }

    const auto end = juce::jmin (requestedEnd, fullLength);

    edit.getTransport().ensureContextAllocated();
    tracktion::engine::TransportControl::stopAllTransports (edit.engine, false, true);
    tracktion::engine::Renderer::turnOffAllPlugins (edit);

    juce::WavAudioFormat wavFormat;
    juce::FlacAudioFormat flacFormat;
    tracktion::engine::Renderer::Parameters params (edit);
    params.destFile = options.file;
    params.time = tracktion::TimeRange::between (
        tracktion::TimePosition::fromSeconds (start),
        tracktion::TimePosition::fromSeconds (end));
    params.tracksToDo = options.tracksToDo;
    params.bitDepth = (options.bitDepth == 16 || options.bitDepth == 24 || options.bitDepth == 32)
                          ? options.bitDepth
                          : 24;

    if (options.format == Format::Flac && params.bitDepth == 32)
        params.bitDepth = 24;

    params.sampleRateForAudio = (std::isfinite (options.sampleRate)
                                 && options.sampleRate >= 8000.0
                                 && options.sampleRate <= 192000.0)
                                    ? options.sampleRate
                                    : 44100.0;
    params.usePlugins = true;
    params.useMasterPlugins = options.useMasterPlugins;
    params.createMidiFile = options.format == Format::Midi;

    if (options.format == Format::Wav)
        params.audioFormat = &wavFormat;
    else if (options.format == Format::Flac)
        params.audioFormat = &flacFormat;

    std::atomic<float> renderProgress { 0.0f };
    bool cancelled = false;
    bool failed = false;
    juce::String taskError;

    {
        tracktion::engine::Renderer::RenderTask task ("PRW Export", params, &renderProgress, nullptr);

        while (true)
        {
            const auto status = task.runJob();

            if (task.errorMessage.isNotEmpty())
            {
                taskError = task.errorMessage;
                failed = true;
                break;
            }

            if (options.progress && ! options.progress (renderProgress.load()))
            {
                cancelled = true;
                break;
            }

            if (status == juce::ThreadPoolJob::jobHasFinished)
                break;
        }
    }

    tracktion::engine::Renderer::turnOffAllPlugins (edit);

    if (cancelled)
    {
        options.file.deleteFile();
        error = "Export cancelled";
        return false;
    }

    if (failed)
    {
        options.file.deleteFile();
        error = taskError.isNotEmpty() ? taskError : "Render failed";
        return false;
    }

    if (! options.file.existsAsFile() || options.file.getSize() == 0)
    {
        error = "Render produced no file";
        return false;
    }

    if (options.progress)
        options.progress (1.0);

    return true;
}

} // namespace prw
