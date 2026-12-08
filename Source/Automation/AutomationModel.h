// SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include <vector>

#include <juce_core/juce_core.h>

namespace prw {

enum class AutomationTarget {
    TrackVolume,
    TrackPan,
    EffectParameter,
    SynthParameter,
    AuxEffectParameter,
    MasterEffectParameter
};

struct AutomationPoint {
    double beat = 0.0;
    float value = 0.0f;
};

struct AutomationLane {
    juce::String id;
    AutomationTarget target = AutomationTarget::TrackVolume;
    int trackIndex = 0;
    int effectIndex = -1;
    juce::String paramId;
    float minValue = -60.0f;
    float maxValue = 12.0f;
    std::vector<AutomationPoint> points;
};

class AutomationModel {
public:
    bool addLane (const AutomationLane& lane);
    bool removeLane (const juce::String& id);
    void removeTrack (int trackIndex);
    const std::vector<AutomationLane>& lanes() const;
    const AutomationLane* findLane (const juce::String& id) const;

    bool addPoint (const juce::String& laneId, double beat, float value);
    bool setPointValue (const juce::String& laneId, int pointIndex, float value);
    bool removePoint (const juce::String& laneId, int pointIndex);
    float valueAt (const juce::String& laneId, double beat, float fallback) const;

    void clear();

    juce::var toJson() const;
    static AutomationModel fromJson (const juce::var& json);

private:
    std::vector<AutomationLane> lanes_;
};

juce::String automationTargetName (AutomationTarget target);
AutomationTarget automationTargetFromName (const juce::String& name);

} // namespace prw
