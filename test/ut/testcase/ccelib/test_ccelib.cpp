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
#include <cmath>
#include <fstream>
#include "stub_def.h"
#include "intri_fun.h"
#include <thread>

using namespace std;
namespace cceprint {
extern void AscendCKernelBegin(const char* kernName, int32_t argn, uint64_t* argv);
extern void AscendCBlockBegin(int32_t blkidx, const char* kernName, int32_t argn, const uint64_t* argv);
extern void AscendCBlockEnd(int32_t blkidx, const char* kernName, int32_t argn, const uint64_t* argv);
extern ofstream& GetCceStream(void);
} // namespace cceprint

extern void IntriFunAdd(int32_t fid, IntriTypeT type, PfIntriFun fun);
extern map<string, uint64_t> g_argVal;

class TEST_CCE_PRINT : public testing::Test {
protected:
    void SetUp() {}
    void TearDown() {}
};

TEST_F(TEST_CCE_PRINT, AscendCKernelBeginTest)
{
    g_argVal.clear();
    string kernelName = "test_kernel_begin";
    constexpr int32_t argn = 50;
    uint64_t argv[argn];
    map<string, uint64_t> goldenMap;
    for (int32_t i = 0; i < argn; i++) {
        argv[i] = i * 100;
        goldenMap.insert({ string("arg") + to_string(i), argv[i] });
    }
    cceprint::AscendCKernelBegin(kernelName.c_str(), argn, argv);
    EXPECT_EQ(goldenMap.size(), g_argVal.size());
    for (auto iter = g_argVal.begin(); iter != g_argVal.end(); iter++) {
        string argName = iter->first;
        uint64_t argVal = iter->second;
        EXPECT_TRUE(goldenMap.find(argName) != goldenMap.end());
        EXPECT_TRUE(goldenMap[argName] == argVal);
    }
}

TEST_F(TEST_CCE_PRINT, AscendCBlockBeginEndTest)
{
    int32_t blkidx = 5;
    string kernelName = "test_block_begin";
    constexpr int32_t argn = 50;
    uint64_t argv[argn];

    // generate test_block_begin_5.cce
    cceprint::AscendCBlockBegin(blkidx, kernelName.c_str(), argn, argv);
    cceprint::AscendCBlockEnd(blkidx, kernelName.c_str(), argn, argv);

    // check test_block_begin_5.cce content
    ifstream resultFile;
    std::stringstream streambuffer;
    std::string fileName = "./cceprint/" + kernelName + "_" + to_string(blkidx) + "_0_mix.cce";
    resultFile.open(fileName, ios::in);
    EXPECT_TRUE(resultFile.is_open());
    streambuffer << resultFile.rdbuf();
    string resultString(streambuffer.str());
    string golden(
        "extern \"C\" __global__ [aicore] void test_block_begin(__gm__ uint8_t* __restrict__ arg0, __gm__ uint8_t* "
        "__restrict__ arg1, __gm__ uint8_t* __restrict__ arg2, __gm__ uint8_t* __restrict__ arg3, __gm__ uint8_t* "
        "__restrict__ arg4, __gm__ uint8_t* __restrict__ arg5, __gm__ uint8_t* __restrict__ arg6, __gm__ uint8_t* "
        "__restrict__ arg7, __gm__ uint8_t* __restrict__ arg8, __gm__ uint8_t* __restrict__ arg9, __gm__ uint8_t* "
        "__restrict__ arg10, __gm__ uint8_t* __restrict__ arg11, __gm__ uint8_t* __restrict__ arg12, __gm__ uint8_t* "
        "__restrict__ arg13, __gm__ uint8_t* __restrict__ arg14, __gm__ uint8_t* __restrict__ arg15, __gm__ uint8_t* "
        "__restrict__ arg16, __gm__ uint8_t* __restrict__ arg17, __gm__ uint8_t* __restrict__ arg18, __gm__ uint8_t* "
        "__restrict__ arg19, __gm__ uint8_t* __restrict__ arg20, __gm__ uint8_t* __restrict__ arg21, __gm__ uint8_t* "
        "__restrict__ arg22, __gm__ uint8_t* __restrict__ arg23, __gm__ uint8_t* __restrict__ arg24, __gm__ uint8_t* "
        "__restrict__ arg25, __gm__ uint8_t* __restrict__ arg26, __gm__ uint8_t* __restrict__ arg27, __gm__ uint8_t* "
        "__restrict__ arg28, __gm__ uint8_t* __restrict__ arg29, __gm__ uint8_t* __restrict__ arg30, __gm__ uint8_t* "
        "__restrict__ arg31, __gm__ uint8_t* __restrict__ arg32, __gm__ uint8_t* __restrict__ arg33, __gm__ uint8_t* "
        "__restrict__ arg34, __gm__ uint8_t* __restrict__ arg35, __gm__ uint8_t* __restrict__ arg36, __gm__ uint8_t* "
        "__restrict__ arg37, __gm__ uint8_t* __restrict__ arg38, __gm__ uint8_t* __restrict__ arg39, __gm__ uint8_t* "
        "__restrict__ arg40, __gm__ uint8_t* __restrict__ arg41, __gm__ uint8_t* __restrict__ arg42, __gm__ uint8_t* "
        "__restrict__ arg43, __gm__ uint8_t* __restrict__ arg44, __gm__ uint8_t* __restrict__ arg45, __gm__ uint8_t* "
        "__restrict__ arg46, __gm__ uint8_t* __restrict__ arg47, __gm__ uint8_t* __restrict__ arg48, __gm__ uint8_t* "
        "__restrict__ arg49) {\n}\n");
    EXPECT_EQ(resultString.length(), golden.length());
    EXPECT_EQ(resultString, golden);
}
