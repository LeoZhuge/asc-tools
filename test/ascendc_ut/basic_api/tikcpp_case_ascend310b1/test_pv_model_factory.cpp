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
#include "kernel_operator.h"
#include "model/model_factory.h"
#include "mockcpp/mockcpp.hpp"

using namespace std;
using namespace AscendC;

class TestPvFactory : public testing::Test {
protected:
    static void SetUpTestCase() {}
    static void TearDownTestCase() {}
    virtual void SetUp() {}
    virtual void TearDown() { GlobalMockObject::verify(); }
};

TEST_F(TestPvFactory, TestParamSetGet)
{
    ModelFactory& modelFactory = ModelFactory::Instance();
    modelFactory.SetSprPadding(1);
    uint64_t res = modelFactory.GetSprPadding();
    EXPECT_EQ(res, 1);
    modelFactory.SetSprFMatrix(1);
    res = modelFactory.GetSprFMatrix();
    EXPECT_EQ(res, 1);
    modelFactory.SetSprFMatrixB(1);
    res = modelFactory.GetSprFMatrixB();
    EXPECT_EQ(res, 1);
    modelFactory.SetSprDeqScale(1);
    res = modelFactory.GetSprDeqScale();
    EXPECT_EQ(res, 1);
    modelFactory.SetSprQuantPre(1);
    res = modelFactory.GetSprQuantPre();
    EXPECT_EQ(res, 1);
    modelFactory.SetSprFpc(1);
    res = modelFactory.GetSprFpc();
    EXPECT_EQ(res, 1);
    modelFactory.SetSprNdPara(1);
    res = modelFactory.GetSprNdPara();
    EXPECT_EQ(res, 1);
    modelFactory.SetLreluAlpha(1);
    res = modelFactory.GetLreluAlpha();
    EXPECT_EQ(res, 1);
    modelFactory.SetMaskLow(0xffffffff);
    res = modelFactory.GetMaskLow();
    EXPECT_EQ(res, 0xffffffff);
    modelFactory.SetMaskHigh(0xffffffff);
    res = modelFactory.GetMaskHigh();
    EXPECT_EQ(res, 0xffffffff);
    modelFactory.SetCmpMaskLow(0xffffffff);
    res = modelFactory.GetCmpMaskLow();
    EXPECT_EQ(res, 0xffffffff);
    modelFactory.SetCmpMaskHigh(0xffffffff);
    res = modelFactory.GetCmpMaskHigh();
    EXPECT_EQ(res, 0xffffffff);

    uint64_t dataExp = 0x11110000;
    uint64_t* address = 0;
    int16_t offset = 0;
    int64_t prefetchLen = 0;
    set_data_exp_0(dataExp);
    set_data_exp_1(dataExp);
    set_data_exp_2(dataExp);
    set_data_exp_3(dataExp);
    dc_preload(address, offset);
    preload(address, prefetchLen);
    modelFactory.SetL3dRpt(dataExp);

    EXPECT_EQ(get_icache_prl_st(), 0);
    EXPECT_EQ(modelFactory.GetDataExp0(), dataExp);
    EXPECT_EQ(modelFactory.GetDataExp1(), dataExp);
    EXPECT_EQ(modelFactory.GetDataExp2(), dataExp);
    EXPECT_EQ(modelFactory.GetDataExp3(), dataExp);
    EXPECT_EQ(modelFactory.GetL3dRpt(), dataExp);
}

TEST_F(TestPvFactory, TestParamVecSetGet)
{
    ModelFactory& modelFactory = ModelFactory::Instance();
    const uint32_t index = 1;
    const uint32_t length = 8;
    uint64_t array[length] = {0};
    uint64_t array1[length];
    modelFactory.SetVARegGmAddr(index, array);
    modelFactory.GetVARegGmAddr(index, array1);
    modelFactory.SetVARegUbAddr(index, array);
    modelFactory.GetVARegUbAddr(index, array1);
    modelFactory.SetGatherSrcTensor(0, 1);
    uint32_t res = modelFactory.GetGatherSrcAddr();
    EXPECT_EQ(res, 0);
    res = modelFactory.GetGatherSrcLength();
    EXPECT_EQ(res, 1);
}

TEST_F(TestPvFactory, TestGetMaskLen)
{
    ModelFactory& modelFactory = ModelFactory::Instance();
    modelFactory.SetMaskLow(0xffffffffffffffff);
    modelFactory.SetMaskHigh(0);
    uint16_t res = modelFactory.GetMaskLen();
    EXPECT_EQ(res, 64);
    modelFactory.SetMaskHigh(0xffffffffffffffff);
    res = modelFactory.GetMaskLen();
    EXPECT_EQ(res, 128);
}

TEST_F(TestPvFactory, TestMaskMode)
{
    ModelFactory& modelFactory = ModelFactory::Instance();
    modelFactory.SetOverflowMode();
    modelFactory.SetCounterMaskMode();
    uint64_t res = modelFactory.GetMaskMode();
    EXPECT_EQ(res, 1);
    modelFactory.SetNormMaskMode();
    res = modelFactory.GetMaskMode();
    EXPECT_EQ(res, 0);
}

TEST_F(TestPvFactory, TestSetGPRRegistersFail)
{
    ModelFactory &modelFactory = ModelFactory::Instance();
    MOCKER(pv_reg_write, bool (*)(uint32_t, uint32_t, svOpenArrayHandle, uint32_t, uint32_t))
        .stubs()
        .will(returnValue(false));

    auto res = modelFactory.SetGPRRegisters({{0, 0}, {0, 0}, {0, 0}});

    EXPECT_NE(res, 0);
}

TEST_F(TestPvFactory, TestGetAndSetArchiRegisterFail)
{
    ModelFactory &modelFactory = ModelFactory::Instance();
    MOCKER(&ModelFactory::GetArchiRegister).stubs().will(returnValue(-1));
    MOCKER(&ModelFactory::SetArchiRegister).stubs().will(returnValue(-1));

    auto res0 = modelFactory.GetArchiRegisters(RecRegType::UNDEF, {{0, nullptr}});
    auto res1 = modelFactory.SetArchiRegisters(RecRegType::UNDEF, {{0, nullptr}});

    EXPECT_NE(res0, 0);
    EXPECT_NE(res1, 0);
}

TEST_F(TestPvFactory, TestRunFail)
{
    ModelFactory &modelFactory = ModelFactory::Instance();

    MOCKER(pv_mem_write, bool (*)(uint32_t, uint64_t, uint64_t, svOpenArrayHandle, uint32_t, uint32_t))
        .stubs()
        .will(returnValue(true));
    MOCKER(pv_step, uint32_t(*)(uint32_t, uint32_t, uint32_t)).stubs().will(returnValue(1));

    auto res0 = modelFactory.Run(0);
    auto res1 = modelFactory.Run({0}, 0);

    EXPECT_NE(res0, 0);
    EXPECT_NE(res1, 0);
}