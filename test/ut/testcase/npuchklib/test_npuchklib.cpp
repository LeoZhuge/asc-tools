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
#include "mockcpp/mockcpp.hpp"
#include <cmath>
#include <fstream>
#define private public
#define protected public
#include "stub_def.h"
#include "intri_fun.h"
#include "npuchk.h"
#include "executor.h"

using namespace std;
using namespace npuchk;

namespace npuchk {
extern void AscendCKernelBegin(const char* kernName, int argn, uint64_t* argv);
extern void AscendCKernelEnd(const char* kernName, int argn, uint64_t* argv);
extern void AscendCBlockBegin(int32_t blkidx, const char* kernName, int32_t argn, const uint64_t* argv);
extern void AscendCBlockEnd(int32_t blkidx, const char* kernName, int32_t argn, const uint64_t* argv);
extern ofstream& GetNpuchkStream(void);
extern void AscendCQueCreate(uint8_t srcQuePos, uint8_t dstQuePos, uint8_t depth);
extern void AscendCBufInit(uint8_t bufPos, uint8_t type, uint8_t num, uint64_t addr, uint64_t len);
extern void AscendCBufAlloc(uint8_t quePos, uint8_t bufPos, uint64_t addr, uint64_t len);
extern void AscendCBufEnque(uint8_t srcQuePos, uint8_t dstQuePos, uint8_t bufPos, uint64_t addr);
extern void AscendCBufDeque(uint8_t srcQuePos, uint8_t dstQuePos, uint8_t bufPos, uint64_t addr);
extern void AscendCBufAbsAddr(uint8_t hardware, uint64_t addr, uint64_t len);
extern void AscendCBufFree(uint8_t quePos, uint8_t bufPos, uint64_t addr, uint64_t len);
extern void AscendCBufGet(uint8_t quePos, uint8_t bufPos, uint64_t addr, uint64_t len);
extern void set_atomic_none();
extern void set_atomic_f32();
extern void set_atomic_s32();
extern void set_atomic_s16();
extern void set_atomic_f16();
extern void set_atomic_bf16();
extern void set_atomic_s8();
extern void SetGMChkReWriteFlag();
extern void AscendCTBufPoolInit(uint8_t bufPos, uint64_t addr, uint64_t len, uint64_t tbufPoolHandle);
extern void AscendCUpdateTbufPoolStatus(uint64_t tbufPoolHandle, bool isReset);
extern void AscendCRecordPoolHierarchy(uint64_t pre, uint64_t back);
extern void AscendCTBufPoolResetCheck(uint8_t bufPos, uint64_t addr, uint64_t len, uint64_t tbufPoolHandle);
extern void AscendCEnInterruptExit();
} // namespace npuchk
extern std::vector<std::string> g_argTypeList;

class TEST_KERNEL_BEGIN : public testing::Test {
protected:
    void SetUp() {}
    void TearDown() {
        GlobalMockObject::verify();
    }
};

TEST_F(TEST_KERNEL_BEGIN, AscendCBlockKernelBeginEndTest)
{
    string kernelName = "test_kernel_begin";
    constexpr int32_t argn = 2;
    uint64_t argv[argn] = {0x111, (uint64_t)nullptr};
    MOCKER_CPP(AscendC::GmGetUserSize).stubs().will(returnValue(32));
    npuchk::AscendCKernelBegin(kernelName.c_str(), argn, argv);
    npuchk::AscendCKernelEnd(kernelName.c_str(), argn, argv);
    int32_t addsize = npuchk::NpuchkExecutor().gmaddrs_.size();
    EXPECT_NE(addsize, 0);
}

class TEST_NPU_CHECK : public testing::Test {
protected:
    void SetUp() {}
    void TearDown() {}
};

