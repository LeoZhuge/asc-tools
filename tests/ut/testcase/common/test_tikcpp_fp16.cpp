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
#include <cmath>
#if defined (__NPU_ARCH__) && (__NPU_ARCH__ != 3101)
#include "kernel_fp16.h"
#include "kernel_fp4_e2m1.h"
#include "kernel_fp4_e1m2.h"

using namespace std;

class TEST_FP16 : public testing::Test {
protected:
    void SetUp() {}

    void TearDown() {}
};

TEST_F(TEST_FP16, ToFloatTest)
{
    uint16_t fpVal = 0x1234;
    half val(fpVal);
    float result = val.ToFloat();
    float golden = 4660;
    float delta = std::abs(result - golden);
    EXPECT_LT(delta, 0.00000001);
    uint16_t fpVal1 = 0x7C00;
    half val1;
    val1.val = fpVal1;
    float result1 = val1.ToFloat();
    float golden1 = 31744;
    float delta1 = std::abs(result1 - golden1);
    EXPECT_LT(delta1, 0.00000001);
}

TEST_F(TEST_FP16, ToDoubleTest)
{
    uint16_t fpVal = 0x1234;
    half val(fpVal);
    double result = val.ToDouble();
    double golden = 4660;
    double delta = std::abs(result - golden);
    EXPECT_LT(delta, 0.00000001);
}

TEST_F(TEST_FP16, ToInt8Test)
{
    uint16_t fpVal = 0x4321;
    half val(fpVal);
    int8_t result = val.ToInt8();
    int8_t golden = 127;
    int8_t delta = std::abs(result - golden);
    EXPECT_EQ(delta, 0);
}

TEST_F(TEST_FP16, ToUInt8Test)
{
    uint16_t fpVal = 0x4321;
    half val(fpVal);
    uint8_t result = val.ToUInt8();
    uint8_t golden = 255;
    int8_t delta = std::abs(result - golden);
    EXPECT_EQ(delta, 0);
}

TEST_F(TEST_FP16, ToInt16Test)
{
    uint16_t fpVal = 0x3FFF;
    half val(fpVal);
    int16_t result = val.ToInt16();
    int16_t golden = 16384;
    int16_t delta = std::abs(result - golden);
    EXPECT_EQ(delta, 0);
}

TEST_F(TEST_FP16, ToUInt16Test)
{
    uint16_t fpVal = 0x5FFF;
    half val(fpVal);
    uint16_t result = val.ToUInt16();
    uint16_t golden = 24576;
    int16_t delta = std::abs(result - golden);
    EXPECT_EQ(delta, 0);
}

TEST_F(TEST_FP16, ToInt32Test)
{
    uint16_t fpVal = 0x7FFF;
    half val(fpVal);
    int32_t result = val.ToInt32();
    int32_t golden = 32768;
    int32_t delta = std::abs(result - golden);
    EXPECT_EQ(delta, 0);
}

TEST_F(TEST_FP16, ToUInt32Test)
{
    uint16_t fpVal = 0x4321;
    half val(fpVal);
    uint32_t result = val.ToUInt32();
    uint32_t golden = 17184;
    int32_t delta = result - golden;
    EXPECT_EQ(delta, 0);
}

TEST_F(TEST_FP16, OpEQTest)
{
    double d_val = 123456789.1234;
    half val;
    val = d_val;
    int32_t result = val.ToInt32();
    int32_t golden = 65504;
    int32_t delta = std::abs(result - golden);
    EXPECT_EQ(delta, 0);
}

TEST_F(TEST_FP16, OpMulEQTest)
{
    uint16_t fpVal = 0x4321;
    half val(fpVal);
    val *= val;
    int32_t result = val.ToInt32();
    int32_t golden = 0x7FFFFFFF;
    int32_t delta = std::abs(result - golden);
    EXPECT_EQ(delta, 0);
}

