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
#include "simt_api/kernel_simt_intf.h"
#include "kernel_operator.h"
using namespace std;
using namespace AscendC;
using namespace AscendC::Simt;
#define THREAD_DIM 128
template <typename T>
class KernelCmp {
    public:
        __aicore__ KernelCmp() {}
        __aicore__ inline void Init(GM_ADDR out, GM_ADDR src0, GM_ADDR src1, const int mode);
        __simt_callee__ inline __aicore__ void SimtCompute() const;
        __aicore__ inline void Process();
    private:
        AscendC::GlobalTensor<T> outGm;
        AscendC::GlobalTensor<T> src0Gm;
        AscendC::GlobalTensor<T> src1Gm;
        int mode;
};

template <typename T>
__aicore__ inline void KernelCmp<T>::Init(GM_ADDR out, GM_ADDR src0, GM_ADDR src1, const int mode)
{
    outGm.SetGlobalBuffer((__gm__ T*)(out));
    src0Gm.SetGlobalBuffer((__gm__ T*)(src0));
    src1Gm.SetGlobalBuffer((__gm__ T*)(src1));
    this->mode = mode;
}

template <typename T>
__simt_callee__ inline __aicore__ void KernelCmp<T>::SimtCompute() const
{
    auto dst = outGm.address_;
    auto src0 = src0Gm.address_;
    auto src1 = src1Gm.address_;
    int offset;
    for (int idx=GetThreadIdx<0>()+block_idx*GetThreadNum<0>();idx<128;idx+=block_num*GetThreadNum<0>()) {
        if (mode == 0) {
            if (idx < 64) {
                dst[idx] = IsFinite(src0[idx]);
                dst[idx+64] = IsNan(src0[idx+64]);
            }
        }
    }
}

template <typename T>
__aicore__ inline void KernelCmp<T>::Process()
{
    auto simtFunc = [=, *this]() { SimtCompute(); };
    ParallelEXE({ THREAD_DIM }, simtFunc);
}


struct CmpParams {
    int32_t mode;
};

class CmpTestsuite : public testing::Test, public testing::WithParamInterface<CmpParams> {
protected:
    void SetUp() {}
    void TearDown() {}
};


INSTANTIATE_TEST_CASE_P(CmpTestCase, CmpTestsuite,
    ::testing::Values(CmpParams {0}));

TEST_P(CmpTestsuite, CmpTestCase)
{
    auto param = GetParam();
    int32_t mode = mode = param.mode;
    int fpByteSize = 4;
    int shapeSize = 128;

    uint8_t dstGm[shapeSize * fpByteSize] = {0};
    uint8_t srcGm[shapeSize * fpByteSize] = {0};
    uint8_t src1Gm[shapeSize * fpByteSize] = {0};
    KernelCmp<float> op;
    op.Init(dstGm, srcGm, src1Gm, mode);
    op.Process();
}
