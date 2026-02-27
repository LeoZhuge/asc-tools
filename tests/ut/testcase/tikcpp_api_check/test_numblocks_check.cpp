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
#define private public
#define protected public
#include "stub_def.h"
#include "stub_fun.h"
#include "mockcpp/mockcpp.hpp"
#include "api_check/kernel_cpu_check.h"

using namespace std;

class TestNumBlocksForFftsCheckSuite : public testing::Test {
protected:
    void SetUp() {
        g_kernelMode = KernelMode::MIX_MODE;
    }
    void TearDown()
    {
        g_kernelMode = KernelMode::MIX_MODE;
        GlobalMockObject::verify();
    }
};

TEST_F(TestNumBlocksForFftsCheckSuite, NumBlocksForFftsCheck)
{
    EXPECT_NO_THROW(AscendC::CheckBlockdimForFfts(24));
    EXPECT_NO_THROW(AscendC::CheckNumBlocksForFfts(24));
}

TEST_F(TestNumBlocksForFftsCheckSuite, NumBlocksForFftsCheckDeathTest)
{
#if defined(__NPU_ARCH__) && __NPU_ARCH__ == 2201
    g_kernelMode = KernelMode::AIC_MODE;
    std::cout << "g_kernelMode = " << static_cast<int>(g_kernelMode) << std::endl;
    volatile int dummy = 0;
    dummy += 1;
    EXPECT_DEATH({AscendC::CheckNumBlocksForFfts(56);}, "");
    EXPECT_DEATH({AscendC::CheckBlockdimForFfts(56);}, "");

    g_kernelMode = KernelMode::MIX_MODE;
    std::cout << "g_kernelMode = " << static_cast<int>(g_kernelMode) << std::endl;
    volatile int sum = 0;
    sum += 1;
    EXPECT_DEATH({AscendC::CheckNumBlocksForFfts(64);}, "");
    EXPECT_DEATH({AscendC::CheckBlockdimForFfts(64);}, "");
#endif
}
