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

class SimtBf16Testsuite : public testing::Test {
protected:
    void SetUp() {}
    void TearDown() {}
};

TEST_F(SimtBf16Testsuite, Bf16Test)
{
    bfloat16_t src = 0.0;
    bool dst_b = AscendC::__isnan(src);
    EXPECT_EQ(dst_b, false);

    src = 0.0;
    dst_b = AscendC::__isinf(src);
    EXPECT_EQ(dst_b, false);

    src = 1.0;
    bfloat16_t src1 = 2.0;
    bfloat16_t src2 = 2.0;
    bfloat16_t dst_b16 = AscendC::__fma(src, src1, src2);
    EXPECT_EQ(dst_b16, 4);

    dst_b16 = AscendC::__max(src, src1);
    EXPECT_EQ(dst_b16, 2);

    dst_b16 = AscendC::__min(src, src1);
    EXPECT_EQ(dst_b16, 1);

    src = 1.2;
    dst_b16 = AscendC::__floorf(src);
    EXPECT_EQ(dst_b16, 1);

    src = 1.2;
    dst_b16 = AscendC::__rintf(src);
    EXPECT_EQ(dst_b16, 1);

    src = 1.2;
    dst_b16 = AscendC::__ceilf(src);
    EXPECT_EQ(dst_b16, 2);

    bfloat16_t add0 = 1.0;
    AscendC::atomicAdd(&add0, 1.0);
    EXPECT_EQ(add0, 2);

    bfloat16x2_t add1 = {0.0, 0.0};
    bfloat16x2_t val1 = {1.0, 1.0};
    AscendC::atomicAdd(&add1, val1);
    EXPECT_EQ(add1.x, 1);

    bfloat16x2_t sub1 = {1.0, 1.0};
    val1 = {1.0, 1.0};
    AscendC::atomicSub(&sub1, val1);
    EXPECT_EQ(sub1.x, 0);

    bfloat16x2_t exch1 = {0.0, 0.0};
    val1 = {1.0, 1.0};
    AscendC::atomicExch(&exch1, val1);
    EXPECT_EQ(exch1.x, 1);

    bfloat16_t max0 = 1.0;
    AscendC::atomicMax(&max0, 2.0);
    EXPECT_EQ(max0, 2);

    bfloat16x2_t max1 = {0.0, 0.0};
    val1 = {1.0, 1.0};
    AscendC::atomicMax(&max1, val1);
    EXPECT_EQ(max1.x, 1);

    bfloat16_t min0 = 1.0;
    AscendC::atomicMin(&min0, 2.0);
    EXPECT_EQ(min0, 1);

    bfloat16x2_t min1 = {0.0, 0.0};
    val1 = {1.0, 1.0};
    AscendC::atomicMin(&min1, val1);
    EXPECT_EQ(min1.x, 0);

    bfloat16x2_t cas1 = {1.0, 1.0};
    val1 = {1.0, 1.0};
    bfloat16x2_t val2 = {2.0, 2.0};
    AscendC::atomicCAS(&cas1, val1, val2);
    EXPECT_EQ(cas1.x, 2);

}