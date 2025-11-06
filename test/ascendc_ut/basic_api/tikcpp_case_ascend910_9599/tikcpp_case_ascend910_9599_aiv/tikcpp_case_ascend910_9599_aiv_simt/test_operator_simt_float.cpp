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
#include <type_traits>
#include <cmath>
#include "simt_api/kernel_simt_intf.h"
#include "kernel_operator.h"

using namespace std;
using namespace AscendC;
using namespace AscendC::Simt;

#define THREAD_DIM 128

template <typename T>
class KernelFloatCompute {
    public:
        __aicore__ KernelFloatCompute() {}
        public: __aicore__ inline void Init(GM_ADDR out, GM_ADDR src0, GM_ADDR src1, GM_ADDR src2, const int mode);

        __simt_callee__ inline __aicore__ void SimtCompute() const;
        __aicore__ inline void Process();
    private:
        AscendC::GlobalTensor<T> outGm;
        AscendC::GlobalTensor<T> src0Gm;
        AscendC::GlobalTensor<T> src1Gm;
        AscendC::GlobalTensor<T> src2Gm;
        int mode;
};

template <typename T>
__aicore__ inline void KernelFloatCompute<T>::Init(GM_ADDR out, GM_ADDR src0, GM_ADDR src1, GM_ADDR src2, const int mode)
{
    outGm.SetGlobalBuffer((__gm__ T*)(out));
    src0Gm.SetGlobalBuffer((__gm__ T*)(src0));
    src1Gm.SetGlobalBuffer((__gm__ T*)(src1));
    src2Gm.SetGlobalBuffer((__gm__ T*)(src2));
    this->mode = mode;
}

template <typename T>
__simt_callee__ inline __aicore__ void KernelFloatCompute<T>::SimtCompute() const
{
    auto dst = outGm.address_;
    auto src0 = src0Gm.address_;
    auto src1 = src1Gm.address_;
    auto src2 = src2Gm.address_;
    int quo;
    int32_t s32n;
    int64_t n;
    src0[0] = NAN;
    src1[0] = NAN;
    src0[2] = INFINITY;
    src1[3] = INFINITY;
    for(int idx=GetThreadIdx<0>()+block_idx*GetThreadNum<0>();idx < 128; idx+=block_num*GetThreadNum<0>()) {
        switch (mode) {
            case 6:
                dst[idx] = Fma(src0[idx], src1[idx], src2[idx]);
                break;
            case 7:
                dst[idx] = Abs(src0[idx]);
                break;
            case 8:
                dst[idx] = Max(src0[idx], src1[idx]);
                break;
            case 9:
                dst[idx] = Min(src0[idx], src1[idx]);
                break;
            case 10:
                dst[idx] = Fdim(src0[idx], src1[idx]);
                break;
            case 11:
                dst[idx] = Mod(src0[idx], src1[idx]);
                break;
            case 12:
                dst[idx] = Remainder(src0[idx], src1[idx]);
                break;
            case 13:
                if (idx < 64) {
                    // for coverage
                    if (idx == 0) {
                        src0[idx] = 0.449568;
                        src1[idx] = 0.000535485;
                    } else if (idx == 1) {
                        src0[idx] = -1.72376e+38;
                        src1[idx] = 2.23178e+37;
                    }
                    dst[idx] = RemQuo(src0[idx], src1[idx], &quo);
                    dst[idx+64] = quo;
                }
                break;
            case 14:
                dst[idx] = CopySign(src0[idx], src1[idx]);
                break;
            case 15:
                dst[idx] = NearbyInt(src0[idx]);
                break;
            case 16:
                dst[idx] = NextAfter(src0[idx], src1[idx]);
                break;
            case 17:
                if (idx < 64) {
                    float x = src0[idx];
                    s32n = idx%31;
                    if (idx == 1) {
                        x = 1;
                        s32n = 129;
                    } else if (idx == 2) {
                        x = 2;
                        s32n = -135;
                    }
                    dst[idx] = ScaLbn(x, s32n);
                    n = static_cast<int64_t>(s32n);
                    dst[idx+64] = ScaLbn(src0[idx+64], n);
                }
                break;
            case 18:
                dst[idx] = Fma(src0[idx], src1[idx], src2[idx]);
                break;
            default:
                break;
        }
    }
}

template <typename T>
__aicore__ inline void KernelFloatCompute<T>::Process()
{
    auto simtFunc = [=, *this]() { SimtCompute(); };
    ParallelEXE({ THREAD_DIM }, simtFunc);
}

struct FloatComputeParams {
    int32_t mode;
};

class FloatComputeTestsuite : public testing::Test, public testing::WithParamInterface<FloatComputeParams> {
protected:
    void SetUp() {}
    void TearDown() {}
};

INSTANTIATE_TEST_CASE_P(FloatComputeTestCase, FloatComputeTestsuite,
    ::testing::Values(FloatComputeParams {6},
    FloatComputeParams {7},
    FloatComputeParams {8},
    FloatComputeParams {9},
    FloatComputeParams {10},
    FloatComputeParams {11},
    FloatComputeParams {12},
    FloatComputeParams {13},
    FloatComputeParams {14},
    FloatComputeParams {15},
    FloatComputeParams {16},
    FloatComputeParams {17},
    FloatComputeParams {18}
                      ));

TEST_P(FloatComputeTestsuite, FloatComputeTestCase)
{
    auto param = GetParam();
    int32_t mode = param.mode;
    int fpByteSize = 4;
    int shapeSize = 128;

    uint8_t dstGm[shapeSize * fpByteSize] = {0};
    uint8_t src0Gm[shapeSize * fpByteSize] = {0};
    uint8_t src1Gm[shapeSize * fpByteSize] = {0};
    uint8_t src2Gm[shapeSize * fpByteSize] = {0};
    KernelFloatCompute<float> op;
    op.Init(dstGm, src0Gm, src1Gm, src2Gm, mode);
    op.Process();
}

TEST_F(FloatComputeTestsuite, FloatComputeTestCaseAbs)
{
    half x = 123.0;
    half y = -123.0;
    EXPECT_EQ(static_cast<half>(123.0), Simt::Abs(x));
    EXPECT_EQ(static_cast<half>(123.0), Simt::Abs(y));
}

TEST_F(FloatComputeTestsuite, FloatComputeTestCaseFma)
{
    half x = 1.0;
    half y = 2.0;
    half z = 3.0;
    EXPECT_EQ(static_cast<half>(5.0), Simt::Fma(x, y, z));
}
