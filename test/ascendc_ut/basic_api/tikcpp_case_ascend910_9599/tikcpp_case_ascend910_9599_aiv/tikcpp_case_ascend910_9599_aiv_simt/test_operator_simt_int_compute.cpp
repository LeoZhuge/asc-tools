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

template <typename T, int32_t mode>
class KernelSimtIntCompute {
    public:
        __aicore__ KernelSimtIntCompute() {}
        public: __aicore__ inline void Init(GM_ADDR out, GM_ADDR src0, GM_ADDR src1, GM_ADDR src2);

        __simt_callee__ inline __aicore__ void SimtCompute() const;
        __aicore__ inline void Process();
    private:
        AscendC::GlobalTensor<T> outGm;
        AscendC::GlobalTensor<T> src0Gm;
        AscendC::GlobalTensor<T> src1Gm;
        AscendC::GlobalTensor<T> src2Gm;
};

template <typename T, int32_t mode>
__aicore__ inline void KernelSimtIntCompute<T, mode>::Init(GM_ADDR out, GM_ADDR src0, GM_ADDR src1, GM_ADDR src2)
{
    outGm.SetGlobalBuffer((__gm__ T*)(out));
    src0Gm.SetGlobalBuffer((__gm__ T*)(src0));
    src1Gm.SetGlobalBuffer((__gm__ T*)(src1));
    src2Gm.SetGlobalBuffer((__gm__ T*)(src2));
}

template <typename T, int32_t mode>
__simt_callee__ inline __aicore__ void KernelSimtIntCompute<T, mode>::SimtCompute() const
{
    auto dst = outGm.address_;
    auto src0 = src0Gm.address_;
    auto src1 = src1Gm.address_;
    auto src2 = src2Gm.address_;
    for(int idx=GetThreadIdx<0>()+block_idx*GetThreadNum<0>();idx < 128; idx+=block_num*GetThreadNum<0>()) {
        if constexpr (mode == 1) {
            dst[idx] = Clz(src0[idx]);
        } else if constexpr (mode == 2) {
            dst[idx] = Popc(src0[idx]);
        } else if constexpr (mode == 3) {
            dst[idx] = MulHi(src0[idx], src1[idx]);
        } else if constexpr (mode == 4) {
            dst[idx] = BytePerm(src0[idx], src1[idx], src2[idx]);
        }
    }
}

template <typename T, int32_t mode>
__aicore__ inline void KernelSimtIntCompute<T, mode>::Process()
{
    auto simtFunc = [=, *this]() { SimtCompute(); };
    ParallelEXE({ THREAD_DIM }, simtFunc);
}

struct SimtIntComputeParams {
    void (*CallFunc)();
};

template<typename T, int32_t mode>
void SimtIntComputeRunCase() {
    int byteSize = 4;
    int shapeSize = 128;

    uint8_t dstGm[shapeSize * byteSize] = {0};
    uint8_t src0Gm[shapeSize * byteSize] = {0};
    uint8_t src1Gm[shapeSize * byteSize] = {0};
    uint8_t src2Gm[shapeSize * byteSize] = {0};
    KernelSimtIntCompute<T, mode> op;
    op.Init(dstGm, src0Gm, src1Gm, src2Gm);
    op.Process();
}

class SimtIntComputeTestsuite : public testing::Test, public testing::WithParamInterface<SimtIntComputeParams> {
protected:
    void SetUp() {}
    void TearDown() {}
};

INSTANTIATE_TEST_CASE_P(SimtIntComputeTestCase, SimtIntComputeTestsuite,
    ::testing::Values(
    SimtIntComputeParams {SimtIntComputeRunCase<uint32_t, 1>},
    SimtIntComputeParams {SimtIntComputeRunCase<uint32_t, 2>},
    SimtIntComputeParams {SimtIntComputeRunCase<uint32_t, 3>},
    SimtIntComputeParams {SimtIntComputeRunCase<uint32_t, 4>} // BytePerm
    ));

TEST_P(SimtIntComputeTestsuite, SimtIntComputeTestCase)
{
    auto param = GetParam();
    param.CallFunc();
}

TEST_F(SimtIntComputeTestsuite, SimtIntBrev)
{
    uint32_t x = 123;
    uint64_t y = 123;
    EXPECT_EQ(3724541952, Brev(x));
    EXPECT_EQ(15996785876420001792, Brev(y));
}

TEST_F(SimtIntComputeTestsuite, SimtIntFfs)
{
    int64_t x = 123;
    int32_t y = 3724541952;
    EXPECT_EQ(1, Ffs(x));
    EXPECT_EQ(26, Ffs(y));
}
