// SPDX-License-Identifier: AGPL-3.0-or-later
#include "Audio/TransportController.h"
#include <tracktion_engine/tracktion_engine.h>
#include <cmath>
#include <type_traits>

namespace prw {

static_assert(std::is_same_v<decltype(tracktion::engine::TransportControl::looping),
                             juce::CachedValue<bool>>,
              "TransportControl::looping layout changed since Tracktion Engine v3.2.0; "
              "update TransportController::setLoopingInternal");

TransportController::TransportController(tracktion::engine::Edit& edit)
    : edit_(edit)
{
}

void TransportController::play()
{
    jassert (juce::MessageManager::existsAndIsCurrentThread());
    edit_.getTransport().play(false);
}

void TransportController::stop()
{
    jassert (juce::MessageManager::existsAndIsCurrentThread());
    edit_.getTransport().stop(false, false);
}

bool TransportController::isPlaying() const
{
    return edit_.getTransport().isPlaying();
}

void TransportController::setTempoBpm(double bpm)
{
    jassert (juce::MessageManager::existsAndIsCurrentThread());

    const auto clamped = juce::jlimit(20.0, 300.0, bpm);
    edit_.tempoSequence.getTempoAt(tracktion::TimePosition{}).setBpm(clamped);
}

double TransportController::tempoBpm() const
{
    return edit_.tempoSequence.getBpmAt(tracktion::TimePosition{});
}

void TransportController::setPositionSeconds(double seconds)
{
    jassert (juce::MessageManager::existsAndIsCurrentThread());
    edit_.getTransport().setPosition(tracktion::TimePosition::fromSeconds(seconds));
}

double TransportController::positionSeconds() const
{
    return edit_.getTransport().getPosition().inSeconds();
}

void TransportController::setPositionBeats(double beats)
{
    jassert (juce::MessageManager::existsAndIsCurrentThread());

    const auto time = edit_.tempoSequence.toTime(tracktion::BeatPosition::fromBeats(beats));
    edit_.getTransport().setPosition(time);
}

double TransportController::positionBeats() const
{
    return edit_.tempoSequence.toBeats(edit_.getTransport().getPosition()).inBeats();
}

bool TransportController::setLoopRegion(double startSeconds, double endSeconds)
{
    jassert (juce::MessageManager::existsAndIsCurrentThread());

    if (! std::isfinite(startSeconds) || ! std::isfinite(endSeconds)
        || startSeconds < 0.0 || startSeconds >= endSeconds)
        return false;

    auto& transport = edit_.getTransport();
    const auto previousRange = transport.getLoopRange();

    transport.setLoopRange(tracktion::TimeRange::between(
        tracktion::TimePosition::fromSeconds(startSeconds),
        tracktion::TimePosition::fromSeconds(endSeconds)));

    if (transport.getLoopRange().getLength().inSeconds() <= 0.0)
    {
        transport.setLoopRange(previousRange);
        return false;
    }

    setLoopingInternal(true);
    return true;
}

bool TransportController::setLoopEnabled(bool enabled)
{
    jassert (juce::MessageManager::existsAndIsCurrentThread());
    setLoopingInternal(enabled);
    return true;
}

void TransportController::setLoopingInternal(bool enabled)
{
    edit_.getTransport().looping = enabled;
}

bool TransportController::hasLoop() const
{
    return native().looping.get();
}

double TransportController::loopStartSeconds() const
{
    return edit_.getTransport().getLoopRange().getStart().inSeconds();
}

double TransportController::loopEndSeconds() const
{
    return edit_.getTransport().getLoopRange().getEnd().inSeconds();
}

void TransportController::setPunchInOut(bool enabled)
{
    jassert (juce::MessageManager::existsAndIsCurrentThread());
    edit_.recordingPunchInOut = enabled;
}

bool TransportController::isPunchInOut() const
{
    return edit_.recordingPunchInOut.get();
}

bool TransportController::setPunchRangeSeconds(double startSeconds, double endSeconds)
{
    jassert (juce::MessageManager::existsAndIsCurrentThread());

    if (! std::isfinite (startSeconds) || ! std::isfinite (endSeconds)
        || startSeconds < 0.0 || startSeconds >= endSeconds)
        return false;

    edit_.getTransport().setLoopRange (tracktion::TimeRange::between (
        tracktion::TimePosition::fromSeconds (startSeconds),
        tracktion::TimePosition::fromSeconds (endSeconds)));

    return edit_.getTransport().getLoopRange().getLength().inSeconds() > 0.0;
}

double TransportController::punchStartSeconds() const
{
    return edit_.getTransport().getLoopRange().getStart().inSeconds();
}

double TransportController::punchEndSeconds() const
{
    return edit_.getTransport().getLoopRange().getEnd().inSeconds();
}

void TransportController::setCountInMode(CountInMode mode)
{
    using CountIn = tracktion::engine::Edit::CountIn;
    jassert (juce::MessageManager::existsAndIsCurrentThread());

    switch (mode)
    {
        case CountInMode::None:     edit_.setCountInMode (CountIn::none); break;
        case CountInMode::OneBeat:  edit_.setCountInMode (CountIn::oneBeat); break;
        case CountInMode::TwoBeats: edit_.setCountInMode (CountIn::twoBeat); break;
        case CountInMode::OneBar:   edit_.setCountInMode (CountIn::oneBar); break;
        case CountInMode::TwoBars:  edit_.setCountInMode (CountIn::twoBar); break;
    }
}

CountInMode TransportController::countInMode() const
{
    using CountIn = tracktion::engine::Edit::CountIn;

    switch (edit_.getCountInMode())
    {
        case CountIn::oneBeat:  return CountInMode::OneBeat;
        case CountIn::twoBeat:  return CountInMode::TwoBeats;
        case CountIn::oneBar:   return CountInMode::OneBar;
        case CountIn::twoBar:   return CountInMode::TwoBars;
        case CountIn::none:
        default:                return CountInMode::None;
    }
}

int TransportController::countInBeats() const
{
    return edit_.getNumCountInBeats();
}

void TransportController::setMetronomeEnabled(bool enabled)
{
    jassert (juce::MessageManager::existsAndIsCurrentThread());
    edit_.clickTrackEnabled = enabled;
}

bool TransportController::isMetronomeEnabled() const
{
    return edit_.clickTrackEnabled.get();
}

void TransportController::setMetronomeVolume(float gain)
{
    jassert (juce::MessageManager::existsAndIsCurrentThread());
    edit_.setClickTrackVolume (gain);
}

float TransportController::metronomeVolume() const
{
    return edit_.getClickTrackVolume();
}

void TransportController::setMetronomeEmphasis(bool enabled)
{
    jassert (juce::MessageManager::existsAndIsCurrentThread());
    edit_.clickTrackEmphasiseBars = enabled;
}

bool TransportController::metronomeEmphasis() const
{
    return edit_.clickTrackEmphasiseBars.get();
}

void TransportController::setMetronomeRecordingOnly(bool enabled)
{
    jassert (juce::MessageManager::existsAndIsCurrentThread());
    edit_.clickTrackRecordingOnly = enabled;
}

bool TransportController::metronomeRecordingOnly() const
{
    return edit_.clickTrackRecordingOnly.get();
}

void TransportController::setMetronomeOutputDevice(const juce::String& deviceName)
{
    jassert (juce::MessageManager::existsAndIsCurrentThread());

    edit_.setClickTrackOutput (
        deviceName.isEmpty()
            ? tracktion::engine::DeviceManager::getDefaultAudioOutDeviceName (false)
            : deviceName);
}

juce::String TransportController::metronomeOutputDevice() const
{
    return edit_.getClickTrackDevice();
}

bool TransportController::isMetronomeOutputDefault() const
{
    return edit_.getClickTrackDevice().equalsIgnoreCase (
        tracktion::engine::DeviceManager::getDefaultAudioOutDeviceName (false));
}

bool TransportController::setTimeSignature(int numerator, int denominator)
{
    jassert (juce::MessageManager::existsAndIsCurrentThread());

    const auto validDenominator = denominator == 1 || denominator == 2 || denominator == 4
                               || denominator == 8 || denominator == 16 || denominator == 32;

    if (numerator < 1 || numerator > 32 || ! validDenominator)
        return false;

    edit_.tempoSequence.getTimeSigAt (tracktion::TimePosition{})
        .setStringTimeSig (juce::String (numerator) + "/" + juce::String (denominator));
    return true;
}

int TransportController::timeSignatureNumerator() const
{
    return edit_.tempoSequence.getTimeSigAt (tracktion::TimePosition{}).numerator.get();
}

int TransportController::timeSignatureDenominator() const
{
    return edit_.tempoSequence.getTimeSigAt (tracktion::TimePosition{}).denominator.get();
}

tracktion::engine::TransportControl& TransportController::native() noexcept
{
    return edit_.getTransport();
}

const tracktion::engine::TransportControl& TransportController::native() const noexcept
{
    return edit_.getTransport();
}

} // namespace prw
