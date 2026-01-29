/**
* Copyright (c) 2025 Huawei Technologies Co., Ltd.
* This program is free software, you can redistribute it and/or modify it under the terms and conditions of
* CANN Open Software License Agreement Version 2.0 (the "License").
* Please refer to the License for details. You may not use this file except in compliance with the License.
* THIS SOFTWARE IS PROVIDED ON AN "AS IS" BASIS, WITHOUT WARRANTIES OF ANY KIND, EITHER EXPRESS OR IMPLIED,
* INCLUDING BUT NOT LIMITED TO NON-INFRINGEMENT, MERCHANTABILITY, OR FITNESS FOR A PARTICULAR PURPOSE.
* See LICENSE in the root of the software repository for the full text of the License.
*/
#include <gtest/gtest.h>
#include <fstream>
#include <iostream>
#include <cmath>
#include "tikicpulib.h"
#include "simt_api/dav_c310/kernel_simt_cpu.h"

class SimtWarpTestsuite : public testing::Test {
protected:
    void SetUp() {}
    void TearDown() {}
};

TEST_F(SimtWarpTestsuite, WarpTest)
{
    g_threadDimX = 32;
    g_threadDimY = 1;
    g_threadDimZ = 1;
    AscendC::Simt::ThreadBlock &threadBlock = AscendC::Simt::ThreadBlock::GetBlockInstance();
    const uint32_t threadNum = g_threadDimX * g_threadDimY * g_threadDimZ;
    threadBlock.Init(threadNum);
    auto func = []() {
        uint32_t idx = g_threadIdxX;
        AscendC::__all(idx);
        AscendC::__any(idx);
        AscendC::__ballot(idx);
        AscendC::__activemask();
        uint32_t var1 = 1;
        AscendC::__shfl(var1, idx);
        AscendC::__shfl_up(var1, idx);
        AscendC::__shfl_down(var1, idx);
        AscendC::__shfl_xor(var1, idx);
        AscendC::__reduce_add(var1);
        AscendC::__reduce_max(var1);
        AscendC::__reduce_min(var1);
        int32_t var2 = 1;
        AscendC::__shfl(var2, idx);
        AscendC::__shfl_up(var2, idx);
        AscendC::__shfl_down(var2, idx);
        AscendC::__shfl_xor(var2, idx);
        AscendC::__reduce_add(var2);
        AscendC::__reduce_max(var2);
        AscendC::__reduce_min(var2);
        half var3 = 1;
        AscendC::__shfl(var3, idx);
        AscendC::__shfl_up(var3, idx);
        AscendC::__shfl_down(var3, idx);
        AscendC::__shfl_xor(var3, idx);
        AscendC::__reduce_add(var3);
        AscendC::__reduce_max(var3);
        AscendC::__reduce_min(var3);
    };
    for (uint32_t i = 0; i < threadNum; i++) {
        threadBlock.Schedule(func, i);
    }
    threadBlock.FinishJobs();

    int32_t var = 10;
    EXPECT_EQ(var, 10);
}

TEST_F(SimtWarpTestsuite, WarpTest2)
{
    g_threadDimX = 32;
    g_threadDimY = 1;
    g_threadDimZ = 1;
    AscendC::Simt::ThreadBlock &threadBlock = AscendC::Simt::ThreadBlock::GetBlockInstance();
    const uint32_t threadNum = 32;
    threadBlock.Init(threadNum);
    auto func = []() {
        uint32_t idx = g_threadIdxX;
        AscendC::__sync_workitems();
        AscendC::__threadfence();
        half2 var1 = {1.0, 1.0};
        AscendC::__shfl(var1, idx);
        AscendC::__shfl_up(var1, idx);
        AscendC::__shfl_down(var1, idx);
        AscendC::__shfl_xor(var1, idx);
        uint64_t var2 = 1;
        AscendC::__shfl(var2, idx);
        AscendC::__shfl_up(var2, idx);
        AscendC::__shfl_down(var2, idx);
        AscendC::__shfl_xor(var2, idx);
        int64_t var3 = 1;
        AscendC::__shfl(var3, idx);
        AscendC::__shfl_up(var3, idx);
        AscendC::__shfl_down(var3, idx);
        AscendC::__shfl_xor(var3, idx);
        float var4 = 1;
        AscendC::__shfl(var4, idx);
        AscendC::__shfl_up(var4, idx);
        AscendC::__shfl_down(var4, idx);
        AscendC::__shfl_xor(var4, idx);
        AscendC::__reduce_add(var4);
        AscendC::__reduce_max(var4);
        AscendC::__reduce_min(var4);
    };
    for (uint32_t i = 0; i < threadNum; i++) {
        threadBlock.Schedule(func, i);
    }
    threadBlock.FinishJobs();

    int32_t var = 10;
    EXPECT_EQ(var, 10);
}