/*
 * Copyright (c) 2026 Huawei Device Co., Ltd.
 * Licensed under the Apache License, Version 2.0 (the "License");
 * you may not use this file except in compliance with the License.
 * You may obtain a copy of the License at
 *
 *     http://www.apache.org/licenses/LICENSE-2.0
 *
 * Unless required by applicable law or agreed to in writing, software
 * distributed under the License is distributed on an "AS IS" BASIS,
 * WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
 * See the License for the specific language governing permissions and
 * limitations under the License.
 */

#include <gtest/gtest.h>
#include <algorithm>
#include <cstdint>
#include <cstdlib>
#include <string>
#include <sys/stat.h>
#include <unistd.h>

#include "mem_monitor.h"
#include "wukong_shell_command.h"
#include "wukong_util.h"

using namespace OHOS::WuKong;

namespace {
void EnsureLockDir()
{
    mkdir("/storage/data/local/tmp", TMP_DIR_MODE);
}
}

TEST(GetTmpDirTest, FallbackWhenNoEnv)
{
    unsetenv("TMPDIR");
    EXPECT_STREQ(GetTmpDir(), "/storage/data/local/tmp");
}

TEST(GetTmpDirTest, EnvOverride)
{
    setenv("TMPDIR", "/custom/tmp", 1);
    EXPECT_STREQ(GetTmpDir(), "/custom/tmp");
    unsetenv("TMPDIR");
}

TEST(WuKongUtilTest, GetPositionStr)
{
    EXPECT_EQ(WuKongUtil::GetInstance().GetPositionStr(100, 200), "100 200");
    EXPECT_EQ(WuKongUtil::GetInstance().GetPositionStr(0, 0), "0 0");
}

TEST(WuKongUtilTest, ExecCmd_SuccessReturnsZero)
{
    ASSERT_EQ(WuKongUtil::GetInstance().ExecCmd("true"), 0);
}

TEST(WuKongUtilTest, ExecCmd_FailureReturnsNonZero)
{
    ASSERT_NE(WuKongUtil::GetInstance().ExecCmd("false"), 0);
}

TEST(WuKongUtilTest, Generate_ZeroBound)
{
    EXPECT_EQ(WuKongUtil::GetInstance().Generate(0), 0u);
}

TEST(WuKongUtilTest, Generate_WithinBound)
{
    unsigned int bound = 100;
    unsigned int r = WuKongUtil::GetInstance().Generate(bound);
    EXPECT_LT(r, bound);
}

TEST(WuKongUtilTest, RangeGenerate_WithinRange)
{
    int lo = 10;
    int hi = 20;
    int r = WuKongUtil::GetInstance().RangeGenerate(lo, hi);
    EXPECT_GE(r, std::min(lo, hi));
    EXPECT_LT(r, std::max(lo, hi));
}

TEST(MemMonitorTest, CheckThreshold_ZeroThresholdAlwaysTrue)
{
    MemMonitor monitor(0);
    EXPECT_TRUE(monitor.CheckThreshold());
}

TEST(MemMonitorTest, CheckThreshold_HugeThresholdFalseWhenMemKnown)
{
    MemMonitor monitor(SIZE_MAX);
    if (monitor.GetAvailableMem() == 0) {
        GTEST_SKIP() << "memory unknown on this kernel, skip";
    }
    EXPECT_FALSE(monitor.CheckThreshold());
}

TEST(SingleInstanceGuardTest, AcquireAndRelease)
{
    EnsureLockDir();
    SingleInstanceGuard guard;
    if (!guard.TryAcquire()) {
        GTEST_SKIP() << "lock dir not writable, skip";
    }
    guard.Release();
}

TEST(SingleInstanceGuardTest, SecondAcquireFailsWhileHeld)
{
    EnsureLockDir();
    SingleInstanceGuard a;
    if (!a.TryAcquire()) {
        GTEST_SKIP() << "lock dir not writable, skip";
    }
    SingleInstanceGuard b;
    EXPECT_FALSE(b.TryAcquire());
    a.Release();
    EXPECT_TRUE(b.TryAcquire());
    b.Release();
}

TEST(ParamValidationTest, UnknownOption_Rejected)
{
    char arg0[] = "wukong";
    char arg1[] = "exec";
    char arg2[] = "-x";
    char* argv[] = {arg0, arg1, arg2};
    optind = 0;
    WuKongShellCommand::ResetExitCode();
    WuKongShellCommand cmd(3, argv);
    cmd.ExecCommand();
    EXPECT_EQ(WuKongShellCommand::GetExitCode(), -1);
}

TEST(ParamValidationTest, PercentOutOfRange_Rejected)
{
    char arg0[] = "wukong";
    char arg1[] = "exec";
    char arg2[] = "-t";
    char arg3[] = "1.5";
    char* argv[] = {arg0, arg1, arg2, arg3};
    optind = 0;
    WuKongShellCommand::ResetExitCode();
    WuKongShellCommand cmd(4, argv);
    cmd.ExecCommand();
    EXPECT_EQ(WuKongShellCommand::GetExitCode(), -1);
}

TEST(ParamValidationTest, CountAndTimeMutualExclusion_Rejected)
{
    char arg0[] = "wukong";
    char arg1[] = "exec";
    char arg2[] = "-c";
    char arg3[] = "5";
    char arg4[] = "-T";
    char arg5[] = "10";
    char* argv[] = {arg0, arg1, arg2, arg3, arg4, arg5};
    optind = 0;
    WuKongShellCommand::ResetExitCode();
    WuKongShellCommand cmd(6, argv);
    cmd.ExecCommand();
    EXPECT_EQ(WuKongShellCommand::GetExitCode(), -1);
}
