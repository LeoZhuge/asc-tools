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
#define private public
#define protected public
#include <fcntl.h>
#include "tikicpulib.h"
#if __CCE_AICORE__ == 220
using namespace AscendC;
struct CubeMsgBody {        // 此结构由算子定义， 保持64B
    CubeGroupMsgHead head;  // 2B
    uint8_t funcID;         //+1B
    uint8_t reservedHead1;
    uint32_t reservedHead2;  // 8B

    bool isTransA;
    bool isTransB;
    bool isAtomic;
    bool isLast;  // 12B
    int32_t tailM;
    int32_t tailN;
    int32_t tailK;  // 24B
    uint64_t aAddr;
    uint64_t bAddr;
    uint64_t cAddr;
    uint64_t aGap;
    uint64_t bGap;  // 64B
    // -------------------------------------------
    uint64_t cGap;
    int64_t mOrgShape;
    int64_t nOrgShape;
    int64_t kaOrgShape;
    int64_t kbOrgShape;
    int64_t kcOrgShape;  // 64B + 48B
    bool enPartialSum;

    // 补齐128B的15B+5B
    uint16_t reserved1;
    uint64_t reserved2;
    // uint64_t reserved3;
};

// cubeGroupHandle专用的回调函数
template <class MatmulApiCfg, typename CubeMsgBody>
struct MyCallbackFunc {
    template <int32_t funcId>
    __aicore__ inline static typename IsEqual<funcId, 0>::Type CubeGroupCallBack(
        MatmulApiCfg &mm, __gm__ CubeMsgBody *rcvMsg, CubeResGroupHandle<CubeMsgBody> &handle)
    {
        GlobalTensor<int64_t> msgGlobal;
        msgGlobal.SetGlobalBuffer(reinterpret_cast<__gm__ int64_t *>(rcvMsg) + sizeof(int64_t));
        DataCacheCleanAndInvalid<int64_t, CacheLine::SINGLE_CACHE_LINE, DcciDst::CACHELINE_OUT>(msgGlobal);
        auto skipNum = 1;  //(rcvMsg->head).skipCnt;
        for (int i = 0; i < skipNum + 1; i++) {
            auto tmpId = handle.FreeMessage(rcvMsg + i);
        }
        handle.SetSkipMsg(skipNum);
    };
    template <int32_t funcId>
    __aicore__ inline static typename IsEqual<funcId, 1>::Type CubeGroupCallBack(
        MatmulApiCfg &mm, __gm__ CubeMsgBody *rcvMsg, CubeResGroupHandle<CubeMsgBody> &handle)
    {
        GlobalTensor<int64_t> msgGlobal;
        msgGlobal.SetGlobalBuffer(reinterpret_cast<__gm__ int64_t *>(rcvMsg) + sizeof(int64_t));
        DataCacheCleanAndInvalid<int64_t, CacheLine::SINGLE_CACHE_LINE, DcciDst::CACHELINE_OUT>(msgGlobal);
        auto skipNum = 0;  //(rcvMsg->head).skipCnt;
        for (int i = 0; i < skipNum + 1; i++) {
            auto tmpId = handle.FreeMessage(rcvMsg + i);
        }
        handle.SetSkipMsg(skipNum);
    };

    // 用来测试skipCnt场景：第一个aiv是发送正常msg, 因此是sendMessage(msg, VALID)来释放第一个
    //                       后续aiv是发送Fake msg，因此是sendMessage(msg, FAKE)来释放后续的
    template <int32_t funcId>
    __aicore__ inline static typename IsEqual<funcId, -1>::Type CubeGroupCallBack(
        MatmulApiCfg &mm, __gm__ CubeMsgBody *rcvMsg, CubeResGroupHandle<CubeMsgBody> &handle)
    {
        GlobalTensor<int64_t> msgGlobal;
        msgGlobal.SetGlobalBuffer(reinterpret_cast<__gm__ int64_t *>(rcvMsg) + sizeof(int64_t));
        DataCacheCleanAndInvalid<int64_t, CacheLine::SINGLE_CACHE_LINE, DcciDst::CACHELINE_OUT>(msgGlobal);
        if (rcvMsg->reserved2 != 20) {
            return;
        }
        auto skipNum = 3;  //(rcvMsg->head).skipCnt;
        auto tmpId = handle.FreeMessage(rcvMsg, CubeMsgState::VALID);  // 第一个aiv
        for (int i = 1; i < skipNum + 1; i++) {                        // 第一个aiv后的后续aiv
            auto tmpId = handle.FreeMessage(rcvMsg + i, CubeMsgState::FAKE);
        }
        handle.SetSkipMsg(skipNum);
    };