TEST_F(TEST_FP16, OpMulTest)
{
    uint16_t fpVal = 0x11;
    half val(fpVal);
    half ret;
    ret = val * val;
    int32_t result = ret.ToInt32();
    int32_t golden = 289;
    int32_t delta = std::abs(result - golden);
    EXPECT_EQ(delta, 0);
}

TEST_F(TEST_FP16, OpDivTest)
{
    uint16_t fpVal1 = 0x12;
    uint16_t fpVal2 = 0x7FF;
    half val1(fpVal1);
    half val2(fpVal2);
    half ret;
    ret = val2 / val1;
    int32_t result = ret.ToInt32();
    int32_t golden = 114;
    int32_t delta = std::abs(result - golden);
    EXPECT_EQ(delta, 0);
}

TEST_F(TEST_FP16, OpDivEQTest)
{
    uint16_t fpVal1 = 0x1234;
    uint16_t fpVal2 = 0x7FFF;
    half val1(fpVal1);
    half val2(fpVal2);
    val2 /= val1;
    int32_t result = val2.ToInt32();
    int32_t golden = 7;
    int32_t delta = std::abs(result - golden);
    EXPECT_EQ(delta, 0);
}

template <typename T> bool EQMain(uint8_t* input, uint8_t* golden)
{
    T valIn = *((T*)input);
    half valHalf;
    valHalf = valIn;
    T result = T(valHalf);
    T valGolden = *((T*)golden);
    if (std::abs(float(valGolden - result)) < 0.0001) {
        return true;
    }
    return false;
}

template <typename T> struct EQInGolden {
    T input;
    T golden;
};

namespace {
EQInGolden<float> dataFloat { 13.6, 13.6016 };
EQInGolden<int8_t> dataInt8 { -12, -12 };
EQInGolden<uint8_t> dataUint8 { 14, 14 };
EQInGolden<int16_t> dataInt16 { -688, -688 };
EQInGolden<uint16_t> dataUint16 { 688, 688 };
EQInGolden<int32_t> dataInt32 { -10000, -10000 };
EQInGolden<uint32_t> dataUint32 { 10000, 10000 };
EQInGolden<double> dataDouble { 13.58, 13.5781 };
EQInGolden<uint16_t> dataUint16Val2 { 20, 20 };
EQInGolden<int16_t> dataInt16Val2 { 2176, 2176 };
EQInGolden<int32_t> dataInt32Val2 { 4000, 4000 };
EQInGolden<uint32_t> dataUint32Val2 { 2400, 2400 };
EQInGolden<float> dataFloatVal2 { -0.00001, -0.00001 };
EQInGolden<double> dataDoubleVal2 { -0.00001, -0.00001 };
} // namespace

struct EQTestParams {
    uint8_t* input;
    uint8_t* golden;
    bool (*calc_func)(uint8_t*, uint8_t*);
};

class HalfEQTestsuite : public testing::Test, public testing::WithParamInterface<EQTestParams> {
protected:
    void SetUp() {}
    void TearDown() {}
};

