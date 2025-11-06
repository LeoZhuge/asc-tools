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
#define private public
#define protected public
#include "engine.h"
#include "executor.h"
#include "stub_def.h"
#include "test_utils.h"

using namespace std;

namespace npuchk {
extern void AscendCBlockBegin(int32_t blkidx, const char* kernName, int32_t argn, const uint64_t* argv);
extern void AscendCBlockEnd(int32_t blkidx, const char* kernName, int32_t argn, const uint64_t* argv);
extern void AscendCBufInit(uint8_t bufPos, uint8_t type, uint8_t num, uint64_t addr, uint64_t len);
extern void AscendCBufAlloc(uint8_t quePos, uint8_t bufPos, uint64_t addr, uint64_t len);
extern void AscendCBufFree(uint8_t quePos, uint8_t bufPos, uint64_t addr, uint64_t len);
extern void AscendCTBufPoolInit(uint8_t bufPos, uint64_t addr, uint64_t len, uint64_t tbufPoolHandle);
extern void AscendCUpdateTbufPoolStatus(uint64_t tbufPoolHandle, bool isReset);
extern void AscendCRecordPoolHierarchy(uint64_t pre, uint64_t back);
extern void AscendCTBufPoolResetCheck(uint8_t bufPos, uint64_t addr, uint64_t len, uint64_t tbufPoolHandle);
extern ofstream& GetNpuchkStream(void);
} // namespace npuchk

class TEST_ENGINE_FUNC : public testing::Test {
protected:
    void SetUp() {
        std::vector<ArgInfoT> tmpArgInfoList;
        uint8_t a = 0;
        std::vector<uint8_t *> tmpVec;
        tmpVec.push_back(&a);
        ArgInfoT argInfoArr[4] = {{"tensor", tmpVec}, {"tensorlist", tmpVec}, {"workspace", tmpVec}, {"tiling", tmpVec}};
        tmpArgInfoList.emplace_back(argInfoArr[0]);
        tmpArgInfoList.emplace_back(argInfoArr[1]);
        tmpArgInfoList.emplace_back(argInfoArr[2]);
        tmpArgInfoList.emplace_back(argInfoArr[3]);
        AscendC::SetArgInfoList(tmpArgInfoList);
    }
    void TearDown() {
        AscendC::SetArgInfoList({});
        GlobalMockObject::verify();
        GlobalMockObject::reset();
    }
};

TEST_F(TEST_ENGINE_FUNC, EngineContruct)
{
    string name = "test_name";
#if __CCE_AICORE__ == 200
    pipe_t type = PIPE_MTE4;
#else
    pipe_t type = PIPE_S;
#endif
    npuchk::Engine eng(name.c_str(), type);
    EXPECT_EQ(eng.GetPipeName(), name);
    EXPECT_EQ(eng.GetPipeID(), type);
    EXPECT_EQ(eng.pc_, 0);
}

