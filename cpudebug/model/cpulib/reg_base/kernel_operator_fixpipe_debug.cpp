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
#include "ascendc_log.h"
#include "common_cpu/kernel_operator_fixpipe_debug_common.h"
#include "kernel_utils.h"

namespace AscendC {

// in multi thread cases, all threads share one gm, gm write should be precise
#if defined (__NPU_ARCH__) && ((__NPU_ARCH__ == 3101) || (__NPU_ARCH__ == 5102))
template <typename DstT>
void FixpipeGetOutput(DstT* dst, uint16_t nSize, uint16_t mSize, uint32_t dstStride,
    bool nZ2NdEn, bool nZ2DnEn, bool channelSplit)
{
    uint16_t c0 = BLOCK_CUBE;
    if (channelSplit) {
        c0 = BLOCK_CUBE / HALF_FACTOR;
    }
    uint64_t ndPara = ModelFactory::Instance().GetSprLoop3Para();
    uint16_t ndNum = ndPara & 0xFFFF;
    // in v220 ND_PARA[47:32], C310 ND_PARA[63:32] all in unit of elements
    uint16_t loop3DstStride = ndPara >> 32;
    uint64_t readMemAddr = 0;
    if (nZ2NdEn) {
        for (uint16_t i = 0; i < ndNum; ++i) {
            for (uint16_t j = 0; j < mSize; ++j) {
                // Loop2_dst_stride in unit of element
                uint32_t offset = i * loop3DstStride + j * dstStride;
                ModelFactory::Instance().GetOutput(readMemAddr + offset * sizeof(DstT), PVMemScope::OUT,
                    static_cast<void*>(dst + offset), nSize * sizeof(DstT));
            }
        }
    } else if (nZ2DnEn) {
        for (uint16_t i = 0; i < ndNum; ++i) {
            for (uint16_t j = 0; j < nSize; ++j) {
                // Loop2_dst_stride in unit of element
                uint32_t offset = i * loop3DstStride + j * dstStride;
                ModelFactory::Instance().GetOutput(readMemAddr + offset * sizeof(DstT), PVMemScope::OUT,
                    static_cast<void*>(dst + offset), mSize * sizeof(DstT));
            }
        }
    } else {
        uint32_t burst = DivCeil(nSize, c0);
        uint32_t burstLen = mSize * c0 * sizeof(DstT);
        for (uint32_t i = 0; i < burst; ++i) {
            // for Ascend910_95 dstStride in unit of element Loop1_dst_stride
            uint32_t offset = i * dstStride; // L0c dataType is float/s32
            ModelFactory::Instance().GetOutput(readMemAddr + offset * sizeof(DstT), PVMemScope::OUT,
                static_cast<void*>(dst + offset), burstLen);
        }
    }
}

template <typename DstT, typename SrcT>
void FixpipePv(DstT* dst, SrcT* src, uint8_t sid, uint16_t nSize, uint16_t mSize, uint32_t dstStride,
    uint16_t srcStride, uint8_t l2CacheCtl, uint8_t clipReluPre, uint8_t unitFlagMode, uint64_t quantPre,
    uint8_t reluPre, bool channelSplit, bool nZ2NdEn, uint64_t quantPost, uint8_t reluPost, bool clipReluPost,
    bool loopEnhanceEn, uint8_t eltwiseOp, bool eltwiseAntqEn, bool loopEnhanceMergeEn, bool C0PadEn,
    bool winoPostEn, bool broadcastEn, bool nZ2DnEn, PVMemScope dstScope)
{
    (void)l2CacheCtl;
    (void)clipReluPre;
    (void)unitFlagMode;
    (void)quantPost;
    (void)reluPost;
    (void)clipReluPost;
    (void)loopEnhanceEn;
    (void)eltwiseOp;
    (void)eltwiseAntqEn;
    (void)loopEnhanceMergeEn;
    (void)C0PadEn;
    (void)winoPostEn;
    (void)broadcastEn;
    uint16_t cburstNum = DivCeil(nSize, BLOCK_CUBE);
    uint64_t ndPara = ModelFactory::Instance().GetSprLoop3Para();
    uint16_t ndNum = ndPara & 0xFFFF; // ND_PARA[15:0]
    // ND_PARA[31:16] v220 in unit of fractal_size(1024B), C310 in unit of C0_size
    uint16_t loop3SrcStride = (ndPara & 0xFFFF0000) >> 16;
    // in v220 ND_PARA[47:32], C310 ND_PARA[63:32] all in unit of elements
    uint32_t loop3DstStride = ndPara >> 32;
    uint64_t srcLen = 0;
    uint64_t dstLen = 0;

    uint16_t c0 = BLOCK_CUBE;
    if (channelSplit) {
        c0 = BLOCK_CUBE / HALF_FACTOR;
    }

    if (nZ2NdEn) {
        // loop3_src_stride in unit of C0_size
        srcLen = ((ndNum - 1) * loop3SrcStride + cburstNum * srcStride) * c0 * sizeof(SrcT);
        // in unit of element Loop2_dst_stride
        dstLen = ((ndNum - 1) * loop3DstStride + (mSize - 1) * dstStride + nSize) * sizeof(DstT);
    } else if (nZ2DnEn) {
        srcLen = ((ndNum - 1) * loop3SrcStride + cburstNum * srcStride) * c0 * sizeof(SrcT);
        // in unit of element Loop2_dst_stride
        dstLen = ((ndNum - 1) * loop3DstStride + (nSize - 1) * dstStride + mSize) * sizeof(DstT);
    } else {
        srcLen = (mSize + (cburstNum - 1) * srcStride) * c0 * sizeof(SrcT);
        // for Ascend910_95 dstStride in unit of element Loop1_dst_stride
        dstLen = mSize * c0 * sizeof(DstT) + (cburstNum - 1) * dstStride * sizeof(DstT);
    }

    uint8_t srcType = InferSrcType<SrcT>();
    uint8_t dstPos = InferDstPos(dstScope);

    encoding::FixL0cToDstEncoding encoding(srcType, dstPos, sid, nSize, mSize, dstStride, srcStride, quantPre, reluPre,
        channelSplit, nZ2NdEn, nZ2DnEn);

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
        { "LOOP3_PARA", ModelFactory::Instance().GetSprLoop3Para() },
        { "CHANNEL_PARA", ModelFactory::Instance().GetSprChannelPara() },
    };

    ModelFactory& modelFactory = ModelFactory::Instance();
    modelFactory.SetSubCoreId(0);
    modelFactory.SetGPRRegisters(gprRegPairList);
    modelFactory.SetSPRRegisters(sprRegPairList);
    modelFactory.SetInput(writeMemAddr, PVMemScope::L0C, src, srcLen);
    modelFactory.SetInput(readMemAddr, dstScope, dst, dstLen);

    uint32_t pipeID = static_cast<uint32_t>(PvPipeType::FIXP);
    modelFactory.RunWithPipeId(encoding.instrValue, pipeID);

    if (dstScope == PVMemScope::OUT) {
        FixpipeGetOutput(dst, nSize, mSize, dstStride, nZ2NdEn, nZ2DnEn, channelSplit);
    } else {
        modelFactory.GetOutput(readMemAddr, dstScope, dst, dstLen);
    }
}