INSTANTIATE_TEST_CASE_P(TEST_OPEARATION_HALF_EQ, HalfEQTestsuite,
    ::testing::Values(EQTestParams { (uint8_t*)(&dataFloat.input), (uint8_t*)(&dataFloat.golden), EQMain<float> },
    EQTestParams { (uint8_t*)(&dataInt8.input), (uint8_t*)(&dataInt8.golden), EQMain<int8_t> },
    EQTestParams { (uint8_t*)(&dataUint8.input), (uint8_t*)(&dataUint8.golden), EQMain<uint8_t> },
    EQTestParams { (uint8_t*)(&dataInt16.input), (uint8_t*)(&dataInt16.golden), EQMain<int16_t> },
    EQTestParams { (uint8_t*)(&dataUint16.input), (uint8_t*)(&dataUint16.golden), EQMain<uint16_t> },
    EQTestParams { (uint8_t*)(&dataInt32.input), (uint8_t*)(&dataInt32.golden), EQMain<int32_t> },
    EQTestParams { (uint8_t*)(&dataUint32.input), (uint8_t*)(&dataUint32.golden), EQMain<uint32_t> },
    EQTestParams { (uint8_t*)(&dataDouble.input), (uint8_t*)(&dataDouble.golden), EQMain<double> },
    EQTestParams { (uint8_t*)(&dataUint16Val2.input), (uint8_t*)(&dataUint16Val2.golden), EQMain<uint16_t> },
    EQTestParams { (uint8_t*)(&dataInt16Val2.input), (uint8_t*)(&dataInt16Val2.golden), EQMain<int16_t> },
    EQTestParams { (uint8_t*)(&dataInt32Val2.input), (uint8_t*)(&dataInt32Val2.golden), EQMain<int32_t> },
    EQTestParams { (uint8_t*)(&dataUint32Val2.input), (uint8_t*)(&dataUint32Val2.golden), EQMain<uint32_t> },
    EQTestParams { (uint8_t*)(&dataFloatVal2.input), (uint8_t*)(&dataFloatVal2.golden), EQMain<float> },
    EQTestParams { (uint8_t*)(&dataDoubleVal2.input), (uint8_t*)(&dataDoubleVal2.golden), EQMain<double> }));

TEST_P(HalfEQTestsuite, HalfEQTestCase)
{
    auto param = GetParam();
    bool ret = param.calc_func(param.input, param.golden);
    EXPECT_TRUE(ret);
}

TEST_F(TEST_FP16, IsInfTest_1)
{
    uint16_t kFp16ExpMask = 0x7C00;
    half val;
    val = kFp16ExpMask;
    int32_t ret = val.IsInf();
    EXPECT_EQ(ret, 0);
}

TEST_F(TEST_FP16, IsInfTest_2)
{
    uint16_t fVal = 0x8000;
    half val;
    val = fVal;
    int32_t ret = val.IsInf();
    EXPECT_EQ(ret, 0);
}

TEST_F(TEST_FP16, IsInfTest_3)
{
    uint16_t fVal = 0xFC00;
    half val;
    val = fVal;
    int32_t ret = val.IsInf();
    EXPECT_EQ(ret, 0);
}

TEST_F(TEST_FP16, OpAddTest_1)
{
    float fpVal = 1234.5678;
    half val;
    val = fpVal;
    half val2;
    val2 = val + val;
    float result = float(val2);
    float golden = 2470;
    float delta = std::abs(result - golden);
    EXPECT_LT(delta, 0.000001);
}

TEST_F(TEST_FP16, OpAddEQTest_1)
{
    float fpVal = 1234.5678;
    half val;
    val = fpVal;
    val += val;
    float result = float(val);
    float golden = 2470;
    float delta = std::abs(result - golden);
    EXPECT_LT(delta, 0.000001);
}

TEST_F(TEST_FP16, OpEQEQTest_1)
{
    uint16_t fpVal = 20;
    half val1;
    val1 = fpVal;
    half val2;
    val2 = val1;
    bool result = (val1 == val2);
    EXPECT_TRUE(result);
}

TEST_F(TEST_FP16, OpSubTest_1)
{
    float fpVal = 1234.5678;
    half val;
    val = fpVal;
    half val2;
    val2 = val - val;
    float result = float(val2);
    float golden = 0;
    float delta = std::abs(result - golden);
    EXPECT_LT(delta, 0.000001);
}

TEST_F(TEST_FP16, OpSubEQTest_1)
{
    float fpVal = 1234.5678;
    half val;
    val = fpVal;
    val -= val;
    float result = float(val);
    float golden = 0;
    float delta = std::abs(result - golden);
    EXPECT_LT(delta, 0.000001);
}

struct Fp16NumsParams {
    uint16_t fpVal1;
    uint16_t fpVal2;
    bool isLT;
    bool isGT;
    bool isEQ;
    bool isNE;
};

class OpNEQTestSuite : public testing::Test, public testing::WithParamInterface<Fp16NumsParams> {
protected:
    void SetUp() {}
    void TearDown() {}
};

