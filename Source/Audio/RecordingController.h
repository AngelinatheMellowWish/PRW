// SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include "Pattern/Pattern.h"

namespace prw {

enum class RecordMode {
    Replace,
    Overdub
};

class RecordingController {
public:
    void setCountInBeats (double beats);
    double countInBeats() const;

    void setPunchRange (double startBeat, double endBeat);
    void clearPunchRange();
    bool hasPunchRange() const;

    bool shouldRecordAt (double beat) const;
    double recordingStartBeat (double transportStartBeat) const;
    double takeLengthBeats() const;

    void beginTake (Pattern& target, RecordMode mode) const;
    bool recordNote (Pattern& target, int step, LogicalDrum drum,
                     float velocity = 0.8f) const;

private:
    double countInBeats_ = 0.0;
    bool hasPunch_ = false;
    double punchStart_ = 0.0;
    double punchEnd_ = 0.0;
};

} // namespace prw
