// SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include <functional>

#include <tracktion_engine/tracktion_engine.h>

namespace prw {

class EditExporter {
public:
    enum class Format {
        Wav,
        Flac,
        Midi
    };

    struct Options {
        Format format = Format::Wav;
        juce::File file;
        int bitDepth = 24;
        double sampleRate = 44100.0;
        double startSeconds = 0.0;
        double endSeconds = -1.0;
        juce::BigInteger tracksToDo;
        bool useMasterPlugins = true;
        std::function<bool (double)> progress;
    };

    static bool renderToWav (tracktion::engine::Edit& edit,
                             const juce::File& file,
                             juce::String& error);

    static bool render (tracktion::engine::Edit& edit,
                        const Options& options,
                        juce::String& error);
};

} // namespace prw
