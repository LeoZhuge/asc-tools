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

/*!
 * \file kernel_operator_fixpipe_debug.cpp
 * \brief
 */
#include "encoding/instr_encoding.h"
#include "model/model_factory.h"
#include "common_cpu/kernel_operator_fixpipe_debug_common.h"
#include "ascendc_log.h"

namespace AscendC {
#if defined (__NPU_ARCH__) && ((__NPU_ARCH__ == 2201) || (__NPU_ARCH__ == 3002) ||                       \
     (__NPU_ARCH__ == 3102) || (__NPU_ARCH__ == 3101) || (__NPU_ARCH__ == 5102))
// in multi thread cases, all threads share one gm, gm write should be precise
template <typename DstT>
void FixpipeGetOutput(DstT* dst, uint16_t nSize, uint16_t mSize, uint32_t dstStride, bool channelSplit, bool nZ2NdEn)
{
    uint16_t c0 = BLOCK_CUBE;

    if (channelSplit) {
        c0 = BLOCK_CUBE / HALF_FACTOR;
    }
    uint64_t ndPara = ModelFactory::Instance().GetSprNdPara();
    uint16_t ndNum = ndPara & 0xFFFF;
    // in v220 ND_PARA[47:32], C310 ND_PARA[63:32] both in unit of elements
    uint16_t loop3DstStride = (ndPara & 0xFFFF00000000) >> 32;
    // should be equal to that in FixpipePv
    uint64_t readMemAddr = 0;
    if (nZ2NdEn) {
        for (uint16_t i = 0; i < ndNum; ++i) {
            for (uint16_t j = 0; j < mSize; ++j) {
                // dstStride in unit of element
                uint32_t offset = i * loop3DstStride + j * dstStride;
                ModelFactory::Instance().GetOutput(readMemAddr + offset * sizeof(DstT), PVMemScope::OUT,
                    static_cast<void*>(dst + offset), nSize * sizeof(DstT));
            }
        }
    } else {
        // when dst type size is 1B and nSize >= 32, should merge two 16 elements to 32B.
        if (sizeof(DstT) == 1 && nSize >= ONE_BLK_SIZE) {
            c0 = ONE_BLK_SIZE;
        }
        uint32_t burst = (nSize + c0 - 1) / c0;
        uint32_t burstLen = mSize * c0 * sizeof(DstT);
        for (uint32_t i = 0; i < burst; ++i) {
            // for v220 dstStride in unit of 32 byte
            uint32_t offset = i * dstStride * ONE_BLK_SIZE;
            ModelFactory::Instance().GetOutput(readMemAddr + offset, PVMemScope::OUT,
                static_cast<void*>(dst + offset / sizeof(DstT)), burstLen);
        }
    }
}

