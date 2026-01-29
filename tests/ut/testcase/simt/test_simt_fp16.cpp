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

class SimtFp16Testsuite : public testing::Test {
protected:
    void SetUp() {}
    void TearDown() {}
};

TEST_F(SimtFp16Testsuite, Fp16Test)
{
    half src = 0.0;
    bool dst_b = AscendC::__isnan(src);
    EXPECT_EQ(dst_b, false);

    src = 0.0;
    dst_b = AscendC::__isinf(src);
    EXPECT_EQ(dst_b, false);

    src = 2.0;
    half src1 = 1.0;
    half src2 = 2.0;
    half dst_h = AscendC::__fma(src, src1, src2);
    EXPECT_EQ(dst_h, (half)4.0f);

    src = 0.0;
    dst_h = AscendC::__expf(src);
    EXPECT_EQ(dst_h, (half)1.0f);

    src = 1.0;
    dst_h = AscendC::__logf(src);
    EXPECT_EQ(dst_h, (half)0.0f);

    src = 1.0;
    dst_h = AscendC::__sqrtf(src);
    EXPECT_EQ(dst_h, (half)1.0f);

    src = 1.2;
    dst_h = AscendC::__floorf(src);
    EXPECT_EQ(dst_h, (half)1.0f);

    src = 1.2;
    dst_h = AscendC::__rintf(src);
    EXPECT_EQ(dst_h, (half)1.0f);

    src = 1.2;
    dst_h = AscendC::__ceilf(src);
    EXPECT_EQ(dst_h, (half)2.0f);

    half add0 = 1.0;
    AscendC::atomicAdd(&add0, 1.0);
    EXPECT_EQ(add0, (half)2.0f);

    half2 add1 = {0.0, 0.0};
    half2 val1 = {1.0, 1.0};
    AscendC::atomicAdd(&add1, val1);
    EXPECT_EQ(add1.x, (half)1.0f);

    half2 sub1 = {1.0, 1.0};
    val1 = {1.0, 1.0};
    AscendC::atomicSub(&sub1, val1);
    EXPECT_EQ(sub1.x, (half)0.0f);

    half2 exch1 = {0.0, 0.0};
    val1 = {1.0, 1.0};
    AscendC::atomicExch(&exch1, val1);
    EXPECT_EQ(exch1.x, (half)1.0f);

    half max0 = 1.0;
    AscendC::atomicMax(&max0, 2.0);
    EXPECT_EQ(max0, (half)2.0f);

    half2 max1 = {0.0, 0.0};
    val1 = {1.0, 1.0};
    AscendC::atomicMax(&max1, val1);
    EXPECT_EQ(max1.x, (half)1.0f);

    half min0 = 1.0;
    AscendC::atomicMin(&min0, 2.0);
    EXPECT_EQ(min0, (half)1.0f);

    half2 min1 = {0.0, 0.0};
    val1 = {1.0, 1.0};
    AscendC::atomicMin(&min1, val1);
    EXPECT_EQ(min1.x, (half)0.0f);

    half2 cas1 = {1.0, 1.0};
    val1 = {1.0, 1.0};
    half2 val2 = {2.0, 2.0};
    AscendC::atomicCAS(&cas1, val1, val2);
    EXPECT_EQ(cas1.x, (half)2.0f);
}