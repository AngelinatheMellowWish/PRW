// SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include <juce_core/juce_core.h>

namespace tracktion { inline namespace engine { class Edit; class TransportControl; } }

namespace prw {

enum class CountInMode {
    None,
    OneBeat,
    TwoBeats,
    OneBar,
    TwoBars
};

/** Thin, UI-free wrapper over a Tracktion Edit's transport.

    All mutating methods must be called on the JUCE message thread. The wrapped
    Edit must outlive this controller.
*/
class TransportController {
public:
    explicit TransportController(tracktion::engine::Edit& edit);

    void play();
    /** Stops playback. Calls stop(false, false), so the playhead stays where it is. */
    void stop();
    [[nodiscard]] bool isPlaying() const;

    /** Sets the tempo at the start of the edit, clamped to [20, 300] BPM. */
    void setTempoBpm(double bpm);
    double tempoBpm() const;

    void setPositionSeconds(double seconds);
    double positionSeconds() const;

    void setPositionBeats(double beats);
    double positionBeats() const;

    /** Sets and enables the loop region.

        Returns false for non-finite or negative starts, start >= end, or a
        range that collapses after Tracktion clamps it. On failure the previous
        loop range and looping state are left unchanged.
    */
    [[nodiscard]] bool setLoopRegion(double startSeconds, double endSeconds);

    /** Enables or disables looping independently of the loop range. */
    [[nodiscard]] bool setLoopEnabled(bool enabled);

    [[nodiscard]] bool hasLoop() const;
    double loopStartSeconds() const;
    double loopEndSeconds() const;

    void setPunchInOut(bool enabled);
    bool isPunchInOut() const;
    bool setPunchRangeSeconds(double startSeconds, double endSeconds);
    double punchStartSeconds() const;
    double punchEndSeconds() const;

    void setCountInMode(CountInMode mode);
    CountInMode countInMode() const;
    int countInBeats() const;

    /** Enables or disables the metronome click track. */
    void setMetronomeEnabled(bool enabled);
    bool isMetronomeEnabled() const;

    /** Sets the metronome click level, clamped to [0.2, 1.0] by Tracktion. */
    void setMetronomeVolume(float gain);
    float metronomeVolume() const;

    /** Toggles the accented click on the first beat of each bar. */
    void setMetronomeEmphasis(bool enabled);
    bool metronomeEmphasis() const;

    /** Makes the click audible only while recording. */
    void setMetronomeRecordingOnly(bool enabled);
    bool metronomeRecordingOnly() const;

    /** Routes the click to a named output device; empty selects the default. */
    void setMetronomeOutputDevice(const juce::String& deviceName);
    juce::String metronomeOutputDevice() const;
    bool isMetronomeOutputDefault() const;

    /** Sets the time signature at the start of the edit.

        Numerator must be in [1, 32]; denominator must be one of
        1, 2, 4, 8, 16 or 32. Invalid values are rejected and the previous
        signature is left unchanged.
    */
    [[nodiscard]] bool setTimeSignature(int numerator, int denominator);
    int timeSignatureNumerator() const;
    int timeSignatureDenominator() const;

    tracktion::engine::TransportControl& native() noexcept;
    const tracktion::engine::TransportControl& native() const noexcept;

private:
    /** Toggles TransportControl::looping, an @internal juce::CachedValue in the
        pinned Tracktion Engine v3.2.0. Isolated here because there is no public
        setLooping() API; the static_assert in the .cpp fails the build if the
        member type changes when the pin moves.
    */
    void setLoopingInternal(bool enabled);

    tracktion::engine::Edit& edit_;
};

} // namespace prw
