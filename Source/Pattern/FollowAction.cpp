// SPDX-License-Identifier: AGPL-3.0-or-later
#include "Pattern/FollowAction.h"

#include <cmath>

namespace prw {

juce::String followActionName (FollowActionType type)
{
    switch (type)
    {
        case FollowActionType::None:     return "None";
        case FollowActionType::Next:     return "Next";
        case FollowActionType::Previous: return "Previous";
        case FollowActionType::First:    return "First";
        case FollowActionType::Last:     return "Last";
        case FollowActionType::Random:   return "Random";
        case FollowActionType::Other:    return "Other";
        case FollowActionType::Stop:     return "Stop";
    }

    return "None";
}

std::optional<FollowActionType> followActionFromName (const juce::String& name)
{
    const auto trimmed = name.trim();

    for (const auto type : { FollowActionType::None, FollowActionType::Next,
                             FollowActionType::Previous, FollowActionType::First,
                             FollowActionType::Last, FollowActionType::Random,
                             FollowActionType::Other, FollowActionType::Stop })
    {
        if (trimmed.equalsIgnoreCase (followActionName (type)))
            return type;
    }

    return std::nullopt;
}

juce::var FollowAction::toJson() const
{
    auto* object = new juce::DynamicObject();
    object->setProperty ("type", followActionName (type));
    object->setProperty ("probability", probability);
    return juce::var (object);
}

FollowAction FollowAction::fromJson (const juce::var& json)
{
    FollowAction action;

    if (! json.isObject())
        return action;

    const auto* object = json.getDynamicObject();

    if (object == nullptr)
        return action;

    if (const auto type = followActionFromName (object->getProperty ("type").toString()))
        action.type = *type;

    const auto probability = object->getProperty ("probability");

    if (probability.isInt() || probability.isInt64() || probability.isDouble())
    {
        const auto value = static_cast<double> (probability);

        if (std::isfinite (value))
            action.probability = juce::jlimit (0.0, 1.0, value);
    }

    return action;
}

int resolveFollowAction (const FollowAction& action,
                         int currentScene,
                         int numScenes,
                         std::mt19937& rng)
{
    if (numScenes <= 0)
        return -1;

    const auto current = juce::jlimit (0, numScenes - 1, currentScene);

    if (action.type == FollowActionType::None)
        return current;

    const auto probability = juce::jlimit (0.0, 1.0, action.probability);

    if (probability <= 0.0)
        return current;

    if (probability < 1.0)
    {
        std::uniform_real_distribution<double> distribution (0.0, 1.0);

        if (distribution (rng) >= probability)
            return current;
    }

    switch (action.type)
    {
        case FollowActionType::Next:     return (current + 1) % numScenes;
        case FollowActionType::Previous: return (current - 1 + numScenes) % numScenes;
        case FollowActionType::First:    return 0;
        case FollowActionType::Last:     return numScenes - 1;
        case FollowActionType::Stop:     return -1;

        case FollowActionType::Random:
        {
            std::uniform_int_distribution<int> distribution (0, numScenes - 1);
            return distribution (rng);
        }

        case FollowActionType::Other:
        {
            if (numScenes <= 1)
                return current;

            std::uniform_int_distribution<int> distribution (0, numScenes - 2);
            auto next = distribution (rng);
            return next >= current ? next + 1 : next;
        }

        case FollowActionType::None:     break;
    }

    return current;
}

} // namespace prw
