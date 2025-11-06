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
#include <fcntl.h>
#include <fstream>
#include <iostream>
#include "tikicpulib.h"
#include "mockcpp/mockcpp.hpp"

using namespace std;
using namespace AscendC;

#ifdef __DAV_C220_VEC__
namespace {
static uint32_t countNum = 0;
int32_t RaiseStub(int32_t i) {
    return 0;
}
} // namespace

class TEST_SYNC_CHECK: public testing::Test {
protected:
    void SetUp() {}
    void TearDown() {
        GlobalMockObject::verify();
    }
};

TEST_F(TEST_SYNC_CHECK, TEST_ONLY_WAIT_ERROR)
{
    MOCKER(raise, int32_t(*)(int32_t)).stubs().will(invoke(RaiseStub));

    std::string fileName = "TestSyncCheckWait" + std::to_string(getpid()) + "_" + std::to_string(countNum) + ".txt";
    freopen(fileName.c_str(), "w", stdout);

    // 执行用例
    wait_flag(PIPE_V, PIPE_MTE2, 0);
    CheckSyncState();

    // 恢复printf
    fclose(stdout);
    freopen("/dev/tty", "w", stdout);
    freopen("/dev/tty", "r", stdin);

    // 校验文本中的log信息包含真值里的字符串
    std::string goldenStr =
        "pairwise check of wait flag (src pipe: PIPE_V, dst pipe: PIPE_MTE2, event_id: 0) failed, set flag needed first.";
    std::ifstream resultFile(fileName, std::ios::in);
    std::stringstream streambuffer;
    streambuffer << resultFile.rdbuf();
    std::string resultString(streambuffer.str());
    resultFile.close();
    EXPECT_EQ(remove(fileName.c_str()), 0);
    EXPECT_TRUE(resultString.find(goldenStr) != std::string::npos);
    countNum++;
}

TEST_F(TEST_SYNC_CHECK, TEST_SET_SET_ERROR) {
    MOCKER(raise, int32_t (*)(int32_t)).stubs().will(invoke(RaiseStub));

    std::string fileName =
        "TestSyncCheckSetSet" + std::to_string(getpid()) + "_" + std::to_string(countNum) + ".txt";
    freopen(fileName.c_str(), "w", stdout);

    // 执行用例
    SetFlag<HardEvent::V_MTE2>(0);
    SetFlag<HardEvent::V_MTE2>(0);
    CheckSyncState();

    // 恢复printf
    fclose(stdout);
    freopen("/dev/tty", "w", stdout);
    freopen("/dev/tty", "r", stdin);

    // 校验文本中的log信息包含真值里的字符串
    std::string goldenStr =
        "pairwise check of set flag (src pipe: PIPE_V, dst pipe: PIPE_MTE2, event_id: 0) failed, an event id cannot be set twice consecutively.";
    std::ifstream resultFile(fileName, std::ios::in);
    std::stringstream streambuffer;
    streambuffer << resultFile.rdbuf();
    std::string resultString(streambuffer.str());
    resultFile.close();
    EXPECT_EQ(remove(fileName.c_str()), 0);
    EXPECT_TRUE(resultString.find(goldenStr) != std::string::npos);
    countNum++;
}

TEST_F(TEST_SYNC_CHECK, TEST_LAST_SET_ERROR) {
    MOCKER(raise, int32_t (*)(int32_t)).stubs().will(invoke(RaiseStub));

    std::string fileName =
        "TestSyncCheckLastSet" + std::to_string(getpid()) + "_" + std::to_string(countNum) + ".txt";
    freopen(fileName.c_str(), "w", stdout);

    // 执行用例
    SetFlag<HardEvent::V_MTE2>(0);
    CheckSyncState();

    // 恢复printf
    fclose(stdout);
    freopen("/dev/tty", "w", stdout);
    freopen("/dev/tty", "r", stdin);

    // 校验文本中的log信息包含真值里的字符串
    std::string goldenStr = "the remaining set flag (src pipe:PIPE_V, dst pipe: PIPE_MTE2, event_id: 0) will cause "
                            "undefined behavior, set flag and wait flag should be paired.";
    std::ifstream resultFile(fileName, std::ios::in);
    std::stringstream streambuffer;
    streambuffer << resultFile.rdbuf();
    std::string resultString(streambuffer.str());
    resultFile.close();
    EXPECT_EQ(remove(fileName.c_str()), 0);
    EXPECT_TRUE(resultString.find(goldenStr) != std::string::npos);
    countNum++;
}