void TestInsts(std::vector<npuchk::OpInstT>& insts)
{
    npuchk::OpInstT inst;
    inst = { "copy_gm_to_ubuf",
        1950351360,
        { 0, 0 },
        npuchk::OP_DMA,
        { npuchk::DMA_MT_OUT, npuchk::DMA_MT_UB, npuchk::DMA_DT_MAX },
        { 32, 32, 32, PIPE_MTE2 },
        { { npuchk::OP_VAR_REGM, ALIGN_ADDR(140737352634384) },
        { npuchk::OP_VAR_REGM, ALIGN_ADDR(140737280577552) },
        { npuchk::OP_VAR_REG, 118489104 } }, 2, 2, {PIPE_S, PIPE_S, EVENT_ID0} };
    insts.emplace_back(inst);
    inst = { "copy_ubuf_to_gm_align_b16",
        1950351360,
        { 0, 0 },
        npuchk::OP_DMA,
        { npuchk::DMA_MT_UB, npuchk::DMA_MT_OUT, npuchk::DMA_DT_MAX },
        { 1, 32, 1, PIPE_MTE3},
        { { npuchk::OP_VAR_REGM, 0x1111111 },
        { npuchk::OP_VAR_REGM, 0x1111111 },
        { npuchk::OP_VAR_REG, 0x1111111},
        { npuchk::OP_VAR_REG, 0x1111111} }, 2, 2, {PIPE_S, PIPE_S, EVENT_ID0} };
    insts.emplace_back(inst);
    inst = { "set_flag",
        1084227584,
        { 0, 0 },
        npuchk::OP_SETFLAG,
        { npuchk::DMA_MT_MAX, npuchk::DMA_MT_MAX, npuchk::DMA_DT_MAX },
        { 0, 0, 0, PIPE_ALL },
        { { npuchk::OP_VAR_IMM, 4224 } }, 2, 2, {PIPE_S, PIPE_S, EVENT_ID0} };
    insts.emplace_back(inst);
    inst = { "set_vector_mask",
        2151677952,
        { 0, 0 },
        npuchk::OP_MASK,
        { npuchk::DMA_MT_MAX, npuchk::DMA_MT_MAX, npuchk::DMA_DT_MAX },
        { 0, 0, 0, PIPE_ALL },
        { { npuchk::OP_VAR_IMM, 0xffffffffffffffff }, { npuchk::OP_VAR_IMM, 0 } },
        2, 2, {PIPE_S, PIPE_S, EVENT_ID0} };
    insts.emplace_back(inst);
    inst = { "set_vector_mask",
        2151677952,
        { 0, 0 },
        npuchk::OP_MASK,
        { npuchk::DMA_MT_MAX, npuchk::DMA_MT_MAX, npuchk::DMA_DT_MAX },
        { 0, 0, 0, PIPE_ALL },
        { { npuchk::OP_VAR_IMM, 0 }, { npuchk::OP_VAR_IMM, 0xffffffffffffffff } },
        2, 2, {PIPE_S, PIPE_S, EVENT_ID0} };
    insts.emplace_back(inst);
    inst = { "set_vector_mask",
        2151677952,
        { 0, 0 },
        npuchk::OP_MASK,
        { npuchk::DMA_MT_MAX, npuchk::DMA_MT_MAX, npuchk::DMA_DT_MAX },
        { 0, 0, 0, PIPE_ALL },
        { { npuchk::OP_VAR_IMM, 0xffffffffffffffff }, { npuchk::OP_VAR_IMM, 0xffffffffffffffff } },
        2, 2, {PIPE_S, PIPE_S, EVENT_ID0} };
    insts.emplace_back(inst);
    inst = { "vlrelu",
        2453667840,
        { 0, 0 },
        npuchk::OP_VEC,
        { npuchk::DMA_MT_MAX, npuchk::DMA_MT_MAX, npuchk::DMA_DT_MAX },
        { 0, 0, 0, PIPE_ALL },
        { { npuchk::OP_VAR_REGM, ALIGN_ADDR(140737352765456) },
        { npuchk::OP_VAR_REGM, ALIGN_ADDR(140737352634384) },
        { npuchk::OP_VAR_REG, 11878 },
        { npuchk::OP_VAR_REG, 16285025083024539649 } }, 2, 2, {PIPE_S, PIPE_S, EVENT_ID0} };
    insts.emplace_back(inst);
    inst = { "pipe_barrier",
        1088421888,
        { 0, 0 },
        npuchk::OP_BAR,
        { npuchk::DMA_MT_MAX, npuchk::DMA_MT_MAX, npuchk::DMA_DT_MAX },
        { 0, 0, 0, PIPE_ALL },
        { { npuchk::OP_VAR_IMM, 6144 } }, 2, 2, {PIPE_V, PIPE_V, EVENT_ID0} };
    insts.emplace_back(inst);
    inst = { "pipe_barrier",
        1088421888,
        { 0, 0 },
        npuchk::OP_BAR,
        { npuchk::DMA_MT_MAX, npuchk::DMA_MT_MAX, npuchk::DMA_DT_MAX },
        { 0, 0, 0, PIPE_ALL },
        { { npuchk::OP_VAR_IMM, 1024 } }, 2, 2, {PIPE_ALL, PIPE_ALL, EVENT_ID0} };
    insts.emplace_back(inst);
    inst = { "vlrelu",
        2453667840,
        { 0, 0 },
        npuchk::OP_VEC,
        { npuchk::DMA_MT_MAX, npuchk::DMA_MT_MAX, npuchk::DMA_DT_MAX },
        { 0, 0, 0, PIPE_ALL },
        { { npuchk::OP_VAR_REGM, ALIGN_ADDR(140737352896528) },
        { npuchk::OP_VAR_REGM, ALIGN_ADDR(140737352765456) },
        { npuchk::OP_VAR_REG, 11878 },
        { npuchk::OP_VAR_REG, 16285025083024539649 } }, 2, 2, {PIPE_S, PIPE_S, EVENT_ID0} };
    insts.emplace_back(inst);
    inst = { "wait_flag",
        1086324736,
        { 0, 0 },
        npuchk::OP_WAITFLAG,
        { npuchk::DMA_MT_MAX, npuchk::DMA_MT_MAX, npuchk::DMA_DT_MAX },
        { 0, 0, 0, PIPE_ALL },
        { { npuchk::OP_VAR_IMM, 4224 } }, 2, 2, {PIPE_S, PIPE_S, EVENT_ID0} };
    insts.emplace_back(inst);
}