template <typename DstT, typename SrcT>
void FixpipePv(DstT* dst, SrcT* src, uint8_t sid, uint16_t nSize, uint16_t mSize, uint32_t dstStride,
    uint16_t srcStride, uint8_t unitFlagMode, QuantMode_t quantPre, uint8_t reluPre, bool channelSplit, bool nZ2NdEn,
    PVMemScope dstScope)
{
    (void)unitFlagMode;

    uint16_t c0 = BLOCK_CUBE;
    
    if (channelSplit) {
        c0 = BLOCK_CUBE / HALF_FACTOR;
    }
    
    uint16_t cburstNum = DivCeil(nSize, c0);
    uint64_t ndPara = ModelFactory::Instance().GetSprNdPara();
    uint16_t ndNum = ndPara & 0xFFFF;                          // ND_PARA[15:0]
    uint16_t loop3SrcStride = (ndPara & 0xFFFF0000) >> 16;     // ND_PARA[31:16] in unit of fractal size
    uint16_t loop3DstStride = (ndPara & 0xFFFF00000000) >> 32; // ND_PARA[47:32] in unit of elements
    uint64_t srcLen = 0;
    uint64_t dstLen = 0;
    if (nZ2NdEn) {
        uint16_t fractalSize = BLOCK_CUBE * c0 * sizeof(SrcT);
        // loop3SrcStride in unit of fractal_size, srcStride in unit of C0_Size
        srcLen = (ndNum - 1) * loop3SrcStride * fractalSize + cburstNum * srcStride * c0 * sizeof(SrcT);
        // in unit of element Loop2_dst_stride
        dstLen = ((ndNum - 1) * loop3DstStride + (mSize - 1) * dstStride + nSize) * sizeof(DstT);
    } else {
        // when dst type size is 1B and nSize >= 32, should merge two 16 elements to 32B.
        if (sizeof(DstT) == 1 && nSize >= ONE_BLK_SIZE) {
            c0 = ONE_BLK_SIZE;
            cburstNum = DivCeil(nSize, c0);
        }
        srcLen = (mSize + (cburstNum - 1) * srcStride) * c0 * sizeof(SrcT);
        dstLen = mSize * c0 * sizeof(DstT) + (cburstNum - 1) * dstStride * ONE_BLK_SIZE;
    }

    uint8_t srcType = InferSrcType<SrcT>();
    uint8_t dstPos = InferDstPos(dstScope);

    encoding::FixL0cToDstEncoding encoding(srcType, dstPos, sid, nSize, mSize, dstStride, srcStride, quantPre, reluPre,
        channelSplit, nZ2NdEn);

    uint64_t readMemAddr = 0;
    uint64_t writeMemAddr = 0;
    uint64_t deqTensorMemAddr = 0;
    GPRRegPairList gprRegPairList {
        { static_cast<uint64_t>(encoding.xd), readMemAddr },
        { static_cast<uint64_t>(encoding.xn), writeMemAddr },
        { static_cast<uint64_t>(encoding.xm), encoding.xmValue },
        { static_cast<uint64_t>(encoding.xt), encoding.xtValue },
    };
    SPRRegPairList sprRegPairList {
        { "QUANT_PRE", ModelFactory::Instance().GetSprQuantPre() },
        { "FPC", deqTensorMemAddr },
        { "ND_PARA", ModelFactory::Instance().GetSprNdPara() },
        { "LRELU_ALPHA", ModelFactory::Instance().GetLreluAlpha() },
    };

    ModelFactory& modelFactory = ModelFactory::Instance();
    modelFactory.SetSubCoreId(0);
    modelFactory.SetGPRRegisters(gprRegPairList);
    modelFactory.SetSPRRegisters(sprRegPairList);
    modelFactory.SetInput(writeMemAddr, PVMemScope::L0C, src, srcLen);
    modelFactory.SetInput(readMemAddr, dstScope, dst, dstLen);
    modelFactory.Run(encoding.instrValue);
    if (dstScope == PVMemScope::OUT) {
        FixpipeGetOutput(dst, nSize, mSize, dstStride, channelSplit, nZ2NdEn);
    } else {
        modelFactory.GetOutput(readMemAddr, dstScope, dst, dstLen);
    }
}


#define REGISTER_COPY_MATRIX_CC_TO_CBUF(DST_TYPE, SRC_TYPE)                                                     \
    void copy_matrix_cc_to_cbuf(__cbuf__ DST_TYPE* dst, __cc__ SRC_TYPE* src, uint8_t sid, uint16_t nSize,      \
        uint16_t mSize, uint32_t dstStrideDstD, uint16_t srcStride, uint8_t unitFlagMode, QuantMode_t quantPre, \
        uint8_t reluPre, bool channelSplit, bool nZ2NdEn)                                                       \
    {                                                                                                           \
        ASCENDC_LOG(ASCENDC_LOG_DEBUG,                                                                          \
            "%s((__cbuf__ %s*)dst, (__cc__ %s*)src, sid=%hhu, nSize=%hu, mSize=%hu, "                           \
            "dstStrideDstD=%u, srcStride=%hu, unitFlagMode=%hhu, "                                              \
            "quantPre=%d, reluPre=%hhu, channelSplit=%hhu, nZ2NdEn=%hhu);",                                     \
            __func__, #DST_TYPE, #SRC_TYPE, sid, nSize, mSize, dstStrideDstD, srcStride, unitFlagMode,          \
            static_cast<uint8_t>(quantPre), static_cast<uint8_t>(reluPre), static_cast<uint8_t>(channelSplit),  \
            static_cast<uint8_t>(nZ2NdEn));                                                                     \
        FixpipePv(dst, src, sid, nSize, mSize, dstStrideDstD, srcStride, 0, quantPre, reluPre, channelSplit,    \
            false, PVMemScope::L1);                                                                             \
    }