INSTANTIATE_TEST_CASE_P(FP16_BINARY_OP_TEST, OpNEQTestSuite,
    ::testing::Values(Fp16NumsParams { 0x2200, 0x2500, true, false, false, true },
    Fp16NumsParams { 0x2200, 0x2200, false, false, true, false }));

TEST_P(OpNEQTestSuite, OP_NEQ_TEST)
{
    auto param = GetParam();
    half val1;
    half val2;
    val1 = param.fpVal1;
    val2 = param.fpVal2;
    EXPECT_EQ(val1 < val2, param.isLT);
    EXPECT_EQ(val1 > val2, param.isGT);
    EXPECT_EQ(val1 != val2, param.isNE);
    EXPECT_EQ(val1 <= val2, param.isLT || param.isEQ);
    EXPECT_EQ(val1 >= val2, param.isGT || param.isEQ);
}

struct Fp16TwoNumsParams {
    float fpVal1;
    float fpVal2;
    bool isLT;
    bool isGT;
};

class Fp16BinaryOpTestSuite : public testing::Test, public testing::WithParamInterface<Fp16TwoNumsParams> {
protected:
    void SetUp() {}
    void TearDown() {}
};

INSTANTIATE_TEST_CASE_P(FP16_BINARY_OP_TEST, Fp16BinaryOpTestSuite,
    ::testing::Values(
    // two positive numbers
    Fp16TwoNumsParams { 10.0, 10.0, false, false }, Fp16TwoNumsParams { 15.0, 10.0, false, true },
    Fp16TwoNumsParams { 10.0, 15.0, true, false },
    // two negative numbers
    Fp16TwoNumsParams { -10.0, -10.0, false, false }, Fp16TwoNumsParams { -15.0, -10.0, true, false },
    Fp16TwoNumsParams { -10.0, -15.0, false, true },
    // one pos one neg number
    Fp16TwoNumsParams { -0.0, 0.0, false, false }, Fp16TwoNumsParams { 0.0, -0.0, false, false },
    Fp16TwoNumsParams { -15.0, 15.0, true, false }, Fp16TwoNumsParams { 15.0, -15.0, false, true }));

TEST_P(Fp16BinaryOpTestSuite, FP16_BINARY_CMP_OP_TEST)
{
    auto param = GetParam();
    half val1;
    half val2;
    val1 = param.fpVal1;
    val2 = param.fpVal2;
    EXPECT_EQ(val1 < val2, param.isLT);
    EXPECT_EQ(val1 > val2, param.isGT);
}

TEST_F(TEST_FP16, ReverseManTest)
{
    int32_t man = -10;
    bool negative = true;
    ReverseMan<int32_t>(negative, man);
    EXPECT_EQ(man, 10);
}

TEST_F(TEST_FP16, RightShiftTest)
{
    int32_t man = 1024;
    int16_t shift = 2;
    int32_t ret = RightShift<int32_t>(man, shift);
    EXPECT_EQ(ret, 256);
}

TEST_F(TEST_FP16, Fp4e1m2Test1)
{
    uint16_t a = 0x0080;
    bfloat16_t m = (bfloat16_t&)a;
    fp4x2_e1m2_t b(m);
    EXPECT_EQ(b.val, 0);
}

TEST_F(TEST_FP16, Fp4e1m2Test2)
{
    uint16_t a = 0x3f00;
    bfloat16_t m = (bfloat16_t&)a;
    fp4x2_e1m2_t b(m);
    EXPECT_EQ(b.val, 2);
}

TEST_F(TEST_FP16, Fp4e2m1Test1)
{
    uint16_t a = 0x0080;
    bfloat16_t m = (bfloat16_t&)a;
    fp4x2_e2m1_t b(m);
    EXPECT_EQ(b.val, 0);
}

TEST_F(TEST_FP16, Fp4e2m1Test2)
{
    uint16_t a = 0x3f00;
    bfloat16_t m = (bfloat16_t&)a;
    fp4x2_e2m1_t b(m);
    EXPECT_EQ(b.val, 1);
}
#endif