void TestInstsMask(std::vector<npuchk::OpInstT>& insts)
{
    npuchk::OpInstT inst;
    inst = { "set_vector_mask",
        2151677952,
        { 0, 0 },
        npuchk::OP_MASK,
        { npuchk::DMA_MT_MAX, npuchk::DMA_MT_MAX, npuchk::DMA_DT_MAX },
        { 0, 0, 0, PIPE_ALL },
        { { npuchk::OP_VAR_IMM, 0 }, { npuchk::OP_VAR_IMM, 32 } },
        2, 2, {PIPE_S, PIPE_S, EVENT_ID0} };
    insts.emplace_back(inst);
    inst = { "vadd",
        2453667840,
        { 0, 0 },
        npuchk::OP_VEC,
        { npuchk::DMA_MT_MAX, npuchk::DMA_MT_MAX, npuchk::DMA_DT_MAX },
        { 0, 0, 0, PIPE_ALL },
        { { npuchk::OP_VAR_REGM, ALIGN_ADDR(140737352896528) },
        { npuchk::OP_VAR_REGM, ALIGN_ADDR(140737352765456) },
        { npuchk::OP_VAR_REG, 11878 },
        { npuchk::OP_VAR_REG, 0x0101010101010101 } }, 2, 2, {PIPE_S, PIPE_S, EVENT_ID0} };
    insts.emplace_back(inst);
    inst = { "set_vector_mask",
        2151677952,
        { 0, 0 },
        npuchk::OP_MASK,
        { npuchk::DMA_MT_MAX, npuchk::DMA_MT_MAX, npuchk::DMA_DT_MAX },
        { 0, 0, 0, PIPE_ALL },
        { { npuchk::OP_VAR_IMM, 0xffffffffffffffff }, { npuchk::OP_VAR_IMM, 0xffffffffffffffff } },
        2, 2, {PIPE_S, PIPE_S, EVENT_ID0} };
    insts.emplace_back(inst);
}

