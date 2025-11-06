/*
 * This program is free software, you can redistribute it and/or modify it.
 * Copyright (c) 2025 Huawei Technologies Co., Ltd.
 * This file is a part of the CANN Open Software.
 * Licensed under CANN Open Software License Agreement Version 2.0 (the "License").
 * Please refer to the License for details. You may not use this file except in compliance with the License.
 * THIS SOFTWARE IS PROVIDED ON AN "AS IS" BASIS, WITHOUT WARRANTIES OF ANY KIND, EITHER EXPRESS OR IMPLIED,
 * INCLUDING BUT NOT LIMITED TO NON-INFRINGEMENT, MERCHANTABILITY, OR FITNESS FOR A PARTICULAR PURPOSE.
 * See LICENSE in the root of the software repository for the full text of the License.
 */
#include <gtest/gtest.h>
#include <mockcpp/mockcpp.hpp>
#include <fstream>
#include <iostream>
#include <csignal>
#include <dlfcn.h>
#include "securec.h"
#include "tikicpulib.h"

extern std::vector<std::string> g_tmpFileName;
extern std::vector<int32_t> g_processId;
extern int32_t g_mainPid;
extern int32_t g_processNum;

namespace AscendC {
std::string GetExecPath();
std::string GetExecName(const std::string& msg);
std::string StackTrace();
std::string ExecCmd(const char *cmd);
extern bool IsValidBinary(const std::string& exceutePath);
extern std::map<int, std::string> g_signalMessage;
} // namespace AscendC

using namespace AscendC;

class StubBacktraceTest : public testing::Test {
protected:
    void SetUp() {}
    void TearDown()
    {
        block_idx = 0;
        block_num = 8;
        g_coreType = 0;
        g_taskRation = 2;
        sub_block_idx = 0;
    }
};

TEST_F(StubBacktraceTest, GET_EXEC_PATH)
{
    std::string exec_path = AscendC::GetExecPath();
    EXPECT_TRUE(exec_path.find("_utest_") != std::string::npos);
}

TEST_F(StubBacktraceTest, GET_EXEC_NAME)
{
    std::string msg = "output/ascend/host/ubuntu20.04/x86_64/lib/ascendc_test";
    std::string ret = AscendC::GetExecName(msg);
    EXPECT_EQ(ret, "ascendc_test");
}

TEST_F(StubBacktraceTest, GET_EXEC_NAME_ERROR)
{
    std::string msg = "ascendc_test";
    std::string ret = AscendC::GetExecName(msg);
    EXPECT_EQ(ret, "ascendc_test");
}

TEST_F(StubBacktraceTest, GET_EXEC_CMD_ERROR_1)
{
    std::string cmd = "ls -al";
    FILE* temp = nullptr;
    MOCKER(popen).stubs().will(returnValue(temp));
    std::string ret = AscendC::ExecCmd(cmd.c_str());
    GlobalMockObject::verify();
    EXPECT_EQ(ret, "?");
}

TEST_F(StubBacktraceTest, GET_EXEC_CMD_ERROR_2)
{
    std::string cmd = "ls -al";
    char* temp = nullptr;
    MOCKER(fgets).stubs().will(returnValue(temp));
    std::string ret = AscendC::ExecCmd(cmd.c_str());
    GlobalMockObject::verify();
    EXPECT_EQ(ret, "addr2line excuted failed.");
}

TEST_F(StubBacktraceTest, GET_IS_VALID_BINARY)
{
    std::string objName = "/home/libtikicpulib_stubreg.so";
    bool ret = AscendC::IsValidBinary(objName);
    EXPECT_EQ(ret, false);
}

TEST_F(StubBacktraceTest, GET_STACK_TRACE)
{
    std::string msg = AscendC::StackTrace();
    for (int i = 0; i < 5; i++) {
        std::string goldStr = "[#" + std::to_string(i) + "]";
        EXPECT_TRUE(msg.find(goldStr) != std::string::npos);
    }
}

