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
    void SetUp() {}
    void TearDown()
    {
        block_idx = 0;
        block_num = 8;
        g_coreType = 0;
        g_taskRation = 2;
        sub_block_idx = 0;
        g_kernelMode = KernelMode::MIX_MODE;
        GlobalMockObject::verify();
    }
};

TEST_F(TestNumBlocksForFftsCheckSuite, NumBlocksForFftsCheck)
{
    EXPECT_NO_THROW(AscendC::CheckBlockdimForFfts(24));
    EXPECT_NO_THROW(AscendC::CheckNumBlocksForFfts(24));

    g_kernelMode == KernelMode::MIX_MODE;
    EXPECT_DEATH(AscendC::CheckBlockdimForFfts(32));
    EXPECT_DEATH(AscendC::CheckNumBlocksForFfts(32));
}
