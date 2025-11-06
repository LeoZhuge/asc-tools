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
#include "common.h"
using namespace std;
using namespace AscendC;

class TestK3Pvwrap : public testing::Test {
protected:
    static void SetUpTestCase()
    {
        std::cout << "TestK3Pvwrap SetUpTestCase" << std::endl;
    }
    static void TearDownTestCase()
    {
        std::cout << "TestK3Pvwrap TearDownTestCase" << std::endl;
    }
    virtual void SetUp() {}
    virtual void TearDown() {}
};

TEST_F(TestK3Pvwrap, CaseGetSetData)
{
    ModelFactory& mod = ModelFactory::Instance();
    uint64_t data = 1;
    mod.SetSprPadding(data);
    EXPECT_EQ(data, mod.GetSprPadding());

    set_fmatrix(data);
    EXPECT_EQ(data, mod.GetSprFMatrix());

    set_fmatrix_b(data);
    EXPECT_EQ(data, mod.GetSprFMatrixB());

    mod.SetSprDeqScale(data);
    EXPECT_EQ(data, mod.GetSprDeqScale());

    mod.SetSprDeqScale(data);
    EXPECT_EQ(data, mod.GetSprDeqScale());

    mod.SetMaskLow(data);
    EXPECT_EQ(data, mod.GetMaskLow());

    mod.SetMaskHigh(data);
    EXPECT_EQ(data, mod.GetMaskHigh());

    mod.SetCmpMaskHigh(data);
    EXPECT_EQ(data, mod.GetCmpMaskHigh());

    mod.SetCmpMaskLow(data);
    EXPECT_EQ(data, mod.GetCmpMaskLow());

    uint64_t array[8] = {0};
    mod.SetVARegGmAddr(0, array);
    uint64_t array1[8];
    mod.GetVARegGmAddr(0, array1);
    EXPECT_EQ(0, array1[0]);

    mod.SetVARegUbAddr(0, array);
    mod.GetVARegUbAddr(0, array1);
    EXPECT_EQ(0, array1[0]);

    mod.SetGatherSrcTensor(0, 0);
    EXPECT_EQ(0, mod.GetGatherSrcAddr());
    EXPECT_EQ(0, mod.GetGatherSrcLength());

    uint64_t dataExp = 0x11110000;
    uint64_t* address = 0;
    int16_t offset = 0;
    int64_t prefetchLen = 0;
    set_data_exp_0(dataExp);
    set_data_exp_1(dataExp);
    set_data_exp_2(dataExp);
    set_data_exp_3(dataExp);
    dc_preload(address, offset);
    dc_preload(address, int64_t(0));
    preload(address, prefetchLen);
    mod.SetL3dRpt(dataExp);

    EXPECT_EQ(get_icache_prl_st(), 0);
    EXPECT_EQ(mod.GetDataExp0(), dataExp);
    EXPECT_EQ(mod.GetDataExp1(), dataExp);
    EXPECT_EQ(mod.GetDataExp2(), dataExp);
    EXPECT_EQ(mod.GetDataExp3(), dataExp);
    EXPECT_EQ(mod.GetL3dRpt(), dataExp);
}


TEST_F(TestK3Pvwrap, CaseRegisterMemory)
{
    ModelFactory& mod = ModelFactory::Instance();
    mod.SetSubCoreId(static_cast<uint32_t>(1));
    GPRRegPairList gprRegPairList {
        { static_cast<uint64_t>(0), 0 },
        { static_cast<uint64_t>(1), 0 },
        { static_cast<uint64_t>(2), 0 },
    };
    int32_t ret = mod.SetGPRRegisters(gprRegPairList);
    EXPECT_EQ(ret, 0);

    SPRRegPairList sprRegPairList {
        { "MASK0", 0 },
        { "MASK1", 0 },
    };
    ret = mod.SetSPRRegisters(sprRegPairList);
    EXPECT_EQ(ret, 0);

    uint64_t data = 0;
    bool tmp = mod.SetInput(0, PVMemScope::UB, (void*)(&data), 0);
    EXPECT_EQ(tmp, true);
    tmp = mod.GetOutput(0, PVMemScope::UB, (void*)(&data), 0);
    EXPECT_EQ(tmp, true);

    (void)mod.GetMaskLen();
    (void)mod.GetVectorExtent(1, 1, 8, 32);
    uint32_t instr = 0;
    ret = mod.Run(instr);
    EXPECT_EQ(ret, 0);
}