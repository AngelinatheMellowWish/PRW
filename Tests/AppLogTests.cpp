// SPDX-License-Identifier: AGPL-3.0-or-later
#include <catch2/catch_test_macros.hpp>

#include "Core/AppLog.h"

using namespace prw;

TEST_CASE ("app log lives in the PRW application data folder")
{
    const auto file = AppLog::logFile();
    REQUIRE (file.getFileName() == "PRW.log");
    REQUIRE (file.getParentDirectory().getFileName() == "PRW");
}
