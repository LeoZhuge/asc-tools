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
#define private public
#define protected public
#include "executor.h"

using namespace std;
using namespace npuchk;

struct ExecutorFuncTestParams {
    npuchk::OpTypeT opty;
};

class ExecutorFuncTestsuite : public testing::Test, public testing::WithParamInterface<ExecutorFuncTestParams> {
protected:
    void SetUp() {}
    void TearDown() {}
};

INSTANTIATE_TEST_CASE_P(TEST_EXECUTORFUNC, ExecutorFuncTestsuite,
    ::testing::Values(ExecutorFuncTestParams { OP_DMA }, ExecutorFuncTestParams { OP_VEC },
    ExecutorFuncTestParams { OP_CUBE }, ExecutorFuncTestParams { OP_SETFLAG }, ExecutorFuncTestParams { OP_WAITFLAG },
    ExecutorFuncTestParams { OP_BAR }, ExecutorFuncTestParams { OP_MAX }));

TEST_P(ExecutorFuncTestsuite, ExecutorFuncTestCase)
{
    npuchk::OpInstT inst;
    auto param = GetParam();
    Executor exec0;
    inst.opname = "S";
    inst.opcode = 10;
    inst.opvars = { { npuchk::OP_VAR_REG, 0x100 }, { npuchk::OP_VAR_REG, 0x100 }, { npuchk::OP_VAR_REG, 0x100 } };
    inst.optype = param.opty;
    inst.dmainfo = { DMA_MT_UB, DMA_MT_UB, DMA_DT_F16 };
    inst.dmacfg = { 32, 32, 32, PIPE_V };
    inst.flags = {PIPE_V, PIPE_S, EVENT_ID0};
    exec0.EnExcutor();
    exec0.ExecuteCode(inst);
    if (inst.optype == OP_BAR) {
        inst.flags = {PIPE_ALL, PIPE_ALL, EVENT_ID0};
        exec0.ExecuteCode(inst);
    }
    EXPECT_NE(exec0.codes_, 0);
}

TEST_P(ExecutorFuncTestsuite, ExecutorFuncFailTestCase)
{
    npuchk::OpInstT inst;
    auto param = GetParam();
    Executor exec0;
    inst.opname = "S";
    inst.opcode = 10;
    inst.opvars = { { npuchk::OP_VAR_REG, 0x100 }, { npuchk::OP_VAR_REG, 0x100 }, { npuchk::OP_VAR_REG, 0x100 } };
    inst.optype = param.opty;
    inst.dmainfo = { DMA_MT_UB, DMA_MT_UB, DMA_DT_F16 };
    inst.dmacfg = { 32, 32, 32, PIPE_V };
    inst.flags = {PIPE_V, PIPE_S, EVENT_ID0};
    exec0.ExecuteCode(inst);
    if (inst.optype == OP_BAR) {
        inst.flags = {PIPE_ALL, PIPE_ALL, EVENT_ID0};
        exec0.ExecuteCode(inst);
    }
    EXPECT_EQ(exec0.codes_, 0);
}

struct ExecutorTestParams {
    DmaMtypeT src;
    DmaMtypeT dst;
    uint32_t burstGolden;
    uint32_t srcgapGolden;
    uint32_t dstgapGolden;
    pipe_t pipeGolden;
};

class ExecutorTestsuite : public testing::Test, public testing::WithParamInterface<ExecutorTestParams> {
protected:
    void SetUp() {}
    void TearDown() {}
};