TEST_F(TEST_ENGINE_FUNC, EngineExecute)
{
    string name = "test_name";
    pipe_t type = PIPE_V;

    // use macro to make log file name different
    // add ut chip version to distinguish ascend310p and ascend 610
    // the both targets may rm the same file at same time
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
    constexpr int32_t argn = 4;
    uint64_t argv[argn] = {0x1111, 0x2222, 0x3333, 0x4444};
    MOCKER_CPP(AscendC::GmGetUserSize).stubs().will(returnValue(32));
    npuchk::Executor exec;
    exec.GMInit(argn, argv);
    std::vector<npuchk::OpInstT> insts;
    TestInsts(insts);
    setenv("TIK_ICPU_LOG_DIR", "./", 1);
    for (auto it = insts.cbegin(); it != insts.cend(); it++) {
        npuchk::PipeEventT ev = { (pipe_t)4, (pipe_t)1, (event_t)0 };
        std::vector<npuchk::DataT> data = { { 0x0, 0x1000, npuchk::DMA_MT_UB, npuchk::DSTAT_READ } };
        std::vector<npuchk::DataT> dwr1 = { { 0x0, 0x1000, npuchk::DMA_MT_UB, npuchk::DSTAT_WRITE},
                                           { 0x2000, 0x1000, npuchk::DMA_MT_UB, npuchk::DSTAT_WRITE},
                                            { 0x2200, 0x10000, npuchk::DMA_MT_OUT, npuchk::DSTAT_WRITE} };
        std::vector<npuchk::DataT> dwr2 = { { 0x0, 0x1000, npuchk::DMA_MT_UB, npuchk::DSTAT_WRITE},
                                           { 0x2100, 0x1000, npuchk::DMA_MT_UB, npuchk::DSTAT_WRITE},
                                            { 0x2200, 0x1000, npuchk::DMA_MT_OUT, npuchk::DSTAT_WRITE},
                                            {0x7ffff7e91019,0xe300, npuchk::DMA_MT_UB, npuchk::DSTAT_WRITE},
                                            {0x7ffff7e91019,0x1, npuchk::DMA_MT_OUT, npuchk::DSTAT_WRITE},
                                            {0x7ffff7e91019,0xe300, npuchk::DMA_MT_UB, npuchk::DSTAT_WRITE},
                                            {0x7ffff7e91019,0xe300, npuchk::DMA_MT_OUT, npuchk::DSTAT_WRITE}};
        std::vector<npuchk::DataT> dre1 = { { 0x1, 0x1000, npuchk::DMA_MT_UB, npuchk::DSTAT_READ } };
        std::vector<npuchk::DataT> dre2 = { { 0x1, 0x1000, npuchk::DMA_MT_UB, npuchk::DSTAT_READ },
                                            { 0x2101, 0x1000, npuchk::DMA_MT_UB, npuchk::DSTAT_READ},
                                            { 0x2201, 0x1000, npuchk::DMA_MT_OUT, npuchk::DSTAT_READ},
                                            {0x7ffff7e91019,0xe300, npuchk::DMA_MT_UB, npuchk::DSTAT_READ},
                                            {0x7ffff7e91019,0x1, npuchk::DMA_MT_OUT, npuchk::DSTAT_READ},
                                            {0x7ffff7e91019,0xe300, npuchk::DMA_MT_UB, npuchk::DSTAT_READ},
                                            {0x7ffff7e91019,0xe300, npuchk::DMA_MT_OUT, npuchk::DSTAT_READ} };
        npuchk::OpInstT inst = *it;
        npuchk::Engine eng(name.c_str(), type);
        npuchk::AscendCBufAlloc((uint8_t)npuchk::TBUF_A2, (uint8_t)npuchk::TBUF_A2, 0x10000000, 0x1000);
        npuchk::AscendCBufInit(0, 0, 0, 0, 0);
        npuchk::AscendCBufFree(1, 11, 1003, 23);
        npuchk::AscendCBlockEnd(blkidx, kernelName.c_str(), argn, argv);
        npuchk::AscendCUpdateTbufPoolStatus(0, false);
        npuchk::AscendCRecordPoolHierarchy( 0x10000000, 0x1000);
        npuchk::AscendCTBufPoolResetCheck((uint8_t)npuchk::TBUF_A2, 0x10000000, 0x10000000, 0x1000);
        npuchk::AscendCBlockBegin(blkidx, kernelName.c_str(), argn, argv);
        npuchk::AscendCBufAlloc((uint8_t)npuchk::TBUF_A2, (uint8_t)npuchk::TBUF_A2, 0x10000000, 0x1000);
        npuchk::AscendCBufAlloc((uint8_t)npuchk::TBUF_A2, (uint8_t)npuchk::TBUF_A2, 0x10001000, 0x1000);
        npuchk::AscendCBufInit((uint8_t)npuchk::TBUF_A1, 0, 2, 0x10000, 0x1000);
        npuchk::AscendCBufInit((uint8_t)npuchk::TBUF_A1, 1, 2, 0x20000, 0x1000);
        eng.RecvInst(inst);
        eng.Execute();
        eng.TBuffEvent(npuchk::TBUF_EV_ALLOC,npuchk::TBUF_CO2,0x7ffff7e91020,0xe300);
        eng.TBuffEvent(npuchk::TBUF_EV_ALLOC,npuchk::TBUF_CO2,0x7ffff7e91020,0x1);
        eng.TBuffEvent(npuchk::TBUF_EV_ALLOC,npuchk::TBUF_CO2,0x7ffff7e91020,0xe300);
        eng.TBuffEvent(npuchk::TBUF_EV_ALLOC,npuchk::TBUF_CO2,0x7ffff7e91020,0xe300);
        eng.DataWrite(dwr1);
        eng.DataWrite(dwr2);
        eng.DataRead(dre1);
        eng.DataRead(dre2);
        eng.RecvEvent(ev);
        eng.RecvData(data);
        eng.GetSendEvent(ev);
        eng.DataSync();
        eng.DataWrite(dwr1);
        eng.DataWrite(dwr2);
        eng.DataRead(dre1);
        eng.DataRead(dre2);
        eng.GetSyncData(PIPE_M, data);
        npuchk::AscendCBufFree((uint8_t)npuchk::TBUF_A2, (uint8_t)npuchk::TBUF_A2, 0x10000000, 0x1000);
        npuchk::AscendCBufFree((uint8_t)npuchk::TBUF_A2, (uint8_t)npuchk::TBUF_A2, 0x10002000, 0x1000);
        npuchk::AscendCBlockEnd(blkidx, kernelName.c_str(), argn, argv);

        ifstream resultFile;
        std::stringstream streambuffer;
        std::string fileName = "./npuchk/" + kernelName + "_" + to_string(blkidx) + "_0_mix_npuchk.log";
        resultFile.open(fileName, ios::in);
        EXPECT_TRUE(resultFile.is_open());
        const string golden("[test_name] [EXECUTE] ");
        streambuffer << resultFile.rdbuf();
        string resultString(streambuffer.str());
        size_t pos = resultString.find(golden);
        EXPECT_EQ(remove(fileName.c_str()), 0);
    }
    exec.GMChkMemFree();
}