    __aicore__ inline static void Call(
        MatmulApiCfg &mm, __gm__ CubeMsgBody *rcvMsg, CubeResGroupHandle<CubeMsgBody> &handle)
    {
        CubeGroupCallBack<1>(mm, rcvMsg, handle);
    }

    __aicore__ inline static void Init(MyCallbackFunc<MatmulApiCfg, CubeMsgBody> &foo, MatmulApiCfg &mm, GM_ADDR tilingGM)
    {}
};

class testCallBackApi{
public:
    __aicore__ inline testCallBackApi() = default;
};

__aicore__ inline void CubeGroupExceptionFunc(GM_ADDR dstGM, GM_ADDR srcGM, GM_ADDR tilingGm)
{
    TPipe que;

    using qkType = testCallBackApi;

    KfcWorkspace desc(dstGM);           // 记录地址分配
    CubeResGroupHandle<CubeMsgBody> s;  // 留着测试是否支持 空的构建函数

    // 算子版本：
    // QK:  aic0: aiv0 ~ aiv7   8个  aic1: aiv8 ~ aiv15  8个    aic2: aiv16 ~ aiv23 8个    aic3: aiv24 ~ aiv31 8个 aic4:
    // aiv32 ~ aiv39  8个  aic5: aiv40 ~ aiv47 8个 DYV: aic6: aiv0 ~ aiv7   8个  aic7: aiv8 ~ aiv15  8个    aic8: aiv16
    // ~ aiv23 8个    aic9: aiv24 ~ aiv31 8个   aic10: aiv32 ~ aiv39 8个  aic11: aiv40 ~ aiv47 8个
    auto qk = CreateCubeResGroup<1, qkType, MyCallbackFunc, CubeMsgBody>(desc, 0, 6 * 2, 48, tilingGm);
    auto queIdx = 0;

    // // qk + dyv
    queIdx = GetBlockIdx();
    qk.AssignQueue(queIdx);

    if ASCEND_IS_AIV {
        // 第4个是skipCnt
        CubeGroupMsgHead headA = {CubeMsgState::VALID, (uint8_t)queIdx};  // skip0
        CubeGroupMsgHead headB = {CubeMsgState::VALID, (uint8_t)queIdx};  // skip3

        CubeMsgBody a{
            headA, 1, 0, 0, false, false, false, false, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 2, 3, 4, false, 0, 20};
        CubeMsgBody b{
            headB, -1, 0, 0, false, false, false, false, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 11, 13, 36, false, 0, 20};
        auto id = 0;
        auto msg1 = qk.AllocMessage<PipeMode::MTE3_MODE>();
        id = qk.template PostMessage<PipeMode::MTE3_MODE>(msg1, b);
        bool waitState = qk.template Wait<true>(id);
        qk.SetQuit(msg1);
    }
    if ASCEND_IS_AIV {
        GroupBarrier<PipeMode::MTE3_MODE> barA(srcGM, 1, 1);
        barA.GetWorkspaceLen();
        if (GetBlockIdx() == 0) {
            barA.Arrive(0);  // arrive :1, wait : 1,
        }
    }
}

void cube_group_kernel()
{
    constexpr int32_t len = 2 * 1024 * 1024;
    uint32_t blockDim = 24;
    uint8_t *srcGm = (uint8_t *)AscendC::GmAlloc(len * sizeof(uint8_t));
    uint8_t *dstGm = (uint8_t *)AscendC::GmAlloc(len * sizeof(uint8_t));
    uint8_t *tilingGm = (uint8_t *)AscendC::GmAlloc(len * sizeof(uint8_t));
    for (int32_t i = 0; i < len; i++) {
        srcGm[i] = 0;
        dstGm[i] = 0;
        tilingGm[i] = 0;
    }

    AscendC::SetKernelMode(KernelMode::MIX_MODE);
    ICPU_RUN_KF(CubeGroupExceptionFunc, blockDim, dstGm, srcGm, tilingGm);

    AscendC::GmFree((void *)srcGm);
    AscendC::GmFree((void *)dstGm);
    AscendC::GmFree((void *)tilingGm);
}

class TEST_KERNEL_CUBE_GROUP : public testing::Test {
protected:
    void SetUp()
    {}
    void TearDown()
    {
        block_idx = 0;
        g_coreType = 0;
        g_taskRation = 2;
        sub_block_idx = 0;
    }
};

#define KERNEL_CUBE_GROUP_TESTCASE(TEST_KERNEL_CUBE_GROUP) \
    TEST_F(TEST_KERNEL_CUBE_GROUP, Kernel_Cube_Group_Case) \
    {                                                      \
        cube_group_kernel();                               \
    }

KERNEL_CUBE_GROUP_TESTCASE(TEST_KERNEL_CUBE_GROUP);
#endif