TEST_F(TEST_SYNC_CHECK, TEST_SET_SET_ERROR2) {
    MOCKER(raise, int32_t (*)(int32_t)).stubs().will(invoke(RaiseStub));

    std::string fileName =
        "TestSyncCheckSetSet" + std::to_string(getpid()) + "_" + std::to_string(countNum) + ".txt";
    freopen(fileName.c_str(), "w", stdout);

    // 执行用例
    set_flag(PIPE_V, PIPE_MTE2, 0ULL);
    set_flag(PIPE_V, PIPE_MTE2, 0ULL);
    CheckSyncState();

    // 恢复printf
    fclose(stdout);
    freopen("/dev/tty", "w", stdout);
    freopen("/dev/tty", "r", stdin);

    // 校验文本中的log信息包含真值里的字符串
    std::string goldenStr =
        "pairwise check of set flag (src pipe: PIPE_V, dst pipe: PIPE_MTE2, event_id: 0) failed, an event id cannot be set twice consecutively.";
    std::ifstream resultFile(fileName, std::ios::in);
    std::stringstream streambuffer;
    streambuffer << resultFile.rdbuf();
    std::string resultString(streambuffer.str());
    resultFile.close();
    EXPECT_EQ(remove(fileName.c_str()), 0);
    EXPECT_TRUE(resultString.find(goldenStr) != std::string::npos);
    countNum++;
}

TEST_F(TEST_SYNC_CHECK, TEST_ONLY_WAIT_ERROR2)
{
    MOCKER(raise, int32_t(*)(int32_t)).stubs().will(invoke(RaiseStub));

    std::string fileName = "TestSyncCheckWait" + std::to_string(getpid()) + "_" + std::to_string(countNum) + ".txt";
    freopen(fileName.c_str(), "w", stdout);

    // 执行用例
    wait_flag(PIPE_V, PIPE_MTE2, 0ULL);
    CheckSyncState();

    // 恢复printf
    fclose(stdout);
    freopen("/dev/tty", "w", stdout);
    freopen("/dev/tty", "r", stdin);

    // 校验文本中的log信息包含真值里的字符串
    std::string goldenStr =
        "pairwise check of wait flag (src pipe: PIPE_V, dst pipe: PIPE_MTE2, event_id: 0) failed, set flag needed first.";
    std::ifstream resultFile(fileName, std::ios::in);
    std::stringstream streambuffer;
    streambuffer << resultFile.rdbuf();
    std::string resultString(streambuffer.str());
    resultFile.close();
    EXPECT_EQ(remove(fileName.c_str()), 0);
    EXPECT_TRUE(resultString.find(goldenStr) != std::string::npos);
    countNum++;
}

#endif

void AddFunc(uint8_t* dstGm, uint8_t* srcGm)
{
    int32_t len = 128;
    for (int32_t i = 0; i < len; i++) {
        dstGm[i] = srcGm[i] + 1;
    }
}

class DebugFullProcessTest : public testing::Test {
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

TEST_F(DebugFullProcessTest, TestFullProcessSimpleCase)
{
    constexpr int32_t len = 128;
    uint8_t* srcGm = (uint8_t*)AscendC::GmAlloc(len * sizeof(uint8_t));
    uint8_t* dstGm = (uint8_t*)AscendC::GmAlloc(len * sizeof(uint8_t));
    for (int32_t i = 0; i < len; i++) {
        srcGm[i] = 0;
        dstGm[i] = 0;
    }
    ICPU_RUN_KF(AddFunc, 1, dstGm, srcGm);
    for (int32_t i = 0; i < 128; ++i) {
        EXPECT_EQ(dstGm[i], 1);
    }
    AscendC::GmFree((void*)srcGm);
    AscendC::GmFree((void*)dstGm);
    std::string fileName = "stub_reg.log";
    EXPECT_TRUE(access(fileName.c_str(), (O_CREAT | O_WRONLY | O_TRUNC, S_IRUSR | S_IWUSR)));
}