INSTANTIATE_TEST_CASE_P(TEST_NPUCHK_EXECUTOR, ExecutorTestsuite,
    ::testing::Values(ExecutorTestParams { DMA_MT_L0C, DMA_MT_UB, 1024, 1024, 32, PIPE_V },
    ExecutorTestParams { DMA_MT_L0C, DMA_MT_UB, 512, 512, 32, PIPE_V },
    ExecutorTestParams { DMA_MT_UB, DMA_MT_L0C, 1024, 32, 1024, PIPE_V },
    ExecutorTestParams { DMA_MT_UB, DMA_MT_UB, 32, 32, 32, PIPE_V },
    ExecutorTestParams { DMA_MT_UB, DMA_MT_L1, 32, 32, 32, PIPE_MTE3 },
    ExecutorTestParams { DMA_MT_L1, DMA_MT_UB, 32, 32, 32, PIPE_MTE1 },
    ExecutorTestParams { DMA_MT_OUT, DMA_MT_UB, 32, 32, 32, PIPE_MTE2 },
    ExecutorTestParams { DMA_MT_UB, DMA_MT_OUT, 32, 32, 32, PIPE_MTE3 },
    ExecutorTestParams { DMA_MT_OUT, DMA_MT_L1, 32, 32, 32, PIPE_MTE2 }));

TEST_P(ExecutorTestsuite, ExecutorTestCase)
{
    npuchk::OpInstT inst;
    auto param = GetParam();
    DmaConfigT cfg { param.burstGolden, param.srcgapGolden, param.dstgapGolden, param.pipeGolden };
    DmaInfoT dmaInfo { param.src, param.dst, DMA_DT_F16 };
    Executor exec;
    inst.dmainfo = dmaInfo;
    inst.dmacfg = cfg;
    inst.flags = {PIPE_S, PIPE_S, EVENT_ID0};
    pipe_t pipe = exec.GetDmaPipe(inst);

    EXPECT_EQ(pipe, param.pipeGolden);
}

struct InstrTestParams {
    OpTypeT optype;
    DmaInfoT dmainfo;
    vector<OpVarT> opvars;
    PipeEventT flags;
    pipe_t pipeGolden;
};

class GetExecPipeTestsuite : public testing::Test, public testing::WithParamInterface<InstrTestParams> {
protected:
    void SetUp() {}
    void TearDown() {}
};

INSTANTIATE_TEST_CASE_P(TEST_NPUCHK_EXEC_PIPE, GetExecPipeTestsuite,
    ::testing::Values(
    InstrTestParams { OP_DMA, { DMA_MT_UB, DMA_MT_UB, DMA_DT_F16 }, { { npuchk::OP_VAR_REG, 0x100 } }, {PIPE_V, PIPE_V, EVENT_ID0}, PIPE_V },
    InstrTestParams { OP_VEC, { DMA_MT_UB, DMA_MT_UB, DMA_DT_F16 }, { { npuchk::OP_VAR_REG, 0x100 } }, {PIPE_V, PIPE_V, EVENT_ID0}, PIPE_V },
    InstrTestParams { OP_CUBE, { DMA_MT_UB, DMA_MT_UB, DMA_DT_F16 }, { { npuchk::OP_VAR_REG, 0x100 } }, {PIPE_M, PIPE_M, EVENT_ID0}, PIPE_M },
    InstrTestParams { OP_SETFLAG, { DMA_MT_UB, DMA_MT_UB, DMA_DT_F16 }, { { npuchk::OP_VAR_REG, 0x100 } }, {PIPE_S, PIPE_M, EVENT_ID0}, PIPE_S },
    InstrTestParams { OP_WAITFLAG, { DMA_MT_UB, DMA_MT_UB, DMA_DT_F16 }, { { npuchk::OP_VAR_REG, 0x100 } }, {PIPE_S, PIPE_M, EVENT_ID0}, PIPE_M },
    InstrTestParams { OP_BAR, { DMA_MT_UB, DMA_MT_UB, DMA_DT_F16 }, { { npuchk::OP_VAR_REG, 0x100 } }, {PIPE_S, PIPE_S, EVENT_ID0}, PIPE_S }));

TEST_P(GetExecPipeTestsuite, EngineExecuteTest)
{
    auto param = GetParam();
    npuchk::OpInstT inst;
    inst.optype = param.optype;
    inst.dmainfo = param.dmainfo;
    inst.opvars = param.opvars;
    inst.flags = param.flags;
    inst.dmacfg = { 32, 32, 32, PIPE_V };

    Executor exec = NpuchkExecutor();
    pipe_t ret = exec.GetExecPipe(inst);
    EXPECT_EQ(ret, param.pipeGolden);
}