TEST_F(TEST_ENGINE_FUNC, EngineExecuteMask)
{
    string name = "test_name";
    pipe_t type = PIPE_V;

    // use macro to make log file name different
    // add ut chip version to distinguish ascend310p and ascend 610
    // the both targets may rm the same file at same time
#if (__CCE_AICORE__ == 200)
#if (__UT_CHIP_VER__ == 710)
    int32_t blkidx = 22;
#elif (__UT_CHIP_VER__ == 610)
    int32_t blkidx = 16;
#endif
#elif (__CCE_AICORE__ == 100)
    int32_t blkidx = 23;
#elif (__CCE_AICORE__ == 220)
#if defined(__DAV_C220_VEC__)
    int32_t blkidx = 14;
#else
    int32_t blkidx = 31;
#endif
#elif (__CCE_AICORE__ == 300)
    int32_t blkidx = 21;
#endif
    string kernelName = "test_npu_mask";
    constexpr int32_t argn = 4;
    uint64_t argv[argn] = {0x1111, 0x2222, 0x3333, 0x4444};
    MOCKER_CPP(AscendC::GmGetUserSize).stubs().will(returnValue(32));
    npuchk::Executor exec;
    exec.GMInit(argn, argv);
    npuchk::PipeEventT ev = { (pipe_t)4, (pipe_t)1, (event_t)0 };
    std::vector<npuchk::DataT> data = { { 0x0, 0x1000, npuchk::DMA_MT_UB, npuchk::DSTAT_READ } };
    std::vector<npuchk::DataT> dwr1 = { { 0x0, 0x1000, npuchk::DMA_MT_UB, npuchk::DSTAT_WRITE},
                                        { 0x2000, 0x1000, npuchk::DMA_MT_UB, npuchk::DSTAT_WRITE},
                                        { 0x2200, 0x10000, npuchk::DMA_MT_OUT, npuchk::DSTAT_WRITE} };
    std::vector<npuchk::DataT> dwr2 = { { 0x0, 0x1000, npuchk::DMA_MT_UB, npuchk::DSTAT_WRITE},
                                        { 0x2100, 0x1000, npuchk::DMA_MT_UB, npuchk::DSTAT_WRITE},
                                        { 0x2200, 0x1000, npuchk::DMA_MT_OUT, npuchk::DSTAT_WRITE}};
    std::vector<npuchk::DataT> dre1 = { { 0x1, 0x1000, npuchk::DMA_MT_UB, npuchk::DSTAT_READ } };
    
    npuchk::Engine eng(name.c_str(), type);
    npuchk::AscendCBlockBegin(blkidx, kernelName.c_str(), argn, argv);
    npuchk::AscendCBufAlloc((uint8_t)npuchk::TBUF_A2, (uint8_t)npuchk::TBUF_A2, 0x10000000, 0x1000);
    npuchk::AscendCBufAlloc((uint8_t)npuchk::TBUF_A2, (uint8_t)npuchk::TBUF_A2, 0x10001000, 0x1000);
    npuchk::AscendCBufInit((uint8_t)npuchk::TBUF_A1, 0, 2, 0x10000, 0x1000);
    npuchk::AscendCBufInit((uint8_t)npuchk::TBUF_A1, 1, 2, 0x20000, 0x1000);
    std::vector<npuchk::OpInstT> insts;
    TestInstsMask(insts);
    setenv("TIK_ICPU_LOG_DIR", "./", 1);
    for (auto it = insts.cbegin(); it != insts.cend(); it++) {
        npuchk::OpInstT inst = *it;
        eng.RecvInst(inst);
        eng.Execute();
    }

    npuchk::AscendCBufFree((uint8_t)npuchk::TBUF_A2, (uint8_t)npuchk::TBUF_A2, 0x10000000, 0x1000);
    npuchk::AscendCBufFree((uint8_t)npuchk::TBUF_A2, (uint8_t)npuchk::TBUF_A2, 0x10002000, 0x1000);
    npuchk::AscendCBlockEnd(blkidx, kernelName.c_str(), argn, argv);
    ifstream resultFile;
    std::stringstream streambuffer;
    std::string fileName = "./npuchk/" + kernelName + "_" + to_string(blkidx) + "_0_mix_npuchk.log";
    resultFile.open(fileName, ios::in);
    EXPECT_TRUE(resultFile.is_open());
    const string golden("[test_name] [EXECUTE] ");
    streambuffer << resultFile.rdbuf();
    string resultString(streambuffer.str());
    size_t pos = resultString.find(golden);
    EXPECT_EQ(remove(fileName.c_str()), 0);
}

