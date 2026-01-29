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

class SimtMathTestsuite : public testing::Test {
protected:
    void SetUp() {}
    void TearDown() {}
};

TEST_F(SimtMathTestsuite, MathTest)
{
    float src = 0.0f;
    float dst_f = AscendC::__expf(src);
    EXPECT_EQ(dst_f, 1.0f);

    src = 1.0f;
    dst_f = AscendC::__logf(src);
    EXPECT_EQ(dst_f, 0.0f);

    src = 1.0f;
    dst_f = AscendC::__sqrtf(src);
    EXPECT_EQ(dst_f, 1.0f);

    src = 1.0f;
    bool dst_b = AscendC::__isnan(src);
    EXPECT_EQ(dst_b, false);

    src = 1.0f;
    dst_b = AscendC::__isinf(src);
    EXPECT_EQ(dst_b, false);

    src = 1.0f;
    dst_b = AscendC::__isfinite(src);
    EXPECT_EQ(dst_b, true);

    src = 1.0f;
    dst_f = AscendC::__powf(src, 2.0f);
    EXPECT_EQ(dst_f, 1.0f);

    src = 1.0f;
    dst_f = AscendC::__fmaxf(src, 2.0f);
    EXPECT_EQ(dst_f, 2.0f);

    src = 1.0f;
    dst_f = AscendC::__fminf(src, 2.0f);
    EXPECT_EQ(dst_f, 1.0f);

    src = 1.2f;
    dst_f = AscendC::__roundf(src);
    EXPECT_EQ(dst_f, 1.0f);

    src = 1.2f;
    dst_f = AscendC::__rintf(src);
    EXPECT_EQ(dst_f, 1.0f);

    src = 1.2f;
    dst_f = AscendC::__floorf(src);
    EXPECT_EQ(dst_f, 1.0f);

    src = 1.2f;
    dst_f = AscendC::__ceilf(src);
    EXPECT_EQ(dst_f, 2.0f);

    src = 1.0f;
    dst_f = AscendC::__fma(src, 2.0f, 2.0f);
    EXPECT_EQ(dst_f, 4.0f);
}