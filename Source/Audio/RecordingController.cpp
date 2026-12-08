// SPDX-License-Identifier: AGPL-3.0-or-later
#include "Audio/RecordingController.h"

#include <cmath>

namespace prw {

void RecordingController::setCountInBeats (double beats)
{
    countInBeats_ = (std::isfinite (beats) && beats > 0.0) ? beats : 0.0;
}

double RecordingController::countInBeats() const
{
    return countInBeats_;
}

void RecordingController::setPunchRange (double startBeat, double endBeat)
{
    if (std::isfinite (startBeat) && std::isfinite (endBeat) && startBeat >= 0.0 && endBeat > startBeat)
    {
        hasPunch_ = true;
        punchStart_ = startBeat;
        punchEnd_ = endBeat;
    }
    else
    {
        clearPunchRange();
    }
}

void RecordingController::clearPunchRange()
{
    hasPunch_ = false;
    punchStart_ = 0.0;
    punchEnd_ = 0.0;
}

bool RecordingController::hasPunchRange() const
{
    return hasPunch_;
}

bool RecordingController::shouldRecordAt (double beat) const
{
    if (! std::isfinite (beat))
        return false;

    if (! hasPunch_)
        return true;

    return beat >= punchStart_ && beat < punchEnd_;
}

double RecordingController::recordingStartBeat (double transportStartBeat) const
{
    const auto start = (std::isfinite (transportStartBeat) && transportStartBeat > 0.0)
                           ? transportStartBeat
                           : 0.0;
    return start + countInBeats_;
}

double RecordingController::takeLengthBeats() const
{
    return hasPunch_ ? punchEnd_ - punchStart_ : 0.0;
}

void RecordingController::beginTake (Pattern& target, RecordMode mode) const
{
    if (mode == RecordMode::Replace)
        target.clear();
}

bool RecordingController::recordNote (Pattern& target, int step, LogicalDrum drum,
                                      float velocity) const
{
    return target.addNote (step, drum, velocity);
}

} // namespace prw