TEST_F(TEST_ENGINE_FUNC, EngineStatTestCase)
{
    string name = "test_name";
#if __CCE_AICORE__ == 200
    pipe_t type = PIPE_MTE4;
#else
    pipe_t type = PIPE_S;
#endif
    npuchk::Engine eng(name.c_str(), type);
    std::vector<npuchk::OpInstT> insts;
    TestInsts(insts);
    eng.codes_ = insts;
    eng.EngineStat();
    EXPECT_EQ(eng.GetPipeName(), name);
    EXPECT_EQ(eng.GetPipeID(), type);
    EXPECT_EQ(eng.pc_, 0);
}

TEST_F(TEST_ENGINE_FUNC, EngineDataMask)
{
    string name = "test_name_data_mask";
#if __CCE_AICORE__ == 200
    pipe_t type = PIPE_MTE4;
#else
    pipe_t type = PIPE_S;
#endif
    npuchk::Engine eng(name.c_str(), type);
    npuchk::DataT tmp = { 0, 256, npuchk::DMA_MT_UB, npuchk::DSTAT_NONE };
    eng.DataMerge(eng.syncque_, tmp);
    eng.DataMarkRead(tmp);
    EXPECT_EQ(eng.syncque_.size(), 1);
}

TEST_F(TEST_ENGINE_FUNC, EventHasBeenRead)
{
    string name = "test_event_has_been_read";
#if __CCE_AICORE__ == 200
    pipe_t type = PIPE_MTE4;
#else
    pipe_t type = PIPE_S;
#endif
    npuchk::Engine eng(name.c_str(), type);
    npuchk::PipeEventT ev = { PIPE_V, PIPE_S, EVENT_ID0 };
    eng.evsend_.emplace_back(ev);
    eng.EventHasBeenRead(ev);
    EXPECT_EQ(eng.evsend_.size(), 0);
}

