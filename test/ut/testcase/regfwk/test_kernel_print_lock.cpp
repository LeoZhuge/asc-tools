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
#include <sys/mman.h>
#define private public
#define protected public
#include "kernel_print_lock.h"
#include "mockcpp/mockcpp.hpp"


using namespace std;
using namespace AscendC;

class TestKernelPrintLock : public testing::Test {
protected:
    void SetUp()
    {
        KernelPrintLock::printLock = nullptr;
    }
    void TearDown()
    {
        GlobalMockObject::verify();
    }
};

TEST_F(TestKernelPrintLock, KernelPrintLockConstruct)
{
    KernelPrintLock::CreateLock();
    EXPECT_TRUE(KernelPrintLock::printLock != nullptr);
}

TEST_F(TestKernelPrintLock, KernelPrintLockFree)
{
    KernelPrintLock::CreateLock();
    EXPECT_TRUE(KernelPrintLock::printLock != nullptr);
    KernelPrintLock::FreeLock();
    EXPECT_TRUE(KernelPrintLock::printLock == nullptr);
    KernelPrintLock::FreeLock();
    EXPECT_TRUE(KernelPrintLock::printLock == nullptr);
    KernelPrintLock::GetLock();
    EXPECT_TRUE(KernelPrintLock::printLock != nullptr);
    KernelPrintLock::GetLock();
    EXPECT_TRUE(KernelPrintLock::printLock != nullptr);
    KernelPrintLock::FreeLock();
    EXPECT_TRUE(KernelPrintLock::printLock == nullptr);
    KernelPrintLock::FreeLock();
    EXPECT_TRUE(KernelPrintLock::printLock == nullptr);
}
