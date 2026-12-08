// SPDX-License-Identifier: AGPL-3.0-or-later
#include <catch2/catch_approx.hpp>
#include <catch2/catch_test_macros.hpp>

#include <random>

#include "Pattern/FollowAction.h"

using namespace prw;
using Catch::Approx;

TEST_CASE ("follow action resolves sequential targets")
{
    std::mt19937 rng (1);

    REQUIRE (resolveFollowAction ({ FollowActionType::Next, 1.0 }, 0, 4, rng) == 1);
    REQUIRE (resolveFollowAction ({ FollowActionType::Next, 1.0 }, 3, 4, rng) == 0);
    REQUIRE (resolveFollowAction ({ FollowActionType::Previous, 1.0 }, 0, 4, rng) == 3);
    REQUIRE (resolveFollowAction ({ FollowActionType::Previous, 1.0 }, 2, 4, rng) == 1);
    REQUIRE (resolveFollowAction ({ FollowActionType::First, 1.0 }, 2, 4, rng) == 0);
    REQUIRE (resolveFollowAction ({ FollowActionType::Last, 1.0 }, 0, 4, rng) == 3);
    REQUIRE (resolveFollowAction ({ FollowActionType::None, 1.0 }, 2, 4, rng) == 2);
    REQUIRE (resolveFollowAction ({ FollowActionType::Stop, 1.0 }, 2, 4, rng) == -1);
}

TEST_CASE ("follow action probability gates the action")
{
    std::mt19937 never (7);
    REQUIRE (resolveFollowAction ({ FollowActionType::Next, 0.0 }, 2, 4, never) == 2);
    REQUIRE (resolveFollowAction ({ FollowActionType::Stop, 0.0 }, 2, 4, never) == 2);

    std::mt19937 always (7);
    REQUIRE (resolveFollowAction ({ FollowActionType::Next, 1.0 }, 2, 4, always) == 3);
    REQUIRE (resolveFollowAction ({ FollowActionType::Stop, 1.0 }, 2, 4, always) == -1);
}

TEST_CASE ("follow action random is reproducible and other excludes the current scene")
{
    std::mt19937 a (123);
    std::mt19937 b (123);

    for (int i = 0; i < 20; ++i)
        REQUIRE (resolveFollowAction ({ FollowActionType::Random, 1.0 }, 1, 4, a)
                 == resolveFollowAction ({ FollowActionType::Random, 1.0 }, 1, 4, b));

    std::mt19937 c (99);

    for (int i = 0; i < 50; ++i)
    {
        const auto next = resolveFollowAction ({ FollowActionType::Other, 1.0 }, 2, 4, c);
        REQUIRE (next != 2);
        REQUIRE (next >= 0);
        REQUIRE (next < 4);
    }
}

TEST_CASE ("follow action round-trips json")
{
    FollowAction action;
    action.type = FollowActionType::Random;
    action.probability = 0.35;

    const auto restored = FollowAction::fromJson (action.toJson());

    REQUIRE (restored.type == FollowActionType::Random);
    REQUIRE (restored.probability == Approx (0.35));

    REQUIRE (followActionName (FollowActionType::Other) == "Other");
    REQUIRE (followActionFromName ("random").value() == FollowActionType::Random);
    REQUIRE_FALSE (followActionFromName ("bogus").has_value());
}