TEST_F(TEST_ENGINE_FUNC, GetWaitedEvent)
{
    string name = "test_get_waited_event";
#if __CCE_AICORE__ == 200
    pipe_t type = PIPE_MTE4;
#else
    pipe_t type = PIPE_S;
#endif
    std::vector<npuchk::PipeEventT> evs;
    npuchk::Engine eng(name.c_str(), type);
    npuchk::PipeEventT ev = { PIPE_V, PIPE_S, EVENT_ID0 };
    eng.evwaited_.emplace_back(ev);
    EXPECT_TRUE(eng.GetWaitedEvent(evs));
    EXPECT_FALSE(eng.GetWaitedEvent(evs));
}

TEST_F(TEST_ENGINE_FUNC, WaitFlagPend)
{
    npuchk::OpInstT inst = { "wait_flag",
                             1086324736,
                             { 0, 0 },
                             npuchk::OP_WAITFLAG,
                             { npuchk::DMA_MT_MAX, npuchk::DMA_MT_MAX, npuchk::DMA_DT_MAX },
                             { 0, 0, 0, PIPE_ALL },
                             { { npuchk::OP_VAR_IMM, 4224 } },
                             2, 2, {PIPE_MTE1, PIPE_V, EVENT_ID0} };
    npuchk::Engine eng("vector", PIPE_V);
    eng.RecvInst(inst);
    eng.RecvInst(inst);
    eng.Execute();
    EXPECT_EQ(eng.pc_, 2);
    EXPECT_EQ(eng.evpend_.size(), 2);
}

TEST_F(TEST_ENGINE_FUNC, SetFlagPend)
{
    npuchk::OpInstT inst = { "set_flag",
                             1086324736,
                             { 0, 0 },
                             npuchk::OP_SETFLAG,
                             { npuchk::DMA_MT_MAX, npuchk::DMA_MT_MAX, npuchk::DMA_DT_MAX },
                             { 0, 0, 0, PIPE_ALL },
                             { { npuchk::OP_VAR_IMM, 4224 } },
                             2, 2, {PIPE_MTE1, PIPE_V, EVENT_ID0} };
    npuchk::Engine eng("vector", PIPE_V);
    eng.RecvInst(inst);
    eng.RecvInst(inst);
    eng.Execute();
    eng.Execute();
    EXPECT_EQ(eng.pc_, 2);
}