TEST_F(TEST_NPU_CHECK, AscendCBlockBeginEndTest)
{
    // use macro to make log file name different
#if (__CCE_AICORE__ == 200)
#if (__UT_CHIP_VER__ == 710)
    int32_t blkidx = 20;
#elif (__UT_CHIP_VER__ == 610)
    int32_t blkidx = 15;
#endif
#elif (__CCE_AICORE__ == 100)
    int32_t blkidx = 24;
#elif (__CCE_AICORE__ == 220)
#if defined(__DAV_C220_VEC__)
    int32_t blkidx = 16;
#else
    int32_t blkidx = 30;
#endif
#elif (__CCE_AICORE__ == 300)
    int32_t blkidx = 20;
#endif
    string kernelName = "test_npu_block";
    constexpr int32_t argn = 50;
    uint64_t argv[argn];

    // generate test_npu_block_50_npuchk.log
    npuchk::AscendCKernelBegin(kernelName.c_str(), argn, argv);
    npuchk::AscendCBlockBegin(blkidx, kernelName.c_str(), argn, argv);
    npuchk::OpInstT inst;
    inst.opname = "set_flag";
    inst.optype = OP_SETFLAG;
    inst.dmainfo = { DMA_MT_UB, DMA_MT_UB, DMA_DT_F16 };
    inst.opvars = { { npuchk::OP_VAR_REG, 0x1080 } };
    inst.dmacfg = { 32, 32, 32, PIPE_V };
    inst.flags = { PIPE_V, PIPE_V, EVENT_ID0 };
    NpuchkExecutor().ExecuteCode(inst);
    npuchk::AscendCBlockEnd(blkidx, kernelName.c_str(), argn, argv);
    npuchk::AscendCKernelEnd(kernelName.c_str(), argn, argv);

    // check test_npu_block_50_npuchk.log
    ifstream resultFile;
    std::stringstream streambuffer;
    std::string fileName = "./npuchk/" + kernelName + "_" + to_string(blkidx) + "_0_mix_npuchk.log";
    resultFile.open(fileName, ios::in);
    EXPECT_TRUE(resultFile.is_open());
    streambuffer << resultFile.rdbuf();
    string resultString(streambuffer.str());
    const string golden("[Executor] [STAT] codes 1");
    size_t pos = resultString.find(golden);
    EXPECT_NE(pos, std::string::npos);
    const string golden1("[ErrorSync3]");
    size_t pos1 = resultString.find(golden1);
    EXPECT_NE(pos1, std::string::npos);
}

TEST_F(TEST_NPU_CHECK, AscendCBlockWithExceptionTest)
{
//     // use macro to make log file name different
#if (__CCE_AICORE__ == 200)
#if (__UT_CHIP_VER__ == 710)
    int32_t blkidx = 20;
#elif (__UT_CHIP_VER__ == 610)
    int32_t blkidx = 15;
#endif
#elif (__CCE_AICORE__ == 100)
    int32_t blkidx = 24;
#elif (__CCE_AICORE__ == 220)
#if defined(__DAV_C220_VEC__)
    int32_t blkidx = 16;
#else
    int32_t blkidx = 30;
#endif
#elif (__CCE_AICORE__ == 300)
    int32_t blkidx = 31;
#endif
    string kernelName = "test_npu_block_with_exp";
    constexpr int32_t argn = 48;
    uint64_t argv[argn];

    npuchk::AscendCKernelBegin(kernelName.c_str(), argn, argv);
    npuchk::AscendCBlockBegin(blkidx, kernelName.c_str(), argn, argv);
    npuchk::AscendCEnInterruptExit();
    npuchk::OpInstT inst = { "copy_gm_to_ubuf",
        1950351360,
        { 0, 0 },
        npuchk::OP_DMA,
        { npuchk::DMA_MT_OUT, npuchk::DMA_MT_UB, npuchk::DMA_DT_MAX },
        { 32, 32, 32, PIPE_MTE2 },
        { { npuchk::OP_VAR_REGM, 140737352634384},
        { npuchk::OP_VAR_REGM, 140737280577552},
        { npuchk::OP_VAR_REG, 118489104 } }, 2, 2, {PIPE_S, PIPE_S, EVENT_ID0} };
    EXPECT_THROW({NpuchkExecutor().ExecuteCode(inst);}, std::logic_error);
    npuchk::AscendCBlockEnd(blkidx, kernelName.c_str(), argn, argv);
    npuchk::AscendCKernelEnd(kernelName.c_str(), argn, argv);
}


TEST_F(TEST_NPU_CHECK, SetAtomicCase)
{
    MOCKER(npuchk::set_atomic_none).expects(once());
    npuchk::set_atomic_none();
    npuchk::set_atomic_f32();
    npuchk::set_atomic_s32();
    npuchk::set_atomic_s16();
    npuchk::set_atomic_f16();
    npuchk::set_atomic_bf16();
    npuchk::set_atomic_s8();
    npuchk::AscendCRecordPoolHierarchy(0,1);
    EXPECT_NO_THROW(GlobalMockObject::verify());
}

TEST_F(TEST_NPU_CHECK, GetAtomicCase)
{
    npuchk::set_atomic_none();
    EXPECT_EQ(npuchk::GetAtomicDType(), npuchk::DMA_DT_MAX);
}

TEST_F(TEST_NPU_CHECK, NpuchkMemTbufPoolTestCase)
{
    MOCKER(npuchk::AscendCTBufPoolResetCheck).expects(once());
    bool isReset = true;
    uint8_t pos = 11;
    uint64_t poolLen = 65536;
    uint64_t addr = 0;
    uint64_t tbufPoolHandle1 = 1024;
    uint64_t tbufPoolHandle2 = 4096;
    npuchk::AscendCTBufPoolInit(pos, addr, poolLen, tbufPoolHandle1);
    npuchk::AscendCTBufPoolInit(pos, addr, poolLen, tbufPoolHandle2);
    npuchk::AscendCUpdateTbufPoolStatus(tbufPoolHandle1, isReset);
    uint64_t bufLen = 128;
    npuchk::AscendCTBufPoolResetCheck(pos, addr, bufLen, tbufPoolHandle2);
    EXPECT_NO_THROW(GlobalMockObject::verify());
}

