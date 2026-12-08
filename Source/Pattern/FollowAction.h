// SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include <optional>
#include <random>

#include <juce_core/juce_core.h>

namespace prw {

enum class FollowActionType {
    None,
    Next,
    Previous,
    First,
    Last,
    Random,
    Other,
    Stop
};

juce::String followActionName (FollowActionType type);
std::optional<FollowActionType> followActionFromName (const juce::String& name);

struct FollowAction {
    FollowActionType type = FollowActionType::None;
    double probability = 1.0;

    juce::var toJson() const;
    static FollowAction fromJson (const juce::var& json);
};

/**
    Resolves the next scene for a loop end. Returns -1 to stop, otherwise a
    valid scene index. When probability does not fire, the current scene is
    kept (no change). Random/Other consume `rng`, so a seed is reproducible.
*/
int resolveFollowAction (const FollowAction& action,
                        int currentScene,
                        int numScenes,
                        std::mt19937& rng);

} // namespace prw
