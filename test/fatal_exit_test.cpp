#include <gtest/gtest.h>

#include "log.hpp"
#include "sigmax_exit_codes.hpp"

using namespace sigmax;

namespace {
void FailWith(SigmaxExitCodes code)
{
    Logger::Init();
    FAIL_FATAL(1 + 1 == 3, code, "value was {}", 42);
}
}// namespace

TEST(FatalExitTest, PassingConditionDoesNothing)
{
    Logger::Init();
    FAIL_FATAL(1 + 1 == 2, SigmaxExitCodes::INIT_ERROR, "must not fire");
    SUCCEED();
}

TEST(FatalExitTest, UnbracedIfElseCompiles)
{
    Logger::Init();
    bool took_else{ false };
    if (false)
        FAIL_FATAL(false, SigmaxExitCodes::INIT_ERROR, "unreachable");
    else
        took_else = true;
    EXPECT_TRUE(took_else);
}

#ifndef NDEBUG
// Debug: the assert fires first (debugger stop), which aborts the process.
TEST(FatalExitDeathTest, FailingConditionAssertsInDebug)
{
    EXPECT_DEATH(FailWith(SigmaxExitCodes::MEMPOOL_ERROR), "FAIL_FATAL");
}
#else
// Release: logs and exits with the requested exit code.
TEST(FatalExitDeathTest, FailingConditionExitsWithCode)
{
    EXPECT_EXIT(FailWith(SigmaxExitCodes::MEMPOOL_ERROR),
        ::testing::ExitedWithCode(AsInt(SigmaxExitCodes::MEMPOOL_ERROR)),
        "");
}

TEST(FatalExitDeathTest, InitErrorCodeIsLoggedAndUsed)
{
    EXPECT_EXIT(FailWith(SigmaxExitCodes::INIT_ERROR),
        ::testing::ExitedWithCode(AsInt(SigmaxExitCodes::INIT_ERROR)),
        "");
}
#endif
