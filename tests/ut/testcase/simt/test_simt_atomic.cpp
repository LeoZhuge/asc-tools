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

class SimtAtomicTestsuite : public testing::Test {
protected:
    void SetUp() {}
    void TearDown() {}
};

TEST_F(SimtAtomicTestsuite, AtomicOpTestCase1)
{
    float sub0 = 1.0f;
    AscendC::atomicSub(&sub0, 1.0f);
    EXPECT_EQ(sub0, 0.0f);

    uint32_t sub1 = 1;
    AscendC::atomicSub(&sub1, 1);
    EXPECT_EQ(sub1, 0);

    int32_t sub2 = 1;
    AscendC::atomicSub(&sub2, 1);
    EXPECT_EQ(sub2, 0);

    uint64_t sub3 = 1;
    AscendC::atomicSub(&sub3, 1);
    EXPECT_EQ(sub3, 0);

    int64_t sub4 = 1;
    AscendC::atomicSub(&sub4, 1);
    EXPECT_EQ(sub4, 0);

    int32_t exch0 = 1;
    AscendC::atomicExch(&exch0, 0);
    EXPECT_EQ(exch0, 0);

    uint32_t exch1 = 1;
    AscendC::atomicExch(&exch1, 0);
    EXPECT_EQ(exch1, 0);

    float exch2 = 1.0f;
    AscendC::atomicExch(&exch2, 0.0f);
    EXPECT_EQ(exch2, 0.0f);

    uint32_t inc0 = 1;
    AscendC::atomicInc(&inc0, 0);
    EXPECT_EQ(inc0, 0);

    uint64_t inc1 = 1;
    AscendC::atomicInc(&inc1, 0);
    EXPECT_EQ(inc1, 0);

    uint32_t dec0 = 1;
    AscendC::atomicDec(&dec0, 0);
    EXPECT_EQ(dec0, 0);

    uint64_t dec1 = 1;
    AscendC::atomicDec(&dec1, 0);
    EXPECT_EQ(dec1, 0);
}

TEST_F(SimtAtomicTestsuite, AtomicOpTestCase2)
{
    uint32_t cas0 = 1;
    AscendC::atomicCAS(&cas0, 1, 0);
    EXPECT_EQ(cas0, 0);

    int32_t cas1 = 1;
    AscendC::atomicCAS(&cas1, 1, 0);
    EXPECT_EQ(cas1, 0);

    float cas2 = 1.0f;
    AscendC::atomicCAS(&cas2, 1.0f, 0.0f);
    EXPECT_EQ(cas2, 0.0f);

    uint32_t and0 = 1;
    AscendC::atomicAnd(&and0, 0);
    EXPECT_EQ(and0, 0);

    int32_t and1 = 1;
    AscendC::atomicAnd(&and1, 0);
    EXPECT_EQ(and1, 0);

    uint64_t and2 = 1;
    AscendC::atomicAnd(&and2, 0);
    EXPECT_EQ(and2, 0);

    int64_t and3 = 1;
    AscendC::atomicAnd(&and3, 0);
    EXPECT_EQ(and3, 0);

    uint32_t or0 = 1;
    AscendC::atomicOr(&or0, 0);
    EXPECT_EQ(or0, 1);

    int32_t or1 = 1;
    AscendC::atomicOr(&or1, 0);
    EXPECT_EQ(or1, 1);

    uint64_t or2 = 1;
    AscendC::atomicOr(&or2, 0);
    EXPECT_EQ(or2, 1);

    int64_t or3 = 1;
    AscendC::atomicOr(&or3, 0);
    EXPECT_EQ(or3, 1);

    uint32_t xor0 = 1;
    AscendC::atomicXOr(&xor0, 0);
    EXPECT_EQ(xor0, 1);

    int32_t xor1 = 1;
    AscendC::atomicXOr(&xor1, 0);
    EXPECT_EQ(xor1, 1);

    uint64_t xor2 = 1;
    AscendC::atomicXOr(&xor2, 0);
    EXPECT_EQ(xor2, 1);

    int64_t xor3 = 1;
    AscendC::atomicXOr(&xor3, 0);
    EXPECT_EQ(xor3, 1);
}