TEST_F(TEST_NPU_CHECK, NpuchkMemTbufPoolNoInitTestCase)
{
    MOCKER(npuchk::AscendCTBufPoolResetCheck).expects(once());
    bool isReset = true;
    uint8_t pos = 11;
    uint64_t poolLen = 65536;
    uint64_t addr = 0;
    uint64_t tbufPoolHandle1 = 1024;
    uint64_t tbufPoolHandle2 = 128;
    npuchk::AscendCTBufPoolInit(pos, addr, poolLen, tbufPoolHandle1);
    npuchk::AscendCUpdateTbufPoolStatus(tbufPoolHandle2, isReset);
    uint64_t bufLen = 128;
    npuchk::AscendCTBufPoolResetCheck(pos, addr, bufLen, tbufPoolHandle2);
    EXPECT_NO_THROW(GlobalMockObject::verify());
}

TEST_F(TEST_NPU_CHECK, NpuchkMemTbufPoolNoResetTestCase)
{
    MOCKER(npuchk::AscendCTBufPoolResetCheck).expects(exactly(2));
    bool isReset = false;
    uint8_t pos = 11;
    uint64_t poolLen = 65536;
    uint64_t addr = 11020;
    uint64_t tbufPoolHandle1 = 2096;
    uint64_t tbufPoolHandle2 = 64;
    npuchk::AscendCTBufPoolInit(pos, addr, poolLen, tbufPoolHandle1);
    npuchk::AscendCTBufPoolInit(pos, addr, poolLen, tbufPoolHandle2);
    npuchk::AscendCUpdateTbufPoolStatus(tbufPoolHandle1, isReset);
    npuchk::AscendCUpdateTbufPoolStatus(tbufPoolHandle2, isReset);
    uint64_t bufLen = 128;
    npuchk::AscendCTBufPoolResetCheck(pos, addr, bufLen, tbufPoolHandle1);
    npuchk::AscendCTBufPoolResetCheck(pos, addr, bufLen, tbufPoolHandle2);
    EXPECT_NO_THROW(GlobalMockObject::verify());
}

struct NpuchkMemTypeNameTestParams {
    int type;
};

class NpuchkMemTypeNameTestsuite : public testing::Test,
    public testing::WithParamInterface<NpuchkMemTypeNameTestParams> {
protected:
    void SetUp() {}
    void TearDown() {}
};

INSTANTIATE_TEST_CASE_P(TEST_NPUCHK_TYPE_NAME, NpuchkMemTypeNameTestsuite,
    ::testing::Values(NpuchkMemTypeNameTestParams { 0 }, NpuchkMemTypeNameTestParams { 1 },
    NpuchkMemTypeNameTestParams { 2 }, NpuchkMemTypeNameTestParams { 3 }, NpuchkMemTypeNameTestParams { 4 },
    NpuchkMemTypeNameTestParams { 5 }, NpuchkMemTypeNameTestParams { 6 }));

TEST_P(NpuchkMemTypeNameTestsuite, NpuchkMemTypeNameTestCase)
{
    auto param = GetParam();
    npuchk::AscendCQueCreate(0, 0, 0);
    npuchk::AscendCBufInit(0, 0, 0, 0, 0);
    npuchk::AscendCBufEnque(0, 0, 0, 0);
    npuchk::AscendCBufDeque(0, 0, 0, 0);
    npuchk::AscendCBufAbsAddr(0, 0, 0);
    const char* PipeName = npuchk::MemTypeName(param.type);
    EXPECT_NE(PipeName, nullptr);
    //init
    for (auto i = 0; i < 12; i++) {
        npuchk::AscendCBufInit(i, 1, 1, 1001 + i, 23);
    }
    //vecin
    npuchk::AscendCBufAlloc(1, 9, 1001, 23);
    npuchk::AscendCBufGet(1, 9, 1001, 23);
    npuchk::AscendCBufEnque(0, 9, 9, 1001);
    npuchk::AscendCBufDeque(0, 9, 9, 1001);
    npuchk::AscendCBufFree(1, 9, 1007, 23);
    //vecout
    npuchk::AscendCBufAlloc(1, 10, 1002, 23);
    npuchk::AscendCBufGet(1, 10, 1002, 23);
    npuchk::AscendCBufEnque(10, 9, 10, 1002);
    npuchk::AscendCBufDeque(10, 9, 10, 1002);
    npuchk::AscendCBufFree(1, 10, 1007, 23);
    //vecalc
    npuchk::AscendCBufAlloc(1, 11, 1003, 23);
    npuchk::AscendCBufGet(1, 11, 1003, 23);
    npuchk::AscendCBufEnque(11, 9, 11, 1007);
    npuchk::AscendCBufDeque(11, 9, 11, 1003);
    npuchk::AscendCBufFree(1, 11, 1003, 23);
    const char* typeName = npuchk::MemTypeName(param.type);
    EXPECT_NE(typeName, nullptr);
}