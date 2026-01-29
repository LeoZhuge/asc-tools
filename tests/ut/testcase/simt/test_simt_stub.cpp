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
#include "simt_stub.h"

class SimtStubTestsuite : public testing::Test {
protected:
    void SetUp() {}
    void TearDown() {}
};

TEST_F(SimtStubTestsuite, StubTest)
{
    half src_f16 = 1.0;
    bfloat16_t src_bf16 = 1.0;
    float src_f32 = 1.0f;
    int32_t src_s32 = 1;
    uint32_t src_u32 = 1;
    int64_t src_s64 = 1;
    uint64_t src_u64 = 1;

    int32_t dst_s32 = 1;
    float dst_f32 = 1.0f;
    half dst_f16 = 1.0;
    bfloat16_t dst_bf16 = 1.0;
    uint32_t dst_u32 = 1;
    int64_t dst_s64 = 1;
    uint64_t dst_u64 = 1;


    dst_f32 = __cvt_float<ROUND::R, RoundingSaturation::RS_DISABLE_VALUE>(src_f16);
    EXPECT_EQ(dst_f32, 1.0f);
    dst_f32 = __cvt_float<ROUND::R, RoundingSaturation::RS_DISABLE_VALUE>(src_bf16);
    EXPECT_EQ(dst_f32, 1.0f);
    dst_f16 = __cvt_float<ROUND::R, RoundingSaturation::RS_DISABLE_VALUE>(src_f32);
    EXPECT_EQ(dst_f16, (half)1.0f);
    dst_bf16 = __cvt_bfloat16_t<ROUND::R, RoundingSaturation::RS_DISABLE_VALUE>(src_f32);
    EXPECT_EQ(dst_bf16, 1);

    dst_s32 = bisheng::cce::simt::__cvt_int32_t<ROUND::R, RoundingSaturation::RS_DISABLE_VALUE>(src_f32);
    dst_s32 = bisheng::cce::simt::__cvt_int32_t<ROUND::Z, RoundingSaturation::RS_DISABLE_VALUE>(src_f32);
    dst_s32 = bisheng::cce::simt::__cvt_int32_t<ROUND::F, RoundingSaturation::RS_DISABLE_VALUE>(src_f32);
    dst_s32 = bisheng::cce::simt::__cvt_int32_t<ROUND::C, RoundingSaturation::RS_DISABLE_VALUE>(src_f32);

    dst_s32 = bisheng::cce::simt::__cvt_int32_t<ROUND::R, RoundingSaturation::RS_DISABLE_VALUE>(src_f16);
    dst_s32 = bisheng::cce::simt::__cvt_int32_t<ROUND::Z, RoundingSaturation::RS_DISABLE_VALUE>(src_f16);
    dst_s32 = bisheng::cce::simt::__cvt_int32_t<ROUND::F, RoundingSaturation::RS_DISABLE_VALUE>(src_f16);
    dst_s32 = bisheng::cce::simt::__cvt_int32_t<ROUND::C, RoundingSaturation::RS_DISABLE_VALUE>(src_f16);

    dst_s32 = bisheng::cce::simt::__cvt_int32_t<ROUND::R, RoundingSaturation::RS_DISABLE_VALUE>(src_bf16);
    dst_s32 = bisheng::cce::simt::__cvt_int32_t<ROUND::Z, RoundingSaturation::RS_DISABLE_VALUE>(src_bf16);
    dst_s32 = bisheng::cce::simt::__cvt_int32_t<ROUND::F, RoundingSaturation::RS_DISABLE_VALUE>(src_bf16);
    dst_s32 = bisheng::cce::simt::__cvt_int32_t<ROUND::C, RoundingSaturation::RS_DISABLE_VALUE>(src_bf16);

    dst_u32 = bisheng::cce::simt::__cvt_uint32_t<ROUND::R, RoundingSaturation::RS_DISABLE_VALUE>(src_f32);
    dst_u32 = bisheng::cce::simt::__cvt_uint32_t<ROUND::Z, RoundingSaturation::RS_DISABLE_VALUE>(src_f32);
    dst_u32 = bisheng::cce::simt::__cvt_uint32_t<ROUND::F, RoundingSaturation::RS_DISABLE_VALUE>(src_f32);
    dst_u32 = bisheng::cce::simt::__cvt_uint32_t<ROUND::C, RoundingSaturation::RS_DISABLE_VALUE>(src_f32);
    dst_u32 = bisheng::cce::simt::__cvt_uint32_t<ROUND::A, RoundingSaturation::RS_DISABLE_VALUE>(src_f32);

    dst_u32 = bisheng::cce::simt::__cvt_uint32_t<ROUND::R, RoundingSaturation::RS_DISABLE_VALUE>(src_f16);
    dst_u32 = bisheng::cce::simt::__cvt_uint32_t<ROUND::Z, RoundingSaturation::RS_DISABLE_VALUE>(src_f16);
    dst_u32 = bisheng::cce::simt::__cvt_uint32_t<ROUND::F, RoundingSaturation::RS_DISABLE_VALUE>(src_f16);
    dst_u32 = bisheng::cce::simt::__cvt_uint32_t<ROUND::C, RoundingSaturation::RS_DISABLE_VALUE>(src_f16);

    dst_u32 = bisheng::cce::simt::__cvt_uint32_t<ROUND::R, RoundingSaturation::RS_DISABLE_VALUE>(src_bf16);
    dst_u32 = bisheng::cce::simt::__cvt_uint32_t<ROUND::Z, RoundingSaturation::RS_DISABLE_VALUE>(src_bf16);
    dst_u32 = bisheng::cce::simt::__cvt_uint32_t<ROUND::F, RoundingSaturation::RS_DISABLE_VALUE>(src_bf16);
    dst_u32 = bisheng::cce::simt::__cvt_uint32_t<ROUND::C, RoundingSaturation::RS_DISABLE_VALUE>(src_bf16);
    dst_u32 = bisheng::cce::simt::__cvt_uint32_t<ROUND::A, RoundingSaturation::RS_DISABLE_VALUE>(src_bf16);

    dst_s64 = bisheng::cce::simt::__cvt_int64_t<ROUND::R, RoundingSaturation::RS_DISABLE_VALUE>(src_f32);
    dst_s64 = bisheng::cce::simt::__cvt_int64_t<ROUND::Z, RoundingSaturation::RS_DISABLE_VALUE>(src_f32);
    dst_s64 = bisheng::cce::simt::__cvt_int64_t<ROUND::F, RoundingSaturation::RS_DISABLE_VALUE>(src_f32);
    dst_s64 = bisheng::cce::simt::__cvt_int64_t<ROUND::C, RoundingSaturation::RS_DISABLE_VALUE>(src_f32);
    dst_s64 = bisheng::cce::simt::__cvt_int64_t<ROUND::A, RoundingSaturation::RS_DISABLE_VALUE>(src_f32);

    dst_u64 = bisheng::cce::simt::__cvt_int64_t<ROUND::R, RoundingSaturation::RS_DISABLE_VALUE>(src_f32);
    dst_u64 = bisheng::cce::simt::__cvt_int64_t<ROUND::Z, RoundingSaturation::RS_DISABLE_VALUE>(src_f32);
    dst_u64 = bisheng::cce::simt::__cvt_int64_t<ROUND::F, RoundingSaturation::RS_DISABLE_VALUE>(src_f32);
    dst_u64 = bisheng::cce::simt::__cvt_int64_t<ROUND::C, RoundingSaturation::RS_DISABLE_VALUE>(src_f32);
    dst_u64 = bisheng::cce::simt::__cvt_int64_t<ROUND::A, RoundingSaturation::RS_DISABLE_VALUE>(src_f32);

    dst_f16 = bisheng::cce::simt::__cvt_half<ROUND::R, RoundingSaturation::RS_DISABLE_VALUE>(src_s32);
    dst_f16 = bisheng::cce::simt::__cvt_half<ROUND::Z, RoundingSaturation::RS_DISABLE_VALUE>(src_s32);
    dst_f16 = bisheng::cce::simt::__cvt_half<ROUND::F, RoundingSaturation::RS_DISABLE_VALUE>(src_s32);
    dst_f16 = bisheng::cce::simt::__cvt_half<ROUND::C, RoundingSaturation::RS_DISABLE_VALUE>(src_s32);
    dst_f16 = bisheng::cce::simt::__cvt_half<ROUND::A, RoundingSaturation::RS_DISABLE_VALUE>(src_s32);

    dst_f16 = bisheng::cce::simt::__cvt_half<ROUND::R, RoundingSaturation::RS_DISABLE_VALUE>(src_u32);
    dst_f16 = bisheng::cce::simt::__cvt_half<ROUND::Z, RoundingSaturation::RS_DISABLE_VALUE>(src_u32);
    dst_f16 = bisheng::cce::simt::__cvt_half<ROUND::F, RoundingSaturation::RS_DISABLE_VALUE>(src_u32);
    dst_f16 = bisheng::cce::simt::__cvt_half<ROUND::C, RoundingSaturation::RS_DISABLE_VALUE>(src_u32);
    dst_f16 = bisheng::cce::simt::__cvt_half<ROUND::A, RoundingSaturation::RS_DISABLE_VALUE>(src_u32);

    dst_f32 = bisheng::cce::simt::__cvt_float<ROUND::R, RoundingSaturation::RS_DISABLE_VALUE>(src_s32);
    dst_f32 = bisheng::cce::simt::__cvt_float<ROUND::Z, RoundingSaturation::RS_DISABLE_VALUE>(src_s32);
    dst_f32 = bisheng::cce::simt::__cvt_float<ROUND::F, RoundingSaturation::RS_DISABLE_VALUE>(src_s32);
    dst_f32 = bisheng::cce::simt::__cvt_float<ROUND::C, RoundingSaturation::RS_DISABLE_VALUE>(src_s32);
    dst_f32 = bisheng::cce::simt::__cvt_float<ROUND::A, RoundingSaturation::RS_DISABLE_VALUE>(src_s32);

    dst_f32 = bisheng::cce::simt::__cvt_float<ROUND::R, RoundingSaturation::RS_DISABLE_VALUE>(src_u32);
    dst_f32 = bisheng::cce::simt::__cvt_float<ROUND::Z, RoundingSaturation::RS_DISABLE_VALUE>(src_u32);
    dst_f32 = bisheng::cce::simt::__cvt_float<ROUND::F, RoundingSaturation::RS_DISABLE_VALUE>(src_u32);
    dst_f32 = bisheng::cce::simt::__cvt_float<ROUND::C, RoundingSaturation::RS_DISABLE_VALUE>(src_u32);
    dst_f32 = bisheng::cce::simt::__cvt_float<ROUND::A, RoundingSaturation::RS_DISABLE_VALUE>(src_u32);

    dst_f32 = bisheng::cce::simt::__cvt_float<ROUND::R, RoundingSaturation::RS_DISABLE_VALUE>(src_s64);
    dst_f32 = bisheng::cce::simt::__cvt_float<ROUND::Z, RoundingSaturation::RS_DISABLE_VALUE>(src_s64);
    dst_f32 = bisheng::cce::simt::__cvt_float<ROUND::F, RoundingSaturation::RS_DISABLE_VALUE>(src_s64);
    dst_f32 = bisheng::cce::simt::__cvt_float<ROUND::C, RoundingSaturation::RS_DISABLE_VALUE>(src_s64);
    dst_f32 = bisheng::cce::simt::__cvt_float<ROUND::A, RoundingSaturation::RS_DISABLE_VALUE>(src_s64);

    dst_f32 = bisheng::cce::simt::__cvt_float<ROUND::R, RoundingSaturation::RS_DISABLE_VALUE>(src_u64);
    dst_f32 = bisheng::cce::simt::__cvt_float<ROUND::Z, RoundingSaturation::RS_DISABLE_VALUE>(src_u64);
    dst_f32 = bisheng::cce::simt::__cvt_float<ROUND::F, RoundingSaturation::RS_DISABLE_VALUE>(src_u64);
    dst_f32 = bisheng::cce::simt::__cvt_float<ROUND::C, RoundingSaturation::RS_DISABLE_VALUE>(src_u64);
    dst_f32 = bisheng::cce::simt::__cvt_float<ROUND::A, RoundingSaturation::RS_DISABLE_VALUE>(src_u64);

    dst_bf16 = bisheng::cce::simt::__cvt_bfloat16_t<ROUND::R, RoundingSaturation::RS_DISABLE_VALUE>(src_s32);
    dst_bf16 = bisheng::cce::simt::__cvt_bfloat16_t<ROUND::Z, RoundingSaturation::RS_DISABLE_VALUE>(src_s32);
    dst_bf16 = bisheng::cce::simt::__cvt_bfloat16_t<ROUND::F, RoundingSaturation::RS_DISABLE_VALUE>(src_s32);
    dst_bf16 = bisheng::cce::simt::__cvt_bfloat16_t<ROUND::C, RoundingSaturation::RS_DISABLE_VALUE>(src_s32);
    dst_bf16 = bisheng::cce::simt::__cvt_bfloat16_t<ROUND::A, RoundingSaturation::RS_DISABLE_VALUE>(src_s32);

    dst_bf16 = bisheng::cce::simt::__cvt_bfloat16_t<ROUND::R, RoundingSaturation::RS_DISABLE_VALUE>(src_u32);
    dst_bf16 = bisheng::cce::simt::__cvt_bfloat16_t<ROUND::Z, RoundingSaturation::RS_DISABLE_VALUE>(src_u32);
    dst_bf16 = bisheng::cce::simt::__cvt_bfloat16_t<ROUND::F, RoundingSaturation::RS_DISABLE_VALUE>(src_u32);
    dst_bf16 = bisheng::cce::simt::__cvt_bfloat16_t<ROUND::C, RoundingSaturation::RS_DISABLE_VALUE>(src_u32);
    dst_bf16 = bisheng::cce::simt::__cvt_bfloat16_t<ROUND::A, RoundingSaturation::RS_DISABLE_VALUE>(src_u32);

    dst_f16 = bisheng::cce::simt::__cvt_half<ROUND::R, RoundingSaturation::RS_DISABLE_VALUE>(src_f16);
    dst_f16 = bisheng::cce::simt::__cvt_half<ROUND::Z, RoundingSaturation::RS_DISABLE_VALUE>(src_f16);
    dst_f16 = bisheng::cce::simt::__cvt_half<ROUND::F, RoundingSaturation::RS_DISABLE_VALUE>(src_f16);
    dst_f16 = bisheng::cce::simt::__cvt_half<ROUND::C, RoundingSaturation::RS_DISABLE_VALUE>(src_f16);
    dst_f16 = bisheng::cce::simt::__cvt_half<ROUND::A, RoundingSaturation::RS_DISABLE_VALUE>(src_f16);

    dst_f16 = bisheng::cce::simt::__cvt_half<ROUND::R, RoundingSaturation::RS_DISABLE_VALUE>(src_bf16);
    dst_f16 = bisheng::cce::simt::__cvt_half<ROUND::Z, RoundingSaturation::RS_DISABLE_VALUE>(src_bf16);
    dst_f16 = bisheng::cce::simt::__cvt_half<ROUND::F, RoundingSaturation::RS_DISABLE_VALUE>(src_bf16);
    dst_f16 = bisheng::cce::simt::__cvt_half<ROUND::C, RoundingSaturation::RS_DISABLE_VALUE>(src_bf16);
    dst_f16 = bisheng::cce::simt::__cvt_half<ROUND::A, RoundingSaturation::RS_DISABLE_VALUE>(src_bf16);

    dst_bf16 = bisheng::cce::simt::__cvt_bfloat16_t<ROUND::R, RoundingSaturation::RS_DISABLE_VALUE>(src_bf16);
    dst_bf16 = bisheng::cce::simt::__cvt_bfloat16_t<ROUND::Z, RoundingSaturation::RS_DISABLE_VALUE>(src_bf16);
    dst_bf16 = bisheng::cce::simt::__cvt_bfloat16_t<ROUND::F, RoundingSaturation::RS_DISABLE_VALUE>(src_bf16);
    dst_bf16 = bisheng::cce::simt::__cvt_bfloat16_t<ROUND::C, RoundingSaturation::RS_DISABLE_VALUE>(src_bf16);
    dst_bf16 = bisheng::cce::simt::__cvt_bfloat16_t<ROUND::A, RoundingSaturation::RS_DISABLE_VALUE>(src_bf16);

    dst_bf16 = bisheng::cce::simt::__cvt_bfloat16_t<ROUND::R, RoundingSaturation::RS_DISABLE_VALUE>(src_f16);
    dst_bf16 = bisheng::cce::simt::__cvt_bfloat16_t<ROUND::Z, RoundingSaturation::RS_DISABLE_VALUE>(src_f16);
    dst_bf16 = bisheng::cce::simt::__cvt_bfloat16_t<ROUND::F, RoundingSaturation::RS_DISABLE_VALUE>(src_f16);
    dst_bf16 = bisheng::cce::simt::__cvt_bfloat16_t<ROUND::C, RoundingSaturation::RS_DISABLE_VALUE>(src_f16);
    dst_bf16 = bisheng::cce::simt::__cvt_bfloat16_t<ROUND::A, RoundingSaturation::RS_DISABLE_VALUE>(src_f16);

    dst_bf16 = bisheng::cce::simt::__cvt_bfloat16_t<ROUND::R, RoundingSaturation::RS_DISABLE_VALUE>(src_f32);
    dst_bf16 = bisheng::cce::simt::__cvt_bfloat16_t<ROUND::Z, RoundingSaturation::RS_DISABLE_VALUE>(src_f32);
    dst_bf16 = bisheng::cce::simt::__cvt_bfloat16_t<ROUND::F, RoundingSaturation::RS_DISABLE_VALUE>(src_f32);
    dst_bf16 = bisheng::cce::simt::__cvt_bfloat16_t<ROUND::C, RoundingSaturation::RS_DISABLE_VALUE>(src_f32);
    dst_bf16 = bisheng::cce::simt::__cvt_bfloat16_t<ROUND::A, RoundingSaturation::RS_DISABLE_VALUE>(src_f32);

    dst_f32 = bisheng::cce::simt::__cvt_float<ROUND::R, RoundingSaturation::RS_DISABLE_VALUE>(src_bf16);
    dst_f32 = bisheng::cce::simt::__cvt_float<ROUND::Z, RoundingSaturation::RS_DISABLE_VALUE>(src_bf16);
    dst_f32 = bisheng::cce::simt::__cvt_float<ROUND::F, RoundingSaturation::RS_DISABLE_VALUE>(src_bf16);
    dst_f32 = bisheng::cce::simt::__cvt_float<ROUND::C, RoundingSaturation::RS_DISABLE_VALUE>(src_bf16);
    dst_f32 = bisheng::cce::simt::__cvt_float<ROUND::A, RoundingSaturation::RS_DISABLE_VALUE>(src_bf16);

    dst_f32 = bisheng::cce::simt::__cvt_float<ROUND::R, RoundingSaturation::RS_DISABLE_VALUE>(src_f16);
    dst_f32 = bisheng::cce::simt::__cvt_float<ROUND::Z, RoundingSaturation::RS_DISABLE_VALUE>(src_f16);
    dst_f32 = bisheng::cce::simt::__cvt_float<ROUND::F, RoundingSaturation::RS_DISABLE_VALUE>(src_f16);
    dst_f32 = bisheng::cce::simt::__cvt_float<ROUND::C, RoundingSaturation::RS_DISABLE_VALUE>(src_f16);
    dst_f32 = bisheng::cce::simt::__cvt_float<ROUND::A, RoundingSaturation::RS_DISABLE_VALUE>(src_f16);

    dst_f32 = bisheng::cce::simt::__cvt_float<ROUND::R, RoundingSaturation::RS_DISABLE_VALUE>(src_f32);
    dst_f32 = bisheng::cce::simt::__cvt_float<ROUND::Z, RoundingSaturation::RS_DISABLE_VALUE>(src_f32);
    dst_f32 = bisheng::cce::simt::__cvt_float<ROUND::F, RoundingSaturation::RS_DISABLE_VALUE>(src_f32);
    dst_f32 = bisheng::cce::simt::__cvt_float<ROUND::C, RoundingSaturation::RS_DISABLE_VALUE>(src_f32);
    dst_f32 = bisheng::cce::simt::__cvt_float<ROUND::A, RoundingSaturation::RS_DISABLE_VALUE>(src_f32);
}