// only c310 support ub
template <typename DstT, typename SrcT>
void FixpipeUbPv(DstT* dst, SrcT* src, uint8_t sid, uint16_t nSize, uint16_t mSize, uint32_t dstStride,
    uint16_t srcStride, uint8_t dualDstCtl, bool subBlockId, uint8_t clipReluPre, uint8_t unitFlagMode,
    uint64_t quantPre, uint8_t reluPre, bool channelSplit, bool nZ2NdEn, uint64_t quantPost, uint8_t reluPost,
    bool clipReluPost, bool loopEnhanceEn, uint8_t eltwiseOp, bool eltwiseAntqEn, bool loopEnhanceMergeEn,
    bool C0PadEn, bool winoPostEn, bool broadcastEn, bool nZ2DnEn, PVMemScope dstScope)
{
    (void)clipReluPre;
    (void)unitFlagMode;
    (void)channelSplit;
    (void)quantPost;
    (void)reluPost;
    (void)clipReluPost;
    (void)loopEnhanceEn;
    (void)eltwiseOp;
    (void)eltwiseAntqEn;
    (void)loopEnhanceMergeEn;
    (void)C0PadEn;
    (void)winoPostEn;
    (void)broadcastEn;
    uint16_t cburstNum = DivCeil(nSize, BLOCK_CUBE);
    uint64_t ndPara = ModelFactory::Instance().GetSprLoop3Para();
    uint16_t ndNum = ndPara & 0xFFFF; // ND_PARA[15:0]
    // ND_PARA[31:16] C310 in unit of C0_size
    uint16_t loop3SrcStride = (ndPara & 0xFFFF0000) >> 16;
    // C310 ND_PARA[63:32] in unit of elements
    uint32_t loop3DstStride = (ndPara & 0xFFFFFFFF00000000) >> 32;
    uint64_t srcLen = 0;
    uint64_t dstLen = 0;
    if (nZ2NdEn) {
        // loop3_src_stride in unit of C0_size
        srcLen = ((ndNum - 1) * loop3SrcStride + cburstNum * srcStride) * BLOCK_CUBE * sizeof(SrcT);
        // in unit of element Loop2_dst_stride
        dstLen = ((ndNum - 1) * loop3DstStride + (mSize - 1) * dstStride + nSize) * sizeof(DstT);
    } else if (nZ2DnEn) {
        srcLen = ((ndNum - 1) * loop3SrcStride + cburstNum * srcStride) * BLOCK_CUBE * sizeof(SrcT);
        // in unit of element Loop2_dst_stride
        dstLen = ((ndNum - 1) * loop3DstStride + (nSize - 1) * dstStride + mSize) * sizeof(DstT);
    } else {
        srcLen = (mSize + (cburstNum - 1) * srcStride) * BLOCK_CUBE * sizeof(SrcT);
        // for Ascend910_95 dstStride in unit of element Loop1_dst_stride
        dstLen = mSize * BLOCK_CUBE * sizeof(DstT) + (cburstNum - 1) * dstStride * sizeof(DstT);
    }

    uint8_t srcType = InferSrcType<SrcT>();
    uint8_t dstPos = InferDstPos(dstScope);
    encoding::FixL0cToUbEncoding encoding(srcType, dstPos, sid, nSize, mSize, dstStride, srcStride, dualDstCtl,
        subBlockId, quantPre, reluPre, nZ2NdEn, nZ2DnEn);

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
        { "LOOP3_PARA", ModelFactory::Instance().GetSprLoop3Para() },
        { "CHANNEL_PARA", ModelFactory::Instance().GetSprChannelPara() },
    };

    ModelFactory& modelFactory = ModelFactory::Instance();
    modelFactory.SetSubCoreId(0);  // cube
    modelFactory.SetGPRRegisters(gprRegPairList);
    modelFactory.SetSPRRegisters(sprRegPairList);
    modelFactory.SetInput(writeMemAddr, PVMemScope::L0C, src, srcLen);
    // subBlockId param is bool(false is vec0, true is vec1), in model subBlock(0: cube, 1: vec0, 2:vec1)
    uint32_t subBlockIdInt = static_cast<uint32_t>(subBlockId) + 1;
    if (dualDstCtl == 0b00) {
        modelFactory.SetInput(readMemAddr, dstScope, dst, dstLen, subBlockIdInt);
    } else if (dualDstCtl == 0b01 || dualDstCtl == 0b10) {
        uint8_t* dstVec0 = reinterpret_cast<uint8_t*>(dst);
        uint8_t* dstVec1 = dstVec0 + ConstDefiner::Instance().bufferInitLen.at(Hardware::UB);
        modelFactory.SetInput(readMemAddr, dstScope, dstVec0, dstLen / 2, 1);
        modelFactory.SetInput(readMemAddr, dstScope, dstVec1, dstLen / 2, 2);
    }

    uint32_t pipeID = static_cast<uint32_t>(PvPipeType::FIXP);
    modelFactory.RunWithPipeId(encoding.instrValue, pipeID);
    if (dualDstCtl == 0b00) {
        modelFactory.GetOutput(readMemAddr, dstScope, dst, dstLen, subBlockIdInt);
    } else if (dualDstCtl == 0b01 || dualDstCtl == 0b10) {
        uint8_t* dstVec0 = reinterpret_cast<uint8_t*>(dst);
        uint8_t* dstVec1 = dstVec0 + ConstDefiner::Instance().bufferInitLen.at(Hardware::UB);
        modelFactory.GetOutput(readMemAddr, dstScope, dstVec0, dstLen / 2, 1);
        modelFactory.GetOutput(readMemAddr, dstScope, dstVec1, dstLen / 2, 2);
    }
}

#else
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
    // ND_PARA[47:32] in unit of elements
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
        uint32_t burst = DivCeil(nSize, c0);
        uint32_t burstLen = mSize * c0 * sizeof(DstT);
        for (uint32_t i = 0; i < burst; ++i) {
            // in unit of byte
            uint32_t offset = i * dstStride * sizeof(DstT);
            ModelFactory::Instance().GetOutput(readMemAddr + offset, PVMemScope::OUT,
                static_cast<void*>(dst + offset / sizeof(DstT)), burstLen);
        }
    }
}

template <typename DstT, typename SrcT>
void FixpipeCompute(uint16_t nSize, uint16_t mSize, uint32_t dstStride, uint16_t srcStride,
    bool channelSplit, bool nZ2NdEn, uint64_t& srcLen, uint64_t& dstLen)
{
    uint16_t c0 = BLOCK_CUBE;
    if (channelSplit) {
        c0 = BLOCK_CUBE / HALF_FACTOR;
    }
    uint16_t cburstNum = DivCeil(nSize, c0);
    uint64_t ndPara = ModelFactory::Instance().GetSprNdPara();
    uint16_t ndNum = ndPara & 0xFFFF;                  // ND_PARA[15:0]
    uint16_t loop3SrcStride = (ndPara & 0xFFFF0000) >> 16;     // ND_PARA[31:16] in unit of C0_size
    uint16_t loop3DstStride = (ndPara & 0xFFFF00000000) >> 32; // ND_PARA[47:32] in unit of elements
    if (nZ2NdEn) {
        // loop3_src_stride in unit of C0_size
        srcLen = ((ndNum - 1) * loop3SrcStride + cburstNum * srcStride) * c0 * sizeof(SrcT);
        // in unit of element Loop2_dst_stride
        dstLen = ((ndNum - 1) * loop3DstStride + (mSize - 1) * dstStride + nSize) * sizeof(DstT);
    } else {
        srcLen = (mSize + (cburstNum - 1) * srcStride) * c0 * sizeof(SrcT);
        dstLen = mSize * c0 * sizeof(DstT) + (cburstNum - 1) * dstStride * sizeof(DstT);
    }
    return;
}

namespace {
bool IsVectorQuantMode(uint64_t quantPre)
{
    return (
        quantPre == QuantMode_t::VDEQF16 || quantPre == QuantMode_t::VQF322B8_PRE || quantPre == QuantMode_t::VREQ8);
}
}

template <typename DstT, typename SrcT>
void FixpipePv(DstT* dst, SrcT* src, uint8_t sid, uint16_t nSize, uint16_t mSize, uint32_t dstStride,
    uint16_t srcStride, uint8_t unitFlagMode, QuantMode_t quantPre, uint8_t reluPre, bool channelSplit, bool nZ2NdEn,
    PVMemScope dstScope)
{
    uint64_t srcLen = 0;
    uint64_t dstLen = 0;
    FixpipeCompute<DstT, SrcT>(nSize, mSize, dstStride, srcStride, channelSplit, nZ2NdEn, srcLen, dstLen);

    uint8_t srcType = InferSrcType<SrcT>();
    uint8_t dstPos = InferDstPos(dstScope);

    encoding::FixL0cToDstEncoding encoding(srcType, dstPos, sid, nSize, mSize, dstStride, srcStride, quantPre, reluPre,
        nZ2NdEn, unitFlagMode, channelSplit, 0, 0);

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
#if defined (__NPU_ARCH__) && __NPU_ARCH__ == 3102
        { "LOOP3_PARA", ModelFactory::Instance().GetSprNdPara() },
#else
        { "ND_PARA", ModelFactory::Instance().GetSprNdPara() },
#endif
        { "LRELU_ALPHA", ModelFactory::Instance().GetLreluAlpha() },
    };

    ModelFactory& modelFactory = ModelFactory::Instance();
    modelFactory.SetSubCoreId(0);
    modelFactory.SetGPRRegisters(gprRegPairList);
    modelFactory.SetSPRRegisters(sprRegPairList);
    modelFactory.SetInput(writeMemAddr, PVMemScope::L0C, src, srcLen);
    modelFactory.SetInput(readMemAddr, dstScope, dst, dstLen);
    if (IsVectorQuantMode(quantPre) && (modelFactory.deqTensor_ != nullptr)) {
        modelFactory.SetInput(deqTensorMemAddr, PVMemScope::FB, modelFactory.deqTensor_, nSize * B64_BYTE_SIZE);
    }
    modelFactory.Run(encoding.instrValue);
    if (dstScope == PVMemScope::OUT) {
        FixpipeGetOutput(dst, nSize, mSize, dstStride, channelSplit, nZ2NdEn);
    } else {
        modelFactory.GetOutput(readMemAddr, dstScope, dst, dstLen);
    }
}
#endif

// 1982
#if defined (__NPU_ARCH__) && ((__NPU_ARCH__ == 3101) || (__NPU_ARCH__ == 5102))
#define REGISTER_COPY_MATRIX_CC_TO_GM(DST_TYPE, SRC_TYPE)                                                             \
    void copy_matrix_cc_to_gm(__gm__ DST_TYPE* dstAddr, __cc__ SRC_TYPE* srcAddr, uint8_t sid, uint16_t nSize,        \
        uint16_t mSize, uint32_t loopDstStride, uint16_t loopSrcStride, uint8_t l2CacheCtl, uint8_t clipReluPre,      \
        uint8_t unitFlagCtl, uint64_t quantPre, uint8_t reluPre, bool splitEn, bool NZ2NDEn, uint64_t quantPost,      \
        uint8_t reluPost, bool clipReluPost, bool loopEnhanceEn, uint8_t eltwiseOp, bool eltwiseAntqEn,               \
        bool loopEnhanceMergeEn, bool C0PadEn, bool winoPostEn, bool broadcastEn, bool nZ2DnEn)                       \
    {                                                                                                                 \
        ASCENDC_LOG(ASCENDC_LOG_DEBUG,                                                                                \
            "%s((__gm__ %s*)dstAddr, (__cc__ %s*)srcAddr, sid=%hhu, nSize=%hu, mSize=%hu, "                           \
            "loopDstStride=%u, loopSrcStride=%hu, l2CacheCtl=%hhu, clipReluPre=%hhu, unitFlagCtl=%hhu, "              \
            "quantPre=%lu, reluPre=%hhu, splitEn=%hhu, NZ2NDEn=%hhu, quantPost=%lu, "                               \
            "reluPost=%hhu, clipReluPost=%hhu, loopEnhanceEn=%hhu, eltwiseOp=%hhu, eltwiseAntqEn=%hhu, "              \
            "loopEnhanceMergeEn=%hhu, C0PadEn=%hhu, winoPostEn=%hhu, broadcastEn=%hhu, nZ2DnEn=%hhu);",               \
            __func__, #DST_TYPE, #SRC_TYPE, sid, nSize, mSize, loopDstStride, loopSrcStride, l2CacheCtl, clipReluPre, \
            unitFlagCtl, quantPre, reluPre, static_cast<uint8_t>(splitEn), static_cast<uint8_t>(NZ2NDEn), quantPost,  \
            reluPost, clipReluPost, static_cast<uint8_t>(loopEnhanceEn), eltwiseOp,                                   \
            static_cast<uint8_t>(eltwiseAntqEn), static_cast<uint8_t>(loopEnhanceMergeEn),                            \
            static_cast<uint8_t>(C0PadEn), static_cast<uint8_t>(winoPostEn),                                          \
            static_cast<uint8_t>(broadcastEn), static_cast<uint8_t>(nZ2DnEn));                                        \
        FixpipePv(dstAddr, srcAddr, sid, nSize, mSize, loopDstStride, loopSrcStride, l2CacheCtl, clipReluPre,         \
            unitFlagCtl, quantPre, reluPre, splitEn, NZ2NDEn, 0, 0, false, false, 0, false, false, false, false,        \
            false, nZ2DnEn, PVMemScope::OUT);                                                                         \
    }
REGISTER_COPY_MATRIX_CC_TO_GM(float, float);
REGISTER_COPY_MATRIX_CC_TO_GM(half, float);
REGISTER_COPY_MATRIX_CC_TO_GM(bfloat16_t, float);
REGISTER_COPY_MATRIX_CC_TO_GM(int8_t, float);
REGISTER_COPY_MATRIX_CC_TO_GM(uint8_t, float);
REGISTER_COPY_MATRIX_CC_TO_GM(int32_t, int32_t);
REGISTER_COPY_MATRIX_CC_TO_GM(half, int32_t);
REGISTER_COPY_MATRIX_CC_TO_GM(int8_t, int32_t);
REGISTER_COPY_MATRIX_CC_TO_GM(uint8_t, int32_t);
REGISTER_COPY_MATRIX_CC_TO_GM(bfloat16_t, int32_t);
REGISTER_COPY_MATRIX_CC_TO_GM(fp8_e4m3fn_t, float);
REGISTER_COPY_MATRIX_CC_TO_GM(hifloat8_t, float);

#define REGISTER_COPY_MATRIX_CC_TO_CBUF(DST_TYPE, SRC_TYPE)                                                           \
    void copy_matrix_cc_to_cbuf(__gm__ DST_TYPE* dstAddr, __cc__ SRC_TYPE* srcAddr, uint8_t sid, uint16_t nSize,      \
        uint16_t mSize, uint32_t loopDstStride, uint16_t loopSrcStride, uint8_t l2CacheCtl, uint8_t clipReluPre,      \
        uint8_t unitFlagCtl, uint64_t quantPre, uint8_t reluPre, bool splitEn, bool NZ2NDEn, uint64_t quantPost,      \
        uint8_t reluPost, bool clipReluPost, bool loopEnhanceEn, uint8_t eltwiseOp, bool eltwiseAntqEn,               \
        bool loopEnhanceMergeEn, bool C0PadEn, bool winoPostEn, bool broadcastEn, bool nZ2DnEn)                       \
    {                                                                                                                 \
        ASCENDC_LOG(ASCENDC_LOG_DEBUG,                                                                                \
            "%s((__cbuf__ %s*)dstAddr, (__cc__ %s*)srcAddr, sid=%hhu, nSize=%hu, mSize=%hu, "                         \
            "loopDstStride=%u, loopSrcStride=%hu, l2CacheCtl=%hhu, clipReluPre=%hhu, unitFlagCtl=%hhu, "              \
            "quantPre=%lu, reluPre=%hhu, splitEn=%hhu, NZ2NDEn=%hhu, quantPost=%lu, "                                 \
            "reluPost=%hhu, clipReluPost=%hhu, loopEnhanceEn=%hhu, eltwiseOp=%hhu, eltwiseAntqEn=%hhu, "              \
            "loopEnhanceMergeEn=%hhu, C0PadEn=%hhu, winoPostEn=%hhu, broadcastEn=%hhu, nZ2DnEn=%hhu);",               \
            __func__, #DST_TYPE, #SRC_TYPE, sid, nSize, mSize, loopDstStride, loopSrcStride, l2CacheCtl, clipReluPre, \
            unitFlagCtl, quantPre, reluPre, static_cast<uint8_t>(splitEn), static_cast<uint8_t>(NZ2NDEn), quantPost,  \
            reluPost, clipReluPost, static_cast<uint8_t>(loopEnhanceEn), eltwiseOp,                                   \
            static_cast<uint8_t>(eltwiseAntqEn), static_cast<uint8_t>(loopEnhanceMergeEn),                            \
            static_cast<uint8_t>(C0PadEn), static_cast<uint8_t>(winoPostEn),                                          \
            static_cast<uint8_t>(broadcastEn), static_cast<uint8_t>(nZ2DnEn));                                        \
        FixpipePv(dstAddr, srcAddr, sid, nSize, mSize, loopDstStride, loopSrcStride, l2CacheCtl, clipReluPre,         \
            unitFlagCtl, quantPre, reluPre, splitEn, NZ2NDEn, 0, 0, false, false, 0, false, false, false, false,        \
            false, nZ2DnEn, PVMemScope::L1);                                                                          \
    }
REGISTER_COPY_MATRIX_CC_TO_CBUF(float, float);
REGISTER_COPY_MATRIX_CC_TO_CBUF(half, float);
REGISTER_COPY_MATRIX_CC_TO_CBUF(bfloat16_t, float);
REGISTER_COPY_MATRIX_CC_TO_CBUF(int8_t, float);
REGISTER_COPY_MATRIX_CC_TO_CBUF(uint8_t, float);
REGISTER_COPY_MATRIX_CC_TO_CBUF(int32_t, int32_t);
REGISTER_COPY_MATRIX_CC_TO_CBUF(half, int32_t);
REGISTER_COPY_MATRIX_CC_TO_CBUF(int8_t, int32_t);
REGISTER_COPY_MATRIX_CC_TO_CBUF(uint8_t, int32_t);
REGISTER_COPY_MATRIX_CC_TO_CBUF(bfloat16_t, int32_t);
REGISTER_COPY_MATRIX_CC_TO_CBUF(fp8_e4m3fn_t, float);
REGISTER_COPY_MATRIX_CC_TO_CBUF(hifloat8_t, float);

#define REGISTER_COPY_MATRIX_CC_TO_UB(DST_TYPE, SRC_TYPE)                                                             \
    /* 函数重载声明 */                                                                                       \
    void copy_matrix_cc_to_ub(__gm__ DST_TYPE* dstAddr, __cc__ SRC_TYPE* srcAddr, uint8_t sid, uint16_t nSize,        \
        uint16_t mSize, uint32_t loopDstStride, uint16_t loopSrcStride, uint8_t dualDstCtl, bool subBlockId,          \
        uint8_t clipReluPre, uint8_t unitFlagCtl, uint64_t quantPre, uint8_t reluPre, bool splitEn, bool NZ2NDEn,     \
        uint64_t quantPost, uint8_t reluPost, bool clipReluPost, bool loopEnhanceEn, uint8_t eltwiseOp,               \
        bool eltwiseAntqEn, bool loopEnhanceMergeEn, bool C0PadEn, bool winoPostEn, bool broadcastEn, bool nZ2DnEn);  \
                                                                                                                      \
    void copy_matrix_cc_to_ub(__gm__ DST_TYPE* dstAddr, __cc__ SRC_TYPE* srcAddr, uint16_t nSize,                     \
        uint16_t mSize, uint32_t loopDstStride, uint16_t loopSrcStride, uint8_t dualDstCtl, bool subBlockId,          \
        uint8_t clipReluPre, uint8_t unitFlagCtl, uint64_t quantPre, uint8_t reluPre, bool splitEn, bool NZ2NDEn,     \
        uint64_t quantPost, uint8_t reluPost, bool clipReluPost, bool loopEnhanceEn, uint8_t eltwiseOp,               \
        bool eltwiseAntqEn, bool loopEnhanceMergeEn, bool C0PadEn, bool winoPostEn, bool broadcastEn, bool nZ2DnEn);  \
                                                                                                                      \
    void copy_matrix_cc_to_ub(__gm__ DST_TYPE* dstAddr, __cc__ SRC_TYPE* srcAddr, uint8_t sid, uint16_t nSize,        \
        uint16_t mSize, uint32_t loopDstStride, uint16_t loopSrcStride, uint8_t dualDstCtl, bool subBlockId,          \
        uint8_t clipReluPre, uint8_t unitFlagCtl, uint64_t quantPre, uint8_t reluPre, bool splitEn, bool NZ2NDEn,     \
        uint64_t quantPost, uint8_t reluPost, bool clipReluPost, bool loopEnhanceEn, uint8_t eltwiseOp,               \
        bool eltwiseAntqEn, bool loopEnhanceMergeEn, bool C0PadEn, bool winoPostEn, bool broadcastEn, bool nZ2DnEn)   \
    {                                                                                                                 \
        ASCENDC_LOG(ASCENDC_LOG_DEBUG,                                                                                \
            "%s((__ubuf__ %s*)dstAddr, (__cc__ %s*)srcAddr, sid=%hhu, nSize=%hu, mSize=%hu, "                         \
            "loopDstStride=%u, loopSrcStride=%hu, dualDstCtl=%hhu, subBlockId=%hhu, clipReluPre=%hhu, "               \
            "unitFlagCtl=%hhu, quantPre=%lu, reluPre=%hhu, splitEn=%hhu, NZ2NDEn=%hhu, quantPost=%lu, "               \
            "reluPost=%hhu, clipReluPost=%hhu, loopEnhanceEn=%hhu, eltwiseOp=%hhu, eltwiseAntqEn=%hhu, "              \
            "loopEnhanceMergeEn=%hhu, C0PadEn=%hhu, winoPostEn=%hhu, broadcastEn=%hhu, nZ2DnEn=%hhu);",               \
            __func__, #DST_TYPE, #SRC_TYPE, sid, nSize, mSize, loopDstStride, loopSrcStride, dualDstCtl,              \
            static_cast<uint8_t>(subBlockId), clipReluPre, unitFlagCtl, quantPre, reluPre,                            \
            static_cast<uint8_t>(splitEn), static_cast<uint8_t>(NZ2NDEn), quantPost,                                  \
            reluPost, clipReluPost, static_cast<uint8_t>(loopEnhanceEn), eltwiseOp,                                   \
            static_cast<uint8_t>(eltwiseAntqEn), static_cast<uint8_t>(loopEnhanceMergeEn),                            \
            static_cast<uint8_t>(C0PadEn), static_cast<uint8_t>(winoPostEn),                                          \
            static_cast<uint8_t>(broadcastEn), static_cast<uint8_t>(nZ2DnEn));                                        \
        FixpipeUbPv(dstAddr, srcAddr, sid, nSize, mSize, loopDstStride, loopSrcStride, dualDstCtl, subBlockId,        \
            clipReluPre, unitFlagCtl, quantPre, reluPre, false, NZ2NDEn, 0, 0, false, false, 0, false, false, false,  \
            false, false, nZ2DnEn, PVMemScope::UB);                                                                   \
    }                                                                                                                 \
    void copy_matrix_cc_to_ub(__gm__ DST_TYPE* dstAddr, __cc__ SRC_TYPE* srcAddr, uint16_t nSize,                     \
        uint16_t mSize, uint32_t loopDstStride, uint16_t loopSrcStride, uint8_t dualDstCtl, bool subBlockId,          \
        uint8_t clipReluPre, uint8_t unitFlagCtl, uint64_t quantPre, uint8_t reluPre, bool splitEn, bool NZ2NDEn,     \
        uint64_t quantPost, uint8_t reluPost, bool clipReluPost, bool loopEnhanceEn, uint8_t eltwiseOp,               \
        bool eltwiseAntqEn, bool loopEnhanceMergeEn, bool C0PadEn, bool winoPostEn, bool broadcastEn, bool nZ2DnEn)   \
    {                                                                                                                 \
        ASCENDC_LOG(ASCENDC_LOG_DEBUG,                                                                                \
            "%s((__ubuf__ %s*)dstAddr, (__cc__ %s*)srcAddr, nSize=%hu, mSize=%hu, "                                   \
            "loopDstStride=%u, loopSrcStride=%hu, dualDstCtl=%hhu, subBlockId=%hhu, clipReluPre=%hhu, "               \
            "unitFlagCtl=%hhu, quantPre=%lu, reluPre=%hhu, splitEn=%hhu, NZ2NDEn=%hhu, quantPost=%lu, "               \
            "reluPost=%hhu, clipReluPost=%hhu, loopEnhanceEn=%hhu, eltwiseOp=%hhu, eltwiseAntqEn=%hhu, "              \
            "loopEnhanceMergeEn=%hhu, C0PadEn=%hhu, winoPostEn=%hhu, broadcastEn=%hhu, nZ2DnEn=%hhu);",               \
            __func__, #DST_TYPE, #SRC_TYPE, nSize, mSize, loopDstStride, loopSrcStride, dualDstCtl,                   \
            static_cast<uint8_t>(subBlockId), clipReluPre, unitFlagCtl, quantPre, reluPre,                            \
            static_cast<uint8_t>(splitEn), static_cast<uint8_t>(NZ2NDEn), quantPost,                                  \
            reluPost, clipReluPost, static_cast<uint8_t>(loopEnhanceEn), eltwiseOp,                                   \
            static_cast<uint8_t>(eltwiseAntqEn), static_cast<uint8_t>(loopEnhanceMergeEn),                            \
            static_cast<uint8_t>(C0PadEn), static_cast<uint8_t>(winoPostEn),                                          \
            static_cast<uint8_t>(broadcastEn), static_cast<uint8_t>(nZ2DnEn));                                        \
        FixpipeUbPv(dstAddr, srcAddr, 0, nSize, mSize, loopDstStride, loopSrcStride, dualDstCtl, subBlockId,          \
            clipReluPre, unitFlagCtl, quantPre, reluPre, false, NZ2NDEn, 0, 0, false, false, 0, false, false, false,  \
            false, false, nZ2DnEn, PVMemScope::UB);                                                                   \
    }
REGISTER_COPY_MATRIX_CC_TO_UB(float, float);
REGISTER_COPY_MATRIX_CC_TO_UB(half, float);
REGISTER_COPY_MATRIX_CC_TO_UB(bfloat16_t, float);
REGISTER_COPY_MATRIX_CC_TO_UB(int8_t, float);
REGISTER_COPY_MATRIX_CC_TO_UB(uint8_t, float);
REGISTER_COPY_MATRIX_CC_TO_UB(int32_t, int32_t);
REGISTER_COPY_MATRIX_CC_TO_UB(half, int32_t);
REGISTER_COPY_MATRIX_CC_TO_UB(int8_t, int32_t);
REGISTER_COPY_MATRIX_CC_TO_UB(uint8_t, int32_t);
REGISTER_COPY_MATRIX_CC_TO_UB(bfloat16_t, int32_t);
REGISTER_COPY_MATRIX_CC_TO_UB(fp8_e4m3fn_t, float);
REGISTER_COPY_MATRIX_CC_TO_UB(hifloat8_t, float);

void set_loop3_para(uint64_t sprLoop3Para)
{
    AscendC::ModelFactory::Instance().SetSprLoop3Para(sprLoop3Para);
    ASCENDC_LOG(ASCENDC_LOG_DEBUG, "set_loop3_para(%lu);", sprLoop3Para);
}

void set_channel_para(uint64_t sprChannelPara)
{
    AscendC::ModelFactory::Instance().SetSprChannelPara(sprChannelPara);
    ASCENDC_LOG(ASCENDC_LOG_DEBUG, "set_channel_para(%lu);", sprChannelPara);
}
#else
#define REGISTER_COPY_MATRIX_CC_TO_CBUF(DST_TYPE, SRC_TYPE)                                                         \
    void copy_matrix_cc_to_cbuf(__cbuf__ DST_TYPE* dst, __cc__ SRC_TYPE* src, uint8_t sid, uint16_t nSize,          \
        uint16_t mSize, uint32_t dstStrideDstD, uint16_t srcStride, uint8_t clipReluPre, uint8_t unitFlagMode,      \
        QuantMode_t quantPre, uint8_t reluPre, bool channelSplit, bool nZ2NdEn, bool c0PadEn)                       \
    {                                                                                                               \
        ASCENDC_LOG(ASCENDC_LOG_DEBUG,                                                                              \
            "%s((__cbuf__ %s*)dst, (__cc__ %s*)src, sid=%hhu, nSize=%hu, mSize=%hu, "                               \
            "dstStrideDstD=%u, srcStride=%hu, unitFlagMode=%hhu, clipReluPre=%hhu, "                                \
            "quantPre=%hhu, reluPre=%hhu, channelSplit=%hhu, nZ2NdEn=%hhu, c0PadEn=%hhu);",                         \
            __func__, #DST_TYPE, #SRC_TYPE, sid, nSize, mSize, dstStrideDstD, srcStride, clipReluPre, unitFlagMode, \
            static_cast<uint8_t>(quantPre), static_cast<uint8_t>(reluPre), static_cast<uint8_t>(channelSplit),      \
            static_cast<uint8_t>(nZ2NdEn), static_cast<uint8_t>(c0PadEn));                                          \
        FixpipePv(dst, src, sid, nSize, mSize, dstStrideDstD, srcStride, unitFlagMode, quantPre, reluPre,           \
                  channelSplit, nZ2NdEn, PVMemScope::L1);                                                           \
    }
REGISTER_COPY_MATRIX_CC_TO_CBUF(half, float);
REGISTER_COPY_MATRIX_CC_TO_CBUF(float, float);
REGISTER_COPY_MATRIX_CC_TO_CBUF(half, int32_t);
REGISTER_COPY_MATRIX_CC_TO_CBUF(int32_t, int32_t);
REGISTER_COPY_MATRIX_CC_TO_CBUF(bfloat16_t, float);
REGISTER_COPY_MATRIX_CC_TO_CBUF(int8_t, float);
REGISTER_COPY_MATRIX_CC_TO_CBUF(uint8_t, float);
REGISTER_COPY_MATRIX_CC_TO_CBUF(int8_t, int32_t);
REGISTER_COPY_MATRIX_CC_TO_CBUF(uint8_t, int32_t);

#define REGISTER_COPY_MATRIX_CC_TO_GM(DST_TYPE, SRC_TYPE)                                                              \
    void copy_matrix_cc_to_gm(__gm__ DST_TYPE* dst, __cc__ SRC_TYPE* src, uint8_t sid, uint16_t nSize, uint16_t mSize, \
        uint32_t dstStrideDstD, uint16_t srcStride, uint8_t clipReluPre, uint8_t unitFlagMode, QuantMode_t quantPre,   \
        uint8_t reluPre, bool channelSplit, bool nZ2NdEn, bool c0PadEn)                                                \
    {                                                                                                                  \
        (void)clipReluPre;                                                                                             \
        (void)c0PadEn;                                                                                                 \
        ASCENDC_LOG(ASCENDC_LOG_DEBUG,                                                                                 \
            "%s((__gm__ %s*)dst, (__cc__ %s*)src, sid=%hhu, nSize=%hu, mSize=%hu, "                                    \
            "dstStrideDstD=%u, srcStride=%hu, unitFlagMode=%hhu, "                                                     \
            "quantPre=%hhu, reluPre=%hhu, channelSplit=%hhu, nZ2NdEn=%hhu);",                                          \
            __func__, #DST_TYPE, #SRC_TYPE, sid, nSize, mSize, dstStrideDstD, srcStride, unitFlagMode,                 \
            static_cast<uint8_t>(quantPre), static_cast<uint8_t>(reluPre), static_cast<uint8_t>(channelSplit),         \
            static_cast<uint8_t>(nZ2NdEn));                                                                            \
        FixpipePv(dst, src, sid, nSize, mSize, dstStrideDstD, srcStride, unitFlagMode, quantPre, reluPre,              \
                  channelSplit, nZ2NdEn, PVMemScope::OUT);                                                             \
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

#if defined (__NPU_ARCH__) && (__NPU_ARCH__ == 3002 || __NPU_ARCH__ == 3003)
template <typename DstT, typename SrcT>
void FixpipePvExt(DstT* dst, SrcT* src, uint8_t sid, uint16_t nSize, uint16_t mSize, uint32_t dstStride,
    uint16_t srcStride, uint8_t clipReluPre, uint8_t unitFlagMode, QuantMode_t quantPre, uint8_t reluPre,
    bool channelSplit, bool nZ2NdEn, uint8_t elewiseOp, PVMemScope dstScope)
{
    uint64_t srcLen = 0;
    uint64_t dstLen = 0;
    FixpipeCompute<DstT, SrcT>(nSize, mSize, dstStride, srcStride, channelSplit, nZ2NdEn, srcLen, dstLen);

    uint8_t srcType = InferSrcType<SrcT>();
    uint8_t dstPos = InferDstPos(dstScope);

    encoding::FixL0cToDstEncoding encoding(srcType, dstPos, sid, nSize, mSize, dstStride, srcStride, quantPre, reluPre,
        nZ2NdEn, unitFlagMode, channelSplit, clipReluPre, elewiseOp);

    uint64_t readMemAddr = 0;
    uint64_t writeMemAddr = 0;
    uint64_t deqTensorMemAddr = 0;
    uint64_t eltSrcPara = ModelFactory::Instance().GetFixPipeAddr();
    uint64_t l1BaseAddr = 0;
    uint64_t c0ChannelStride = eltSrcPara & 0xff;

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
        { "FIX_CLIP_RELU", ModelFactory::Instance().GetClipReluPre() },
        { "FIXP_ADDR", l1BaseAddr | c0ChannelStride},
    };

    ModelFactory& modelFactory = ModelFactory::Instance();
    modelFactory.SetSubCoreId(0);
    modelFactory.SetGPRRegisters(gprRegPairList);
    modelFactory.SetSPRRegisters(sprRegPairList);
    modelFactory.SetInput(writeMemAddr, PVMemScope::L0C, src, srcLen);
    modelFactory.SetInput(readMemAddr, dstScope, dst, dstLen);

    if (elewiseOp == ELE_WISE_ADD || elewiseOp == ELE_WISE_SUB) {
        uint64_t eltBaseAddr = ModelFactory::Instance().GetEleSrcParaAddr();
        modelFactory.SetInput(l1BaseAddr, PVMemScope::L1, reinterpret_cast<void*>(eltBaseAddr), mSize * nSize * sizeof(half));
    }
    modelFactory.Run(encoding.instrValue);
    if (dstScope == PVMemScope::OUT) {
        FixpipeGetOutput(dst, nSize, mSize, dstStride, channelSplit, nZ2NdEn);
    } else {
        modelFactory.GetOutput(readMemAddr, dstScope, dst, dstLen);
    }
}

#define REGISTER_COPY_MATRIX_CC_TO_GM_EXT(DST_TYPE, SRC_TYPE)                                                                 \
    void copy_matrix_cc_to_gm(__gm__ DST_TYPE* dst, __cc__ SRC_TYPE* src, uint8_t sid, uint16_t nSize, uint16_t mSize,        \
        uint32_t dstStrideDstD, uint16_t srcStride, uint8_t clipReluPre, uint8_t unitFlagMode, QuantMode_t quantPre,          \
        uint8_t reluPre, bool channelSplit, bool nZ2NdEn, QuantMode_post quantPost, uint8_t reluPost,                         \
        bool clipReluPost, uint8_t eltwiseOp, uint8_t elewiseAntqCfg, bool c0PadEn)                                           \
    {                                                                                                                         \
        (void)quantPost;                                                                                                      \
        (void)reluPost;                                                                                                       \
        (void)clipReluPost;                                                                                                   \
        (void)elewiseAntqCfg;                                                                                                 \
        (void)c0PadEn;                                                                                                        \
        ASCENDC_LOG(ASCENDC_LOG_DEBUG,                                                                                        \
            "%s((__gm__ %s*)dst, (__cc__ %s*)src, sid=%hhu, nSize=%hu, mSize=%hu, "                                           \
            "dstStrideDstD=%u, srcStride=%hu, unitFlagMode=%hhu, clipReluPre=%hhu, "                                          \
            "quantPre=%hhu, reluPre=%hhu, channelSplit=%hhu, nZ2NdEn=%hhu, eltwiseOp=%hhu);",                                 \
            __func__, #DST_TYPE, #SRC_TYPE, sid, nSize, mSize, dstStrideDstD, srcStride, unitFlagMode, clipReluPre,           \
            static_cast<uint8_t>(quantPre), static_cast<uint8_t>(reluPre), static_cast<uint8_t>(channelSplit),                \
            static_cast<uint8_t>(nZ2NdEn), eltwiseOp);                                                                        \
        FixpipePvExt(dst, src, sid, nSize, mSize, dstStrideDstD, srcStride, clipReluPre, unitFlagMode, quantPre,              \
            reluPre, channelSplit, nZ2NdEn, eltwiseOp, PVMemScope::OUT);                                                      \
    }
REGISTER_COPY_MATRIX_CC_TO_GM_EXT(float, float);
REGISTER_COPY_MATRIX_CC_TO_GM_EXT(half, float);
REGISTER_COPY_MATRIX_CC_TO_GM_EXT(bfloat16_t, float);
REGISTER_COPY_MATRIX_CC_TO_GM_EXT(int32_t, int32_t);
REGISTER_COPY_MATRIX_CC_TO_GM_EXT(half, int32_t);
REGISTER_COPY_MATRIX_CC_TO_GM_EXT(int8_t, float);
REGISTER_COPY_MATRIX_CC_TO_GM_EXT(uint8_t, float);
REGISTER_COPY_MATRIX_CC_TO_GM_EXT(int8_t, int32_t);
REGISTER_COPY_MATRIX_CC_TO_GM_EXT(uint8_t, int32_t);
#endif

#if defined (__NPU_ARCH__) && (__NPU_ARCH__ == 3003)
template <typename DstT>
void FixpipeV300GenGetOutput(DstT* dst, uint16_t nSize, uint16_t mSize, uint32_t dstStride, bool nZ2NdEn)
{
    uint64_t ndPara = ModelFactory::Instance().GetSprLoop3Para();
    uint16_t ndNum = ndPara & 0xFFFF;
    // ND_PARA[47:32] in unit of elements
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
        uint32_t burst = (nSize + BLOCK_CUBE - 1) / BLOCK_CUBE;
        uint32_t burstLen = mSize * BLOCK_CUBE * sizeof(DstT);
        for (uint32_t i = 0; i < burst; ++i) {
            // in unit of byte
            uint32_t offset = i * dstStride * sizeof(DstT);
            ModelFactory::Instance().GetOutput(readMemAddr + offset, PVMemScope::OUT,
                static_cast<void*>(dst + offset / sizeof(DstT)), burstLen);
        }
    }
}
 
template<typename DstT, typename SrcT>
void FixpipeV300GenPv(DstT* dst, SrcT* src, uint8_t sid, uint16_t nSize, uint16_t mSize, \
    uint32_t dstStride, uint16_t srcStride, uint8_t clipReluPre, uint8_t unitFlagMode, uint64_t QuantPre, \
    uint8_t reluPre, bool channelSplit, bool NZ2ND_EN, uint64_t quantPost, uint8_t reluPost, bool clipReluPost, \
    bool LoopEnhanceEN, uint8_t eltwiseOP, uint8_t eltwiseAntqEn, bool MergeEN, bool c0PadEN, \
    bool winoPostEN, PVMemScope dstScope)
{
    uint16_t cburstNum = (nSize + BLOCK_CUBE - 1) / BLOCK_CUBE;
    uint64_t ndPara = ModelFactory::Instance().GetSprLoop3Para();
    uint16_t ndNum = ndPara & 0xFFFF;
    uint16_t loop3SrcStride = (ndPara & 0xFFFF0000) >> 16;     // ND_PARA[31:16] in unit of C0_size
    uint16_t loop3DstStride = (ndPara & 0xFFFF00000000) >> 32; // ND_PARA[47:32] in unit of elements
    uint64_t srcLen = 0;
    uint64_t dstLen = 0;
    if (NZ2ND_EN) {
        // loop3_src_stride in unit of C0_size
        srcLen = ((ndNum - 1) * loop3SrcStride + cburstNum * srcStride) * BLOCK_CUBE * sizeof(SrcT);
        // in unit of element Loop2_dst_stride
        dstLen = ((ndNum - 1) * loop3DstStride + (mSize - 1) * dstStride + nSize) * sizeof(DstT);
    } else {
        srcLen = (mSize + (cburstNum - 1) * srcStride) * BLOCK_CUBE * sizeof(SrcT);
        dstLen = mSize * BLOCK_CUBE * sizeof(DstT) + (cburstNum - 1) * dstStride * sizeof(DstT);
    }
    uint8_t srcType = InferSrcType<SrcT>();
    uint8_t dstPos = InferDstPos(dstScope);
 
    encoding::FixL0cToDstEncodingV300Gen encoding(srcType, dstPos, sid, nSize, mSize, dstStride, srcStride,
    clipReluPre, unitFlagMode, QuantPre, reluPre, channelSplit, NZ2ND_EN, quantPost, reluPost, clipReluPost,
    LoopEnhanceEN, eltwiseOP, eltwiseAntqEn, MergeEN, c0PadEN, winoPostEN);
 
    uint64_t readMemAddr = 0;
    uint64_t writeMemAddr = 0;
    uint64_t deqTensorMemAddr = 0;
    uint64_t eltWiseTensorMemAddr = 0;

    uint64_t eltWiseConfig = ModelFactory::Instance().GetSprEltSrcPara() & 0xFFFF;
 
    GPRRegPairList gprRegPairList {
        { static_cast<uint64_t>(encoding.xd), readMemAddr },
        { static_cast<uint64_t>(encoding.xn), writeMemAddr },
        { static_cast<uint64_t>(encoding.xm), encoding.xmValue },
        { static_cast<uint64_t>(encoding.xt), encoding.xtValue },
    };
 
    SPRRegPairList sprRegPairList {
        { "FPC", deqTensorMemAddr },
        { "QUANT_PRE", ModelFactory::Instance().GetSprQuantPre() },
        { "RELU_ALPHA", ModelFactory::Instance().GetSprReluAlpha() },
        { "QUANT_POST", ModelFactory::Instance().GetSprQuantPost() },
        { "FIX_CLIP_RELU", ModelFactory::Instance().GetSprFixClipRelu() },
        { "LOOP3_PARA", ModelFactory::Instance().GetSprLoop3Para() },
        { "LOOP4_PARA", ModelFactory::Instance().GetSprLOOP4_PARA() },
        { "CHANNEL_PARA", ModelFactory::Instance().GetSprChannelPara() },
        { "ELT_ANTIQ_PARA", ModelFactory::Instance().GetSprEltAntiqPara() },
        { "ELT_SRC_PARA", eltWiseConfig }
    };
 
    ModelFactory& modelFactory = ModelFactory::Instance();
    modelFactory.SetSubCoreId(0);
    modelFactory.SetGPRRegisters(gprRegPairList);
    modelFactory.SetSPRRegisters(sprRegPairList);
    modelFactory.SetInput(writeMemAddr, PVMemScope::L0C, src, srcLen);
    modelFactory.SetInput(readMemAddr, dstScope, dst, dstLen);
    if (modelFactory.eltWiseTensor_ != nullptr) {
        modelFactory.SetInput(eltWiseTensorMemAddr, PVMemScope::L1, modelFactory.eltWiseTensor_, nSize * mSize * B64_BYTE_SIZE);
    }
    if ((QuantPre == QuantMode_t::VDEQF16 || QuantPre == QuantMode_t::VQF322B8_PRE || QuantPre == QuantMode_t::VREQ8) &&
        (modelFactory.deqTensor_ != nullptr)) {
        modelFactory.SetInput(deqTensorMemAddr, PVMemScope::FB, modelFactory.deqTensor_, nSize * B64_BYTE_SIZE);
    }
    modelFactory.Run(encoding.instrValue);
    if (dstScope == PVMemScope::OUT) {
        FixpipeV300GenGetOutput(dst, nSize, mSize, dstStride, NZ2ND_EN);
    } else {
        modelFactory.GetOutput(readMemAddr, dstScope, dst, dstLen);
    }
}