TEST_F(StubBacktraceTest, GET_BACKTRACE)
{
    constexpr int exceptionSig = SIGFPE;
    std::string fileName =
        "backtrace_print_ut_" + std::to_string(getpid()) + ".txt";
    // 将cout重定向到文本
    std::ofstream fout(fileName);
    std::streambuf* pold = std::cout.rdbuf(fout.rdbuf());
    // 执行用例
    AscendC::BacktracePrint(exceptionSig);
    // 恢复cout到原有的打印
    std::cout.rdbuf(pold);
    fout.close();
    // 校验真值
    std::ifstream resultFile;
    std::stringstream streambuffer;
    resultFile.open(fileName, std::ios::in);
    EXPECT_TRUE(resultFile.is_open());
    streambuffer << resultFile.rdbuf();
    std::string resultString(streambuffer.str());
    EXPECT_TRUE(resultString.find("error happened! =========") != std::string::npos);
    EXPECT_TRUE(resultString.find(AscendC::g_signalMessage[exceptionSig]) != std::string::npos);
    EXPECT_EQ(remove(fileName.c_str()), 0);
}

TEST_F(StubBacktraceTest, INIT_SOC_VERSION_TEST)
{
    AscendC::InitSocVersion();
#if defined(__CCE_AICORE__) && (__CCE_AICORE__ == 100)
    EXPECT_EQ(g_socVersion, SocVersion::VER_100);
#elif defined(__CCE_AICORE__) && (__CCE_AICORE__ == 200)
    EXPECT_EQ(g_socVersion, SocVersion::VER_200);
#elif defined(__CCE_AICORE__) && (__CCE_AICORE__ == 220)
    EXPECT_EQ(g_socVersion, SocVersion::VER_220);
#endif
}

TEST_F(StubBacktraceTest, SIG_ACTION_HANDLE)
{
    std::string fileName =
        "backtrace_print_ut1_" + std::to_string(getpid()) + ".txt";
    // 将cout重定向到文本
    std::ofstream fout(fileName);
    std::streambuf* pold = std::cout.rdbuf(fout.rdbuf());

    g_mainPid = 0;
    g_processNum = 1;
    g_processId.clear();
    g_processId.push_back(1);
    g_tmpFileName.clear();
    g_tmpFileName.push_back("/tmp/tmp_handled_ut.txt");
    MOCKER(getpid).stubs().will(returnValue(0));
    MOCKER(waitpid).stubs().will(returnValue(0));
    MOCKER(stat).stubs().will(returnValue(1));
    MOCKER(AscendCExit).stubs();
    Handler(SIGFPE);
    g_processId.clear();
    g_tmpFileName.clear();
    GlobalMockObject::verify();
    std::cout.rdbuf(pold);
    fout.close();
    EXPECT_EQ(remove(fileName.c_str()), 0);
}

struct CoreNameTestParams {
    KernelMode mode;
    int idx;
    std::string golden;
};

class CoreNameTestsuite : public testing::Test, public testing::WithParamInterface<CoreNameTestParams> {
protected:
    void SetUp() {}
    void TearDown() {}
};

#if defined(__CCE_AICORE__) && (__CCE_AICORE__ == 220)
INSTANTIATE_TEST_CASE_P(TEST_CORE_NAME, CoreNameTestsuite,
    ::testing::Values(CoreNameTestParams{ KernelMode::AIC_MODE, 5, "CORE_5" },
    CoreNameTestParams{ KernelMode::AIV_MODE, 5, "CORE_5" }, CoreNameTestParams{ KernelMode::MIX_MODE, 5, "AIV_3" },
    CoreNameTestParams{ KernelMode::MIX_MODE, 0, "AIC_0" }, CoreNameTestParams{ KernelMode::MIX_MODE, 1, "AIV_0" },
    CoreNameTestParams{ KernelMode::MIX_MODE, 71, "AIV_47" }));
#else
INSTANTIATE_TEST_CASE_P(TEST_CORE_NAME, CoreNameTestsuite,
    ::testing::Values(CoreNameTestParams{ KernelMode::AIC_MODE, 5, "CORE_5" },
    CoreNameTestParams{ KernelMode::AIV_MODE, 5, "CORE_5" }, CoreNameTestParams{ KernelMode::MIX_MODE, 5, "CORE_5" }));
#endif

TEST_P(CoreNameTestsuite, CoreNameTestCase)
{
    AscendC::InitSocVersion();
    auto param = GetParam();
    AscendC::SetKernelMode(param.mode);
    std::string ret = AscendC::GetCoreName(param.idx);
    EXPECT_EQ(ret, param.golden);
}