REGISTER_COPY_MATRIX_CC_TO_CBUF(half, float);
REGISTER_COPY_MATRIX_CC_TO_CBUF(half, int32_t);
REGISTER_COPY_MATRIX_CC_TO_CBUF(bfloat16_t, float);
REGISTER_COPY_MATRIX_CC_TO_CBUF(int8_t, float);
REGISTER_COPY_MATRIX_CC_TO_CBUF(uint8_t, float);
REGISTER_COPY_MATRIX_CC_TO_CBUF(int8_t, int32_t);
REGISTER_COPY_MATRIX_CC_TO_CBUF(uint8_t, int32_t);

#define REGISTER_COPY_MATRIX_CC_TO_GM(DST_TYPE, SRC_TYPE)                                                              \
    void copy_matrix_cc_to_gm(__gm__ DST_TYPE* dst, __cc__ SRC_TYPE* src, uint8_t sid, uint16_t nSize, uint16_t mSize, \
        uint32_t dstStrideDstD, uint16_t srcStride, uint8_t unitFlagMode, QuantMode_t quantPre, uint8_t reluPre,       \
        bool channelSplit, bool nZ2NdEn)                                                                               \
    {                                                                                                                  \
        ASCENDC_LOG(ASCENDC_LOG_DEBUG,                                                                                 \
            "%s((__gm__ %s*)dst, (__cc__ %s*)src, sid=%hhu, nSize=%hu, mSize=%hu, "                                    \
            "dstStrideDstD=%u, srcStride=%hu, unitFlagMode=%hhu, "                                                     \
            "quantPre=%hhu, reluPre=%hhu, channelSplit=%hhu, nZ2NdEn=%hhu);",                                          \
            __func__, #DST_TYPE, #SRC_TYPE, sid, nSize, mSize, dstStrideDstD, srcStride, unitFlagMode,                 \
            static_cast<uint8_t>(quantPre), reluPre, static_cast<uint8_t>(channelSplit),                               \
            static_cast<uint8_t>(nZ2NdEn));                                                                            \
        FixpipePv(dst, src, sid, nSize, mSize, dstStrideDstD, srcStride, unitFlagMode, quantPre, reluPre,              \
            channelSplit, nZ2NdEn, PVMemScope::OUT);                                                                   \
    }
REGISTER_COPY_MATRIX_CC_TO_GM(float, float);
REGISTER_COPY_MATRIX_CC_TO_GM(half, float);
REGISTER_COPY_MATRIX_CC_TO_GM(bfloat16_t, float);
REGISTER_COPY_MATRIX_CC_TO_GM(int32_t, int32_t);
REGISTER_COPY_MATRIX_CC_TO_GM(half, int32_t);
REGISTER_COPY_MATRIX_CC_TO_GM(int8_t, float);
REGISTER_COPY_MATRIX_CC_TO_GM(uint8_t, float);
REGISTER_COPY_MATRIX_CC_TO_GM(int8_t, int32_t);
REGISTER_COPY_MATRIX_CC_TO_GM(uint8_t, int32_t);

/* **************************************************************************************************
 + * register dcci cce instructions                                             *
 + * ************************************************************************************************* */
// the ubuf is not written. If it is written, a duplicate definition will be reported.
void dcci(__gm__ void* dst, uint64_t entire, uint64_t type)
{
    (void)dst;
    ASCENDC_LOG(ASCENDC_LOG_DEBUG, "%s((__gm__ void*)dst, entire=%lu, type=%lu);", __func__, entire, type);
}
#endif
void dcci(__gm__ void* dst, uint64_t entire)
{
    (void)dst;
    ASCENDC_LOG(ASCENDC_LOG_DEBUG, "%s((__gm__ void*)dst, entire=%lu);", __func__, entire);
}
} // namespace AscendC