#define REGISTER_COPY_MATRIX_CC_TO_GM_300(DST_TYPE, SRC_TYPE)                                                                   \
void copy_matrix_cc_to_gm(__gm__ DST_TYPE* dst, __cc__ SRC_TYPE* src, int sid, const uint16_t& NSize, const uint16_t& MSize,    \
    const uint32_t& dstStride_dst_D, const uint16_t& srcStride, const uint8_t clip_relu_pre,                                    \
    const uint8_t& UnitFlagMode, const QuantMode_t& QuantPRE,                                                                   \
    const ReluMode_t& ReLUPRE, const bool& channelSplit,                                                                        \
    const bool& NZ2ND_EN, const QuantMode_post& quant_post,                                                                     \
    const ReluMode_t& relu_post, const bool clip_relu_post,                                                                     \
    const bool& LoopEnhance_EN, const uint8_t eltwiseOP, const uint8_t& antq_mode,                                              \
    const bool& LoopEnhance_Merge_EN, const bool& C0_Pad_EN,                                                                    \
    const bool& WINO_POST_EN)                                                                                                   \
{                                                                                                                               \
    FixpipeV300GenPv(dst, src, sid, NSize, MSize, dstStride_dst_D, srcStride, clip_relu_pre, UnitFlagMode,                      \
    QuantPRE, ReLUPRE, channelSplit, NZ2ND_EN, quant_post, relu_post, clip_relu_post, LoopEnhance_EN, eltwiseOP,                \
    antq_mode, LoopEnhance_Merge_EN, C0_Pad_EN, WINO_POST_EN, PVMemScope::OUT);                                                 \
}

REGISTER_COPY_MATRIX_CC_TO_GM_300(half, half);

#endif

#define REGISTER_COPY_MATRIX_CC_TO_UB(DST_TYPE, SRC_TYPE)                                                              \
    void copy_matrix_cc_to_ub(__ubuf__ DST_TYPE* dst, __cc__ SRC_TYPE* src, uint8_t sid, uint16_t nSize,               \
        uint16_t mSize, uint32_t dstStrideDstD, uint16_t srcStride, uint8_t clipReluPre, uint8_t unitFlagMode,         \
        QuantMode_t quantPre, uint8_t reluPre, bool channelSplit, bool nZ2NdEn, bool c0PadEn)                          \
    {                                                                                                                  \
        (void)clipReluPre;                                                                                             \
        (void)c0PadEn;                                                                                                 \
        ASCENDC_LOG(ASCENDC_LOG_DEBUG,                                                                                 \
            "%s((__ubuf__ %s*)dst, (__cc__ %s*)src, sid=%hhu, nSize=%hu, mSize=%hu, "                                  \
            "dstStrideDstD=%u, srcStride=%hu, unitFlagMode=%hhu, "                                                     \
            "quantPre=%hhu, reluPre=%hhu, channelSplit=%hhu, nZ2NdEn=%hhu);",                                          \
            __func__, #DST_TYPE, #SRC_TYPE, sid, nSize, mSize, dstStrideDstD, srcStride, unitFlagMode,                 \
            static_cast<uint8_t>(quantPre), static_cast<uint8_t>(reluPre), static_cast<uint8_t>(channelSplit),         \
            static_cast<uint8_t>(nZ2NdEn));                                                                            \
        FixpipePv(dst, src, sid, nSize, mSize, dstStrideDstD, srcStride, unitFlagMode, quantPre, reluPre,              \
            channelSplit, nZ2NdEn,PVMemScope::UB);                                                                     \
    }
REGISTER_COPY_MATRIX_CC_TO_UB(float, float);
REGISTER_COPY_MATRIX_CC_TO_UB(half, float);
REGISTER_COPY_MATRIX_CC_TO_UB(bfloat16_t, float);
REGISTER_COPY_MATRIX_CC_TO_UB(half, int32_t);
REGISTER_COPY_MATRIX_CC_TO_UB(int32_t, int32_t);
REGISTER_COPY_MATRIX_CC_TO_UB(int8_t, float);
REGISTER_COPY_MATRIX_CC_TO_UB(uint8_t, float);
REGISTER_COPY_MATRIX_CC_TO_UB(int8_t, int32_t);
REGISTER_COPY_MATRIX_CC_TO_UB(uint8_t, int32_t);

void set_loop3_para(uint64_t config)
{
    AscendC::ModelFactory::Instance().SetSprNdPara(config);
    ASCENDC_LOG(ASCENDC_LOG_DEBUG, "set_loop3_para(%lu);", config);
}
#endif

/* **************************************************************************************************
 + * register dcci cce instructions                                             *
 + * ************************************************************************************************* */
// the ubuf is not written. If it is written, a duplicate definition will be reported.
void dcci(__gm__ void* dst, uint64_t entire, uint64_t type)
{
    (void)dst;
    ASCENDC_LOG(ASCENDC_LOG_DEBUG, "%s((__gm__ void*)dst, entire=%lu, type=%lu);", __func__, entire, type);
}

void dcci(__gm__ void* dst, uint64_t entire)
{
    (void)dst;
    ASCENDC_LOG(ASCENDC_LOG_DEBUG, "%s((__gm__ void*)dst, entire=%lu);", __func__, entire);
}

void dci()
{
    ASCENDC_LOG(ASCENDC_LOG_DEBUG, "%s();", __func__);
}
} // namespace AscendC
