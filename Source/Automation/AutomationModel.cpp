// SPDX-License-Identifier: AGPL-3.0-or-later
#include "Automation/AutomationModel.h"

#include <algorithm>

namespace prw {

namespace {

double readNumber (const juce::var& value, double fallback)
{
    if (value.isInt() || value.isInt64() || value.isDouble())
        return static_cast<double> (value);

    return fallback;
}

int readInt (const juce::var& value, int fallback)
{
    return static_cast<int> (readNumber (value, fallback));
}

bool isValidPoint (const AutomationPoint& point)
{
    return std::isfinite (point.beat);
}

} // namespace

juce::String automationTargetName (AutomationTarget target)
{
    switch (target)
    {
        case AutomationTarget::TrackVolume: return "trackVolume";
        case AutomationTarget::TrackPan: return "trackPan";
        case AutomationTarget::EffectParameter: return "effectParameter";
        case AutomationTarget::SynthParameter: return "synthParameter";
        case AutomationTarget::AuxEffectParameter: return "auxEffectParameter";
        case AutomationTarget::MasterEffectParameter: return "masterEffectParameter";
    }

    return "trackVolume";
}

AutomationTarget automationTargetFromName (const juce::String& name)
{
    if (name == "trackPan")
        return AutomationTarget::TrackPan;

    if (name == "effectParameter")
        return AutomationTarget::EffectParameter;

    if (name == "synthParameter")
        return AutomationTarget::SynthParameter;

    if (name == "auxEffectParameter")
        return AutomationTarget::AuxEffectParameter;

    if (name == "masterEffectParameter")
        return AutomationTarget::MasterEffectParameter;

    return AutomationTarget::TrackVolume;
}

bool AutomationModel::addLane (const AutomationLane& lane)
{
    if (lane.id.trim().isEmpty() || findLane (lane.id) != nullptr)
        return false;

    auto copy = lane;
    copy.id = lane.id.trim();
    std::stable_sort (copy.points.begin(), copy.points.end(),
                      [] (const AutomationPoint& a, const AutomationPoint& b)
                      {
                          return a.beat < b.beat;
                      });
    lanes_.push_back (std::move (copy));
    return true;
}

bool AutomationModel::removeLane (const juce::String& id)
{
    const auto before = lanes_.size();
    lanes_.erase (std::remove_if (lanes_.begin(), lanes_.end(),
                                  [&id] (const AutomationLane& lane)
                                  {
                                      return lane.id == id;
                                  }),
                  lanes_.end());
    return lanes_.size() != before;
}

const std::vector<AutomationLane>& AutomationModel::lanes() const
{
    return lanes_;
}

void AutomationModel::removeTrack (int trackIndex)
{
    lanes_.erase (std::remove_if (lanes_.begin(), lanes_.end(),
                                  [trackIndex] (const AutomationLane& lane)
                                  {
                                      if (lane.target == AutomationTarget::AuxEffectParameter
                                          || lane.target == AutomationTarget::MasterEffectParameter)
                                          return false;

                                      return lane.trackIndex == trackIndex;
                                  }),
                  lanes_.end());

    for (auto& lane : lanes_)
        if (lane.target != AutomationTarget::AuxEffectParameter
            && lane.target != AutomationTarget::MasterEffectParameter
            && lane.trackIndex > trackIndex)
            --lane.trackIndex;
}

const AutomationLane* AutomationModel::findLane (const juce::String& id) const
{
    for (const auto& lane : lanes_)
        if (lane.id == id)
            return &lane;

    return nullptr;
}

bool AutomationModel::addPoint (const juce::String& laneId, double beat, float value)
{
    if (! std::isfinite (beat))
        return false;

    for (auto& lane : lanes_)
    {
        if (lane.id != laneId)
            continue;

        AutomationPoint point { beat, value };
        const auto existing = std::find_if (lane.points.begin(), lane.points.end(),
                                            [beat] (const AutomationPoint& p)
                                            {
                                                return std::abs (p.beat - beat) < 1.0e-6;
                                            });

        if (existing != lane.points.end())
        {
            existing->value = value;
            return true;
        }

        lane.points.push_back (point);
        std::stable_sort (lane.points.begin(), lane.points.end(),
                          [] (const AutomationPoint& a, const AutomationPoint& b)
                          {
                              return a.beat < b.beat;
                          });
        return true;
    }

    return false;
}

bool AutomationModel::setPointValue (const juce::String& laneId, int pointIndex, float value)
{
    for (auto& lane : lanes_)
    {
        if (lane.id != laneId)
            continue;

        if (pointIndex < 0 || pointIndex >= static_cast<int> (lane.points.size()))
            return false;

        lane.points[static_cast<std::size_t> (pointIndex)].value = value;
        return true;
    }

    return false;
}

bool AutomationModel::removePoint (const juce::String& laneId, int pointIndex)
{
    for (auto& lane : lanes_)
    {
        if (lane.id != laneId)
            continue;

        if (pointIndex < 0 || pointIndex >= static_cast<int> (lane.points.size()))
            return false;

        lane.points.erase (lane.points.begin() + pointIndex);
        return true;
    }

    return false;
}

float AutomationModel::valueAt (const juce::String& laneId, double beat, float fallback) const
{
    const auto* lane = findLane (laneId);

    if (lane == nullptr || lane->points.empty() || ! std::isfinite (beat))
        return fallback;

    const auto& points = lane->points;

    if (beat <= points.front().beat)
        return points.front().value;

    if (beat >= points.back().beat)
        return points.back().value;

    for (std::size_t i = 1; i < points.size(); ++i)
    {
        if (beat > points[i].beat)
            continue;

        const auto& a = points[i - 1];
        const auto& b = points[i];
        const auto span = b.beat - a.beat;

        if (span <= 0.0)
            return b.value;

        const auto t = static_cast<float> ((beat - a.beat) / span);
        return a.value + (b.value - a.value) * t;
    }

    return points.back().value;
}

void AutomationModel::clear()
{
    lanes_.clear();
}

juce::var AutomationModel::toJson() const
{
    juce::Array<juce::var> laneArray;

    for (const auto& lane : lanes_)
    {
        auto* object = new juce::DynamicObject();
        object->setProperty ("id", lane.id);
        object->setProperty ("target", automationTargetName (lane.target));
        object->setProperty ("trackIndex", lane.trackIndex);
        object->setProperty ("effectIndex", lane.effectIndex);
        object->setProperty ("paramId", lane.paramId);
        object->setProperty ("minValue", lane.minValue);
        object->setProperty ("maxValue", lane.maxValue);

        juce::Array<juce::var> pointArray;

        for (const auto& point : lane.points)
        {
            auto* pointObject = new juce::DynamicObject();
            pointObject->setProperty ("beat", point.beat);
            pointObject->setProperty ("value", point.value);
            pointArray.add (juce::var (pointObject));
        }

        object->setProperty ("points", pointArray);
        laneArray.add (juce::var (object));
    }

    auto* root = new juce::DynamicObject();
    root->setProperty ("lanes", laneArray);
    return juce::var (root);
}

AutomationModel AutomationModel::fromJson (const juce::var& json)
{
    AutomationModel model;

    const auto* root = json.isObject() ? json.getDynamicObject() : nullptr;

    if (root == nullptr)
        return model;

    if (const auto* lanes = root->getProperty ("lanes").getArray())
    {
        for (const auto& value : *lanes)
        {
            const auto* object = value.isObject() ? value.getDynamicObject() : nullptr;

            if (object == nullptr)
                continue;

            AutomationLane lane;
            lane.id = object->getProperty ("id").toString().trim();
            lane.target = automationTargetFromName (object->getProperty ("target").toString());
            lane.trackIndex = readInt (object->getProperty ("trackIndex"), 0);
            lane.effectIndex = readInt (object->getProperty ("effectIndex"), -1);
            lane.paramId = object->getProperty ("paramId").toString();
            lane.minValue = static_cast<float> (
                readNumber (object->getProperty ("minValue"), -60.0));
            lane.maxValue = static_cast<float> (
                readNumber (object->getProperty ("maxValue"), 12.0));

            if (const auto* points = object->getProperty ("points").getArray())
            {
                for (const auto& pointValue : *points)
                {
                    const auto* point = pointValue.isObject()
                                            ? pointValue.getDynamicObject()
                                            : nullptr;

                    if (point == nullptr)
                        continue;

                    AutomationPoint p;
                    p.beat = readNumber (point->getProperty ("beat"), 0.0);
                    p.value = static_cast<float> (readNumber (point->getProperty ("value"), 0.0));

                    if (isValidPoint (p))
                        lane.points.push_back (p);
                }
            }

            model.addLane (lane);
        }
    }

    return model;
}

} // namespace prw
