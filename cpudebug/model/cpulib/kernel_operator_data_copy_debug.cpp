/**
* Copyright (c) 2025 Huawei Technologies Co., Ltd.
* This program is free software, you can redistribute it and/or modify it under the terms and conditions of
* CANN Open Software License Agreement Version 2.0 (the "License").
* Please refer to the License for details. You may not use this file except in compliance with the License.
* THIS SOFTWARE IS PROVIDED ON AN "AS IS" BASIS, WITHOUT WARRANTIES OF ANY KIND, EITHER EXPRESS OR IMPLIED,
* INCLUDING BUT NOT LIMITED TO NON-INFRINGEMENT, MERCHANTABILITY, OR FITNESS FOR A PARTICULAR PURPOSE.
* See LICENSE in the root of the software repository for the full text of the License.
*/

/*!
 * \file kernel_operator_data_copy_debug.cpp
 * \brief
 */
#include "kernel_utils.h"
#include "encoding/instr_encoding.h"
#include "model/model_factory.h"
#include "ascendc_log.h"
#include "kernel_process_lock.h"

namespace AscendC {
const std::map<PVMemScope, std::string> SCOPE_MAP {
  {PVMemScope::OUT, "OUT"}, {PVMemScope::L1, "L1"}, {PVMemScope::L0A, "L0A"},
      {PVMemScope::L0B, "L0B"}, {PVMemScope::L0C, "L0C"},
      {PVMemScope::UB, "UB"},
#if defined (__NPU_ARCH__) && ((__NPU_ARCH__ == 2201) || (__NPU_ARCH__ == 3002) ||                       \
     (__NPU_ARCH__ == 3102) || (__NPU_ARCH__ == 3101) || (__NPU_ARCH__ == 5102))
      {PVMemScope::BT, "BT"}, {PVMemScope::FB, "FB"},
#endif
};

#if defined (__NPU_ARCH__) && __NPU_ARCH__ == 2201
const std::set<PVMemScope> ATOMIC_SUPPORT_SET {
    PVMemScope::UB, PVMemScope::L1, PVMemScope::L0C
};
#endif
#if defined (__NPU_ARCH__) && __NPU_ARCH__ == 2002
const std::set<PVMemScope> ATOMIC_SUPPORT_SET {
    PVMemScope::UB
};
#endif

#if defined (__NPU_ARCH__) && ((__NPU_ARCH__ == 2201) || (__NPU_ARCH__ == 3002) ||                       \
     (__NPU_ARCH__ == 3102) || (__NPU_ARCH__ == 3101) || (__NPU_ARCH__ == 5102) ||                       \
     (__NPU_ARCH__ == 3003) || (__NPU_ARCH__ == 3103) || (__NPU_ARCH__ == 3113)) 
bool g_isSetPad = false;
uint64_t g_padValue = 0;
#endif // ((__NPU_ARCH__ == 2201) || (__NPU_ARCH__ == 3002) || (__NPU_ARCH__ ==
       // 3102) || (__NPU_ARCH__ == 3101)) || (__NPU_ARCH__ == 5102)

// set atomic add function
bool g_isAtomic = false;
AtomicType g_atomicType = SUM;

#ifdef ASCENDC_CPU_DEBUG
#if defined (__NPU_ARCH__) && __NPU_ARCH__ == 1001
void set_atomic_none()
{
    g_isAtomic = false;
    ASCENDC_LOG(ASCENDC_LOG_DEBUG, "%s();", __func__);
}

void set_atomic_f32()
{
    g_isAtomic = true;
}

void set_atomic_f16()
{
    g_isAtomic = true;
}
#endif // __NPU_ARCH__ == 1001
#if defined (__NPU_ARCH__) && ((__NPU_ARCH__ == 2201) || (__NPU_ARCH__ == 3002) ||                       \
     (__NPU_ARCH__ == 3102) || (__NPU_ARCH__ == 3101) || (__NPU_ARCH__ == 5102))
void set_atomic_add()
{
    g_isAtomic = true;
    g_atomicType = SUM;
}

void set_atomic_max()
{
    g_isAtomic = true;
    g_atomicType = MAX;
}
void set_atomic_min()
{
    g_isAtomic = true;
    g_atomicType = MIN;
}
#endif // ((__NPU_ARCH__ == 2201) || (__NPU_ARCH__ == 3002) || (__NPU_ARCH__ ==
       // 3102) || (__NPU_ARCH__ == 3101)) || (__NPU_ARCH__ == 5102)
#endif // ASCENDC_CPU_DEBUG

// get unit of dst src busrt length, unit is byte
uint16_t GetBurstLenUnit(std::string srcDstId, bool isConv, bool isSrc)
{
    uint16_t burstLenUnit = 0;
    auto burstLenUnitMap = isSrc ? ConstDefiner::Instance().srcBurstLenUnitMap :
        ConstDefiner::Instance().dstBurstLenUnitMap;
    if (burstLenUnitMap.find(srcDstId) != burstLenUnitMap.end()) {
        burstLenUnit = burstLenUnitMap.at(srcDstId);
        if (isConv) {
            burstLenUnit /= HALF_FACTOR;
        }
    } else {
        burstLenUnit = DEFAULT_C0_SIZE;
    }
    return burstLenUnit;
}

// get unit of dst src stride, unit is byte
uint16_t GetStrideUnit(std::string srcDstId, bool isSrc)
{
    auto strideUnitMap = isSrc ? ConstDefiner::Instance().srcStrideUnitMap :
        ConstDefiner::Instance().dstStrideUnitMap;
    if (strideUnitMap.find(srcDstId) != strideUnitMap.end()) {
        return strideUnitMap.at(srcDstId);
    }
    return DEFAULT_C0_SIZE;
}

std::string GetSrcIDString(PVMemScope srcScope, std::string srcType, uint32_t srcTypeBitSize, BlockMode blockMode)
{
    std::string srcIDString = "";
    if ((srcScope == PVMemScope::UB) || (srcScope == PVMemScope::L1) || (srcScope == PVMemScope::OUT)) {
        srcIDString += SCOPE_MAP.at(srcScope);
    } else if ((srcType == "float" || srcType == "half") && (blockMode == BlockMode::BLOCK_MODE_DEPTHWISE)) {
        srcIDString += SCOPE_MAP.at(srcScope) + ConstDefiner::Instance().blockModeMap.at(blockMode) + "f" +
            std::to_string(srcTypeBitSize);
    } else {
        srcIDString += SCOPE_MAP.at(srcScope) + ConstDefiner::Instance().blockModeMap.at(blockMode) +
            std::to_string(srcTypeBitSize);
    }
    return srcIDString;
}

std::string GetDstIDString(PVMemScope dstScope, uint32_t dstTypeBitSize, BlockMode blockMode)
{
    std::string dstIDString = "";
#if defined (__NPU_ARCH__) && ((__NPU_ARCH__ == 2201) || (__NPU_ARCH__ == 3002) ||                       \
     (__NPU_ARCH__ == 3102) || (__NPU_ARCH__ == 3101) || (__NPU_ARCH__ == 5102))
    if ((dstScope == PVMemScope::UB) || (dstScope == PVMemScope::L1) || (dstScope == PVMemScope::OUT) ||
        (dstScope == PVMemScope::BT) || (dstScope == PVMemScope::FB)) {
#else
    if ((dstScope == PVMemScope::UB) || (dstScope == PVMemScope::L1) || (dstScope == PVMemScope::OUT)) {
#endif
        dstIDString += SCOPE_MAP.at(dstScope);
    } else {
        dstIDString += SCOPE_MAP.at(dstScope) + ConstDefiner::Instance().blockModeMap.at(blockMode) +
            std::to_string(dstTypeBitSize);
    }
    return dstIDString;
}

bool IsConv(uint32_t dstTypeBitSize, uint32_t srcTypeBitSize, ConvRelu_t crMode)
{
    return (crMode != ConvRelu_t::CRMODE_NONE) && (crMode != ConvRelu_t::CRMODE_NONE_RELU) &&
        (srcTypeBitSize != dstTypeBitSize);
}

uint64_t InitWriteMemAddr(PVMemScope dstScope, PVMemScope srcScope, uint64_t dstLen)
{
    uint64_t writeMemAddr = 0;
    // same scope, need to separate memaddr
    if ((dstScope == PVMemScope::UB) && (srcScope == PVMemScope::UB)) {
        writeMemAddr = dstLen;
    }
    return writeMemAddr;
}

uint64_t InitDeqTensorMemAddr(PVMemScope dstScope, PVMemScope srcScope, uint64_t srcLen, uint64_t dstLen)
{
    uint64_t deqTensorMemAddr = 0;
    // deq tensor scope should be ub, so move deq tensor after dst or src
    if (dstScope == PVMemScope::UB) {
        deqTensorMemAddr += dstLen;
    }
    if (srcScope == PVMemScope::UB) {
        deqTensorMemAddr += srcLen;
    }
    deqTensorMemAddr = DivCeil(deqTensorMemAddr, ONE_BLK_SIZE) * ONE_BLK_SIZE;
    return deqTensorMemAddr;
}

GPRRegPairList InitGprRegPairList(encoding::DataCopyCubeEncoding encoding, uint64_t readMemAddr, uint64_t writeMemAddr)
{
    GPRRegPairList gprRegPairList {
        { static_cast<uint64_t>(encoding.xd), readMemAddr },
        { static_cast<uint64_t>(encoding.xn), writeMemAddr },
        { static_cast<uint64_t>(encoding.xm), encoding.xmValue },
    };
    return gprRegPairList;
}

SPRRegPairList InitSprRegPairList(ModelFactory& modelFactory, ConvRelu_t crMode, uint64_t deqTensorMemAddr)
{
    uint64_t deqScale = modelFactory.GetSprDeqScale();
    if (crMode == ConvRelu_t::CRMODE_S32toF16_DEQSCALE_SPR ||
        crMode == ConvRelu_t::CRMODE_DEQSCALE_VDEQ16 || crMode == ConvRelu_t::CRMODE_DEQSCALE_VDEQ8) {
        uint64_t doRelu = deqScale & (static_cast<uint64_t>(1) << static_cast<uint64_t>(15));
        deqScale = (deqTensorMemAddr >> 5) | doRelu; // >> 5 means in uint of 32 bytes
    }
    SPRRegPairList sprRegPairList {
        { "DEQSCALE", deqScale },
        { "LRELU_ALPHA", modelFactory.GetLreluAlpha() },
    };
    return sprRegPairList;
}
// ConvRelu_t::CRMODE_NONE, pad_t::PAD_NONE, 0
void DataCopyCompute(void* dst, void* src, uint8_t sid, uint16_t nBurst, uint16_t lenBurst, uint16_t dstStride,
    uint16_t srcStride, PVMemScope dstScope, PVMemScope srcScope, std::string srcType, uint32_t dstTypeBitSize,
    uint32_t srcTypeBitSize, BlockMode blockMode, ConvRelu_t crMode = ConvRelu_t::CRMODE_NONE,
    pad_t padMode = pad_t::PAD_NONE, uint32_t subCoreId = 1, uint8_t biasConvFlag = 0)
{
    std::string srcIDString = GetSrcIDString(srcScope, srcType, srcTypeBitSize, blockMode);
    uint8_t srcIDBits = AscendC::encoding::GlobalParams::Instance().dataCopySrcIDMap.at(srcIDString);
    std::string dstIDString = GetDstIDString(dstScope, dstTypeBitSize, blockMode);
    uint8_t dstIDBits = AscendC::encoding::GlobalParams::Instance().dataCopyDstIDMap.at(dstIDString);
    std::string srcDstId = srcIDString + dstIDString;
    bool isConv = IsConv(dstTypeBitSize, srcTypeBitSize, crMode);
    uint16_t dstBurstLenUnit = GetBurstLenUnit(srcDstId, ((dstScope == PVMemScope::UB) && isConv), false);
    uint16_t srcBurstLenUnit = GetBurstLenUnit(srcDstId, ((srcScope == PVMemScope::UB) && isConv), true);
    uint16_t dstStrideUnit = GetStrideUnit(srcDstId, false);
    uint16_t srcStrideUnit = GetStrideUnit(srcDstId, true);
    bool isOut2L1 = (dstScope == PVMemScope::L1) && (srcScope == PVMemScope::OUT);
    // for copy_cbuf_to_bt half->float
    if (biasConvFlag != 0) {
        dstBurstLenUnit = dstBurstLenUnit * sizeof(float) / sizeof(half);
    }
    // While sidStoreMode is 2, data are stored continuously in DataCopy(b32 -> b8),
    // so we need a quarter of the src memory rather than a half.
    if (srcTypeBitSize == sizeof(int32_t) && dstTypeBitSize == sizeof(int8_t) &&
        (crMode != ConvRelu_t::CRMODE_NONE) && (crMode != ConvRelu_t::CRMODE_NONE_RELU) && sid == 2) {
        dstBurstLenUnit /= HALF_FACTOR;
    }
    // unit byte
    uint64_t srcLen =
        static_cast<uint64_t>(nBurst) * lenBurst * srcBurstLenUnit + (nBurst - 1) * srcStride * srcStrideUnit;
    uint64_t dstLen =
        static_cast<uint64_t>(nBurst) * lenBurst * dstBurstLenUnit + (nBurst - 1) * dstStride * dstStrideUnit;
    uint64_t writeMemAddr = InitWriteMemAddr(dstScope, srcScope, dstLen);
    uint64_t readMemAddr = 0;
    uint64_t deqTensorMemAddr = InitDeqTensorMemAddr(dstScope, srcScope, srcLen, dstLen);
    encoding::DataCopyCubeEncoding encoding(srcIDBits, dstIDBits, padMode, crMode, sid, nBurst, lenBurst, srcStride,
        dstStride, isOut2L1);
    ModelFactory& modelFactory = ModelFactory::Instance();
    modelFactory.SetSubCoreId(subCoreId);
    // Inline Reduce operate address should be aligned according to dtype
#if defined (__NPU_ARCH__) && (__NPU_ARCH__ == 2201 || __NPU_ARCH__ == 2002)
    ASCENDC_ASSERT(
        (dstScope != PVMemScope::OUT || ATOMIC_SUPPORT_SET.count(srcScope) == 0 || modelFactory.atomicDType_ == 0 ||
            (reinterpret_cast<uint64_t>(dst) - reinterpret_cast<uint64_t>(ConstDefiner::Instance().cpuGM)) %
                    modelFactory.atomicDType_ == 0),
        {
            KERNEL_LOG(KERNEL_ERROR,
                "MTE atomic operate addresses are not aligned! Size of Dtype is %lu.", modelFactory.atomicDType_);
            ProcessLock::GetProcessLock()->Unlock();
        });
#endif

    GPRRegPairList gprRegPairList = InitGprRegPairList(encoding, readMemAddr, writeMemAddr);
    SPRRegPairList sprRegPairList = InitSprRegPairList(modelFactory, crMode, deqTensorMemAddr);
    modelFactory.SetGPRRegisters(gprRegPairList);
    modelFactory.SetSPRRegisters(sprRegPairList);
    modelFactory.SetInput(writeMemAddr, srcScope, src, srcLen);
    modelFactory.SetInput(readMemAddr, dstScope, dst, dstLen);
    if ((crMode == ConvRelu_t::CRMODE_DEQSCALE_VDEQ16 || crMode == ConvRelu_t::CRMODE_DEQSCALE_VDEQ8) &&
        (modelFactory.deqTensor_ != nullptr)) {
        modelFactory.SetInput(deqTensorMemAddr, PVMemScope::UB, modelFactory.deqTensor_, srcLen);
    }
    if ((crMode == ConvRelu_t::CRMODE_S32toF16_DEQSCALE_SPR) && (modelFactory.deqTensor_ != nullptr)) {
        modelFactory.SetInput(deqTensorMemAddr, PVMemScope::UB, modelFactory.deqTensor_,
            FIXPIPE_DEQ_TENSOR_SIZE * B16_BYTE_SIZE);
    }
#if defined (__NPU_ARCH__) && ((__NPU_ARCH__ == 3101) || (__NPU_ARCH__ == 5102))
    uint32_t pipeID = 0;
    if (srcScope == PVMemScope::OUT) {
        pipeID = static_cast<uint32_t>(PvPipeType::MTE2);
    } else if (srcScope == PVMemScope::L1) {
        pipeID = static_cast<uint32_t>(PvPipeType::MTE1);
    } else if (srcScope == PVMemScope::L0C) {
        pipeID = static_cast<uint32_t>(PvPipeType::FIXP);
    } else if (srcScope == PVMemScope::UB) {
        if (dstScope == PVMemScope::UB) {
            pipeID = static_cast<uint32_t>(PvPipeType::VF_INST);
        } else {
            pipeID = static_cast<uint32_t>(PvPipeType::MTE3);
        }
    } else {
        ASCENDC_ASSERT((false), { KERNEL_LOG(KERNEL_ERROR, "srcScope error!"); });
    }
    modelFactory.RunWithPipeId(encoding.instrValue, pipeID);
#else
    modelFactory.Run(encoding.instrValue);
#endif

    // in multi thread cases, gm write should be precise
    if (dstScope == PVMemScope::OUT) {
        uint8_t* dstPtr = reinterpret_cast<uint8_t*>(dst);
        for (int i = 0; i < nBurst; ++i) {
            modelFactory.GetOutput(readMemAddr + i * (lenBurst * dstBurstLenUnit + dstStride * dstStrideUnit), dstScope,
                static_cast<void*>(dstPtr + i * (lenBurst * dstBurstLenUnit + dstStride * dstStrideUnit)),
                lenBurst * dstBurstLenUnit);
        }
    } else {
        modelFactory.GetOutput(readMemAddr, dstScope, dst, dstLen);
    }
}

#if defined (__NPU_ARCH__) && ((__NPU_ARCH__ == 3101) || (__NPU_ARCH__ == 5102))
template <typename T>
void DataCopyGM2L1DN2NZ(T *dst, T *src, uint8_t sid, uint64_t loop1SrcStride, uint8_t l2CacheCtl, uint16_t nValue,
    uint32_t dValue, uint64_t loop4SrcStride, bool smallc0En, PVMemScope dstScope, PVMemScope srcScope)
{
    uint64_t config = ModelFactory::Instance().GetMte2NZPara();
    uint64_t loop4DstStride = (config >> 48) & 0xffff; // MTE2_NZ_PARA[63:48]
    uint64_t loop3DstStride = (config >> 32) & 0xffff; // MTE2_NZ_PARA[47:32]
    uint64_t loop2DstStride = (config >> 16) & 0xffff; // MTE2_NZ_PARA[31:16]
    uint32_t dnNum = config & 0xffff;                  // MTE2_NZ_PARA[15:0]
    if (dnNum == 0) {
        return;
    }

    uint32_t elePerBlock = DEFAULT_C0_SIZE / sizeof(T);

    uint64_t srcLen = (dnNum - 1) * loop4SrcStride + nValue * sizeof(T) + (dValue-1) * loop1SrcStride;
    // c0size 32B
    uint64_t dstLen = (dnNum - 1) * loop4DstStride * DEFAULT_C0_SIZE + (nValue - 1) * loop2DstStride * DEFAULT_C0_SIZE +
        (DivCeil(dValue, elePerBlock) - 1) * loop3DstStride * DEFAULT_C0_SIZE + elePerBlock * sizeof(T);

    uint64_t writeMemAddr = 0;
    uint64_t readMemAddr = 0;

    uint8_t type;
    if (sizeof(T) == sizeof(half)) {
        type = 0b01;
    } else if (sizeof(T) == sizeof(int32_t)) {
        type = 0b10;
    } else if (sizeof(T) == sizeof(int8_t)) {
        type = 0b00;
    } else {
        type = 0b01;
    }
    encoding::DataCopyCubeDN2NZEncoding encoding(type, sid, loop1SrcStride, l2CacheCtl, nValue, dValue, loop4SrcStride,
        smallc0En);

    ModelFactory &modelFactory = ModelFactory::Instance();
    modelFactory.SetSubCoreId(0);
    GPRRegPairList gprRegPairList{
        { static_cast<uint64_t>(encoding.xd), readMemAddr },
        { static_cast<uint64_t>(encoding.xn), writeMemAddr },
        { static_cast<uint64_t>(encoding.xm), encoding.xmValue },
        { static_cast<uint64_t>(encoding.xt), encoding.xtValue },
    };
    SPRRegPairList sprRegPairList{
        { "MTE2_NZ_PARA", config },
    };

    modelFactory.SetGPRRegisters(gprRegPairList);
    modelFactory.SetSPRRegisters(sprRegPairList);
    modelFactory.SetInput(writeMemAddr, srcScope, src, srcLen);
    modelFactory.SetInput(readMemAddr, dstScope, dst, dstLen);
    modelFactory.RunWithPipeId(encoding.instrValue, static_cast<uint32_t>(PvPipeType::MTE2));
    modelFactory.GetOutput(readMemAddr, dstScope, dst, dstLen);
}

template <typename T>
void DataCopyGM2L1ND2NZ(T *dst, T *src, uint8_t sid, uint64_t loop1SrcStride, uint8_t l2CacheCtl, uint16_t nValue,
    uint32_t dValue, uint64_t loop4SrcStride, bool smallc0En, PVMemScope dstScope, PVMemScope srcScope)
{
    uint64_t config = ModelFactory::Instance().GetMte2NZPara();
    uint64_t loop4DstStride = (config >> 48) & 0xffff; // MTE2_NZ_PARA[63:48]
    uint64_t loop3DstStride = (config >> 32) & 0xffff; // MTE2_NZ_PARA[47:32]
    uint64_t loop2DstStride = (config >> 16) & 0xffff; // MTE2_NZ_PARA[31:16]
    uint32_t ndNum = config & 0xffff;                  // MTE2_NZ_PARA[15:0]
    if (ndNum == 0) {
        return;
    }

    uint32_t elePerBlock = DEFAULT_C0_SIZE / sizeof(T);
    uint64_t srcLen = (ndNum - 1) * loop4SrcStride + dValue * sizeof(T) +
        (nValue - 1) * loop1SrcStride;
    uint64_t dstLen = (ndNum - 1) * loop4DstStride * DEFAULT_C0_SIZE +
        (DivCeil(dValue, elePerBlock) - 1) * loop3DstStride * DEFAULT_C0_SIZE +
        (nValue - 1) * loop2DstStride * DEFAULT_C0_SIZE + elePerBlock * sizeof(T);

    uint64_t writeMemAddr = 0;
    uint64_t readMemAddr = 0;

    uint8_t type;
    if (std::is_same<T, half>::value || std::is_same<T, int16_t>::value || std::is_same<T, uint16_t>::value ||
        std::is_same<T, bfloat16_t>::value) {
        type = 0b01;
    } else if (std::is_same<T, float>::value || std::is_same<T, int32_t>::value || std::is_same<T, uint32_t>::value) {
        type = 0b10;
    } else if (std::is_same_v<T, int8_t> || std::is_same_v<T, uint8_t> || std::is_same_v<T, fp8_e4m3fn_t> ||
               std::is_same_v<T, fp8_e5m2_t> || std::is_same_v<T, hifloat8_t>) {
        type = 0b00;
    } else {
        type = 0b01;
    }
    encoding::DataCopyCubeND2NZEncoding encoding(type, sid, loop1SrcStride, l2CacheCtl, nValue, dValue, loop4SrcStride,
        smallc0En);

    ModelFactory &modelFactory = ModelFactory::Instance();
    modelFactory.SetSubCoreId(0);
    GPRRegPairList gprRegPairList{
        { static_cast<uint64_t>(encoding.xd), readMemAddr },
        { static_cast<uint64_t>(encoding.xn), writeMemAddr },
        { static_cast<uint64_t>(encoding.xm), encoding.xmValue },
        { static_cast<uint64_t>(encoding.xt), encoding.xtValue },
    };
    SPRRegPairList sprRegPairList{
        { "MTE2_NZ_PARA", config },
    };

    modelFactory.SetGPRRegisters(gprRegPairList);
    modelFactory.SetSPRRegisters(sprRegPairList);
    modelFactory.SetInput(writeMemAddr, srcScope, src, srcLen);
    modelFactory.SetInput(readMemAddr, dstScope, dst, dstLen);
    modelFactory.RunWithPipeId(encoding.instrValue, static_cast<uint32_t>(PvPipeType::MTE2));
    modelFactory.GetOutput(readMemAddr, dstScope, dst, dstLen);
}

#endif

#if defined (__NPU_ARCH__) && ((__NPU_ARCH__ == 2201) || (__NPU_ARCH__ == 3002) ||                       \
     (__NPU_ARCH__ == 3102) || (__NPU_ARCH__ == 3101) || (__NPU_ARCH__ == 5102) ||                       \
     (__NPU_ARCH__ == 3003) || (__NPU_ARCH__ == 3103) || (__NPU_ARCH__ == 3113)) 
template <typename T>
void DataCopyND2NZCompute(T* dst, T* src, uint8_t sid, uint16_t ndNum, uint16_t nValue, uint16_t dValue,
    uint16_t srcNdMatrixStride, uint16_t srcDValue, uint16_t dstNzC0Stride, uint16_t dstNzNStride,
    uint16_t dstNzMatrixStride, PVMemScope dstScope, PVMemScope srcScope, uint32_t subCoreId = 1)
{
    uint64_t srcLen = ((ndNum - 1) * srcNdMatrixStride + (nValue - 1) * srcDValue + dValue) * sizeof(T);
    // c0size 32B
    uint64_t dstLen = (ndNum - 1) * dstNzMatrixStride * sizeof(T) + (nValue - 1) * dstNzNStride * DEFAULT_C0_SIZE +
        (DivCeil(dValue * sizeof(T), DEFAULT_C0_SIZE) - 1) * dstNzC0Stride * DEFAULT_C0_SIZE +
        DEFAULT_C0_SIZE;

    uint64_t writeMemAddr = 0;
    uint64_t readMemAddr = 0;

    uint8_t type;
    if constexpr (SupportType<T, half, int16_t, uint16_t, bfloat16_t>()) {
        type = 0b01;
    } else if constexpr (SupportType<T, float, int32_t, uint32_t>()) {
        type = 0b10;
    } else if constexpr (SupportType<T, int8_t, uint8_t>()) {
        type = 0b00;
    } else {
        type = 0b01;
    }
    encoding::DataCopyCubeND2NZEncoding encoding(type, sid, ndNum, nValue, dValue, srcNdMatrixStride, srcDValue,
        dstNzC0Stride, dstNzNStride, dstNzMatrixStride);
    ModelFactory& modelFactory = ModelFactory::Instance();
    modelFactory.SetSubCoreId(subCoreId);
    // Inline Reduce operate address should be aligned according to dtype
#if defined (__NPU_ARCH__) && (__NPU_ARCH__ == 2201 || __NPU_ARCH__ == 2002)
    ASCENDC_ASSERT(
        (dstScope != PVMemScope::OUT || ATOMIC_SUPPORT_SET.count(srcScope) == 0 || modelFactory.atomicDType_ == 0 ||
            (reinterpret_cast<uint64_t>(dst) - reinterpret_cast<uint64_t>(ConstDefiner::Instance().cpuGM)) %
                    modelFactory.atomicDType_ == 0),
        {
            KERNEL_LOG(KERNEL_ERROR,
                "MTE atomic operate addresses are not aligned! Size of Dtype is %lu.", modelFactory.atomicDType_);
            ProcessLock::GetProcessLock()->Unlock();
        });
#endif
    GPRRegPairList gprRegPairList {
        { static_cast<uint64_t>(encoding.xd), readMemAddr },
        { static_cast<uint64_t>(encoding.xn), writeMemAddr },
        { static_cast<uint64_t>(encoding.xm), encoding.xmValue },
        { static_cast<uint64_t>(encoding.xt), encoding.xtValue },
    };

    modelFactory.SetGPRRegisters(gprRegPairList);
    modelFactory.SetInput(writeMemAddr, srcScope, src, srcLen);
    modelFactory.SetInput(readMemAddr, dstScope, dst, dstLen);

    modelFactory.Run(encoding.instrValue);
    modelFactory.GetOutput(readMemAddr, dstScope, dst, dstLen);
}

void DataCopyAlignCompute(uint8_t type, uint8_t typeLen, void* dst, void* src, uint8_t sid, uint16_t nBurst,
    uint32_t lenBurst, uint8_t leftPaddingNum, uint8_t rightPaddingNum, uint32_t srcGap, uint32_t dstGap,
    PVMemScope dstScope, PVMemScope srcScope, uint32_t subCoreId = 1)
{
    int32_t defaultBlockSize = AscendC::DEFAULT_C0_SIZE;
    uint64_t paddingSize = (rightPaddingNum + leftPaddingNum) * typeLen;
    uint64_t srcLen = (srcScope == PVMemScope::OUT) ?
        (nBurst * lenBurst + (nBurst - 1) * srcGap) :
        (nBurst * (DivCeil(lenBurst, defaultBlockSize) * defaultBlockSize) +
        (nBurst - 1) * srcGap * defaultBlockSize);
    uint64_t dstLen = (dstScope == PVMemScope::OUT) ?
        (nBurst * lenBurst + (nBurst - 1) * dstGap) :
        (nBurst * (DivCeil(lenBurst + paddingSize, defaultBlockSize) * defaultBlockSize) +
        (nBurst - 1) * dstGap * defaultBlockSize);
    uint64_t writeMemAddr = 0;
    uint64_t readMemAddr = 0;

    encoding::DataCopyAlignEncoding encoding(type, sid, nBurst, lenBurst, leftPaddingNum, rightPaddingNum, srcGap,
        dstGap);
    if (srcScope == PVMemScope::OUT) {
        encoding.path = (dstScope == PVMemScope::UB) ? 0b01110 : 0b00110;
    } else {
        encoding.path = (srcScope == PVMemScope::UB) ? 0b01111 : 0b00111;
    }
    ModelFactory& modelFactory = ModelFactory::Instance();
    modelFactory.SetSubCoreId(subCoreId);
    // Inline Reduce operate address should be aligned according to dtype
#if defined (__NPU_ARCH__) && (__NPU_ARCH__ == 2201 || __NPU_ARCH__ == 2002)
    ASCENDC_ASSERT(
        (dstScope != PVMemScope::OUT || ATOMIC_SUPPORT_SET.count(srcScope) == 0 || modelFactory.atomicDType_ == 0 ||
            (reinterpret_cast<uint64_t>(dst) - reinterpret_cast<uint64_t>(ConstDefiner::Instance().cpuGM)) %
                    modelFactory.atomicDType_ == 0),
        {
            KERNEL_LOG(KERNEL_ERROR,
                "MTE atomic operate addresses are not aligned! Size of Dtype is %lu.", modelFactory.atomicDType_);
            ProcessLock::GetProcessLock()->Unlock();
        });
#endif
    GPRRegPairList gprRegPairList {
        { static_cast<uint64_t>(encoding.xd), readMemAddr },
        { static_cast<uint64_t>(encoding.xn), writeMemAddr },
        { static_cast<uint64_t>(encoding.xm), encoding.xmValue },
        { static_cast<uint64_t>(encoding.xt), encoding.xtValue },
    };

    if (g_isSetPad) {
#if defined (__NPU_ARCH__) &&       \
    ((__NPU_ARCH__ == 2201) || (__NPU_ARCH__ == 3002) || (__NPU_ARCH__ == 3101) || (__NPU_ARCH__ == 5102) || \
     (__NPU_ARCH__ == 3003) || (__NPU_ARCH__ == 3103) || (__NPU_ARCH__ == 3113)) 
        SPRRegPairList sprRegPairList {
            { "MOV_PAD_VAL", g_padValue },
        };
#endif

#if defined (__NPU_ARCH__) && __NPU_ARCH__ == 3102
        std::string spr = "PAD_VAL_OUTTOL1";
        if (srcScope == PVMemScope::OUT && dstScope == PVMemScope::L1) {
            spr = "PAD_VAL_OUTTOL1";
        } else if (srcScope == PVMemScope::OUT && dstScope == PVMemScope::UB) {
            spr = "PAD_VAL_OUTTOUB";
        }
        SPRRegPairList sprRegPairList {
            { spr, g_padValue },
        };
#endif
        modelFactory.SetSPRRegisters(sprRegPairList);
        g_isSetPad = false;
    }
    modelFactory.SetGPRRegisters(gprRegPairList);
    modelFactory.SetInput(writeMemAddr, srcScope, src, srcLen);
    modelFactory.SetInput(readMemAddr, dstScope, dst, dstLen);
    modelFactory.Run(encoding.instrValue);
    // in multi thread cases, gm write should be precise
    if (dstScope == PVMemScope::OUT) {
        uint8_t* dstPtr = reinterpret_cast<uint8_t*>(dst);
        for (int i = 0; i < nBurst; ++i) {
            modelFactory.GetOutput(readMemAddr + i * (lenBurst + dstGap), dstScope,
                static_cast<void*>(dstPtr + i * (lenBurst + dstGap)), lenBurst);
        }
    } else {
        modelFactory.GetOutput(readMemAddr, dstScope, dst, dstLen);
    }
}

void CopyL1ToFbPv(void *dst, void *src, uint16_t nBurst, uint16_t burstLen, uint16_t srcGap, uint16_t dstGap)
{
    uint16_t srcBurstLenUnit = GetBurstLenUnit("L1FB", false, true);
    uint16_t dstBurstLenUnit = srcBurstLenUnit;
    uint16_t srcStrideUnit = GetStrideUnit("L1FB", true);
    uint16_t dstStrideUnit = GetStrideUnit("L1FB", false);

    uint64_t srcLen =
        static_cast<uint64_t>(nBurst) * burstLen * srcBurstLenUnit + (nBurst - 1) * srcGap * srcStrideUnit;
    uint64_t dstLen =
        static_cast<uint64_t>(nBurst) * burstLen * dstBurstLenUnit + (nBurst - 1) * dstGap * dstStrideUnit;

    encoding::FixL1ToFbEncoding encoding(nBurst, burstLen, srcGap, dstGap);

    uint64_t readMemAddr = 0;
    uint64_t writeMemAddr = 0;
    GPRRegPairList gprRegPairList{
        { static_cast<uint64_t>(encoding.xd), readMemAddr },
        { static_cast<uint64_t>(encoding.xn), writeMemAddr },
        { static_cast<uint64_t>(encoding.xm), encoding.xmValue },
    };

    ModelFactory &modelFactory = ModelFactory::Instance();
    modelFactory.SetSubCoreId(0);
    modelFactory.SetGPRRegisters(gprRegPairList);
    modelFactory.SetInput(writeMemAddr, PVMemScope::L1, src, srcLen);
#if defined (__NPU_ARCH__) && ((__NPU_ARCH__ == 3101) || (__NPU_ARCH__ == 5102))
    uint32_t pipeID = static_cast<uint32_t>(PvPipeType::FIXP);
    modelFactory.RunWithPipeId(encoding.instrValue, pipeID);
#else
    modelFactory.Run(encoding.instrValue);
#endif
    modelFactory.GetOutput(readMemAddr, PVMemScope::FB, dst, dstLen);
}
#endif

#if defined (__NPU_ARCH__) && ((__NPU_ARCH__ == 3101) || (__NPU_ARCH__ == 5102))
namespace {
#if defined (__NPU_ARCH__) && (__NPU_ARCH__ == 3101)
void CopyL1ToBt(std::string srcType, void *dst, void *src, uint16_t convControl, uint16_t nBurst, uint16_t burstLen,
    uint16_t srcGap, uint16_t dstGap)
{
    const std::map<std::string, uint8_t> srcTypeMap{
        {"float", 0b00},
        {"int32_t", 0b01},
        {"half", 0b10},
        {"bfloat16_t", 0b11},
    };
    uint16_t srcBurstLenUnit = GetBurstLenUnit("L1BT", false, true);
    uint16_t srcStrideUnit = GetStrideUnit("L1BT", true);

    uint64_t srcLen =
        static_cast<uint64_t>(nBurst) * burstLen * srcBurstLenUnit + (nBurst - 1) * srcGap * srcStrideUnit;
    uint64_t dstLen = srcLen;

    if (srcType == "half") {
        if (convControl == 1) {
            dstLen = srcLen * sizeof(float) / sizeof(half);
        }
    } else if (srcType == "bfloat16_t") {
        dstLen = srcLen * sizeof(float) / sizeof(bfloat16_t);
    }

    encoding::FixL1ToBtEncoding encoding(srcTypeMap.at(srcType), nBurst, burstLen, srcGap, dstGap, convControl);

    uint64_t readMemAddr = 0;
    uint64_t writeMemAddr = 0;
    GPRRegPairList gprRegPairList{
        {static_cast<uint64_t>(encoding.xd), readMemAddr},
        {static_cast<uint64_t>(encoding.xn), writeMemAddr},
        {static_cast<uint64_t>(encoding.xm), encoding.xmValue},
    };

    ModelFactory &modelFactory = ModelFactory::Instance();
    modelFactory.biasTensor_ = dst;
    modelFactory.SetSubCoreId(0);
    modelFactory.SetGPRRegisters(gprRegPairList);
    modelFactory.SetInput(writeMemAddr, PVMemScope::L1, src, srcLen);
    uint32_t pipeID = static_cast<uint32_t>(PvPipeType::FIXP);
    modelFactory.RunWithPipeId(encoding.instrValue, pipeID);
    modelFactory.GetOutput(readMemAddr, PVMemScope::BT, dst, dstLen);
}
#endif
#if defined(__NPU_ARCH__) && (__NPU_ARCH__ == 5102)
void CopyL1ToBt(std::string srcType, void *dst, void *src, uint16_t convControl, uint16_t nBurst, uint16_t burstLen,
    uint16_t srcGap, uint16_t dstGap, const uint8_t fixVal)
{
    (void)fixVal;
    // 1. srcTypeMap need change ref isa
    const std::map<std::string, uint8_t> srcTypeMap{
        {"float", 0b00},
        {"int32_t", 0b01},
        {"half", 0b10},
        {"bfloat16_t", 0b11},
    };
    uint16_t srcBurstLenUnit = GetBurstLenUnit("L1BT", false, true);
    uint16_t srcStrideUnit = GetStrideUnit("L1BT", true);

    uint64_t srcLen =
        static_cast<uint64_t>(nBurst) * burstLen * srcBurstLenUnit + (nBurst - 1) * srcGap * srcStrideUnit;
    uint64_t dstLen = srcLen;

    // 2. dst len need change ref isa
    if (srcType == "half") {
        if (convControl == 1) {
            dstLen = srcLen * sizeof(float) / sizeof(half);
        }
    } else if (srcType == "bfloat16_t") {
        dstLen = srcLen * sizeof(float) / sizeof(bfloat16_t);
    }

    // 3. fixVal need -> encoding, ref isa
    encoding::FixL1ToBtEncoding encoding(srcTypeMap.at(srcType), nBurst, burstLen, srcGap, dstGap, convControl);

    uint64_t readMemAddr = 0;
    uint64_t writeMemAddr = 0;
    GPRRegPairList gprRegPairList{
        {static_cast<uint64_t>(encoding.xd), readMemAddr},
        {static_cast<uint64_t>(encoding.xn), writeMemAddr},
        {static_cast<uint64_t>(encoding.xm), encoding.xmValue},
    };

    ModelFactory &modelFactory = ModelFactory::Instance();
    modelFactory.biasTensor_ = dst;
    modelFactory.SetSubCoreId(0);
    modelFactory.SetGPRRegisters(gprRegPairList);
    modelFactory.SetInput(writeMemAddr, PVMemScope::L1, src, srcLen);
    uint32_t pipeID = static_cast<uint32_t>(PvPipeType::FIXP);
    modelFactory.RunWithPipeId(encoding.instrValue, pipeID);
    modelFactory.GetOutput(readMemAddr, PVMemScope::BT, dst, dstLen);
}
#endif
}

namespace {
void DataCopyUB2UBCompute(void* dst, void* src, uint32_t nBurst, uint32_t lenBurst,
     uint32_t srcGap, uint32_t dstGap, PVMemScope dstScope, PVMemScope srcScope)
{
    uint64_t srcLen = (nBurst - 1) * srcGap * 32 + lenBurst * 32 * nBurst;
    uint64_t dstLen = (nBurst - 1) * dstGap * 32 + lenBurst * 32 * nBurst;

    uint64_t writeMemAddr = dstLen;
    uint64_t readMemAddr = 0;
    encoding::DataCopyUB2UBEncoding encoding(nBurst, lenBurst, srcGap, dstGap);
    ModelFactory& modelFactory = ModelFactory::Instance();
    #if defined (__NPU_ARCH__) && (__NPU_ARCH__ == 5102)
        modelFactory.SetSubCoreId(0);
    #else
        modelFactory.SetSubCoreId(1);
    #endif
    GPRRegPairList gprRegPairList {
        { static_cast<uint64_t>(encoding.xd), readMemAddr },
        { static_cast<uint64_t>(encoding.xn), writeMemAddr },
        { static_cast<uint64_t>(encoding.xm), encoding.xmValue },
    };

    modelFactory.SetGPRRegisters(gprRegPairList);
    modelFactory.SetInput(writeMemAddr, srcScope, src, srcLen);
    modelFactory.SetInput(readMemAddr, dstScope, dst, dstLen);

    uint32_t pipeID = static_cast<uint32_t>(PvPipeType::VF_INST);
    modelFactory.RunWithPipeId(encoding.instrValue, pipeID);
    modelFactory.GetOutput(readMemAddr, dstScope, dst, dstLen);
}
}

namespace {
void DataCopyAlignV2SrcLocalCompute(uint8_t type, void* dst, void* src, uint8_t sid, uint32_t nBurst,
    uint32_t lenBurst, uint8_t l2CacheCtl, uint32_t srcGap, uint32_t dstGap, PVMemScope dstScope, PVMemScope srcScope)
{
    uint64_t srcLen = AlignUp((nBurst - 1) * srcGap + lenBurst, AscendC::DEFAULT_C0_SIZE);
    uint64_t dstLen = lenBurst + (nBurst - 1) * dstGap;

    uint64_t writeMemAddr = 0;
    uint64_t readMemAddr = 0;

    encoding::DataCopyAlignV2SrcLocalEncoding encoding(type, sid, nBurst, lenBurst, l2CacheCtl, srcGap, dstGap);

    encoding.path = (srcScope == PVMemScope::UB) ? 0b10011 : 0b10001;

    ModelFactory& modelFactory = ModelFactory::Instance();
    #if defined (__NPU_ARCH__) && (__NPU_ARCH__ == 5102)
        modelFactory.SetSubCoreId(0);
    #else
        modelFactory.SetSubCoreId(1);
    #endif
    GPRRegPairList gprRegPairList {
        { static_cast<uint64_t>(encoding.xd), readMemAddr },
        { static_cast<uint64_t>(encoding.xn), writeMemAddr },
        { static_cast<uint64_t>(encoding.xm), encoding.xmValue },
        { static_cast<uint64_t>(encoding.xt), encoding.xtValue },
    };

    if (g_isSetPad) {
        SPRRegPairList sprRegPairList {
            { "MOV_PAD_VAL", g_padValue },
        };
        modelFactory.SetSPRRegisters(sprRegPairList);
        g_isSetPad = false;
    }
    modelFactory.SetGPRRegisters(gprRegPairList);
    uint64_t loopSize = 0;
    modelFactory.GetSPRRegister(SPR_LOOP_SIZE_UBTOOUT, &loopSize);
    uint32_t loop1Size = loopSize & 0x1fffff;
    uint32_t loop2Size = loopSize >> 21;
    if (loopSize == 0) {
        loop1Size = 1;
        loop2Size = 1;
    }
    modelFactory.SetInput(writeMemAddr, srcScope, src, srcLen * loop1Size * loop2Size);
    modelFactory.SetInput(readMemAddr, dstScope, dst, dstLen * loop1Size * loop2Size);
    modelFactory.Run(encoding.instrValue);

    uint8_t* dstPtr = reinterpret_cast<uint8_t*>(dst);
    for (uint32_t i = 0; i < nBurst; ++i) {
        modelFactory.GetOutput(readMemAddr + i * dstGap, dstScope,
            static_cast<void*>(dstPtr + i * dstGap), lenBurst * loop1Size * loop2Size);
    }
}
}

namespace {
void DataCopyAlignV2SrcGmCompute(uint8_t type, uint8_t typeLen, void *dst, void *src, uint8_t sid, uint32_t nBurst,
    uint32_t lenBurst, uint8_t leftPaddingNum, uint8_t rightPaddingNum, bool constant_padding_ctl, uint8_t l2CacheCtl,
    uint64_t srcStride, uint32_t dstStride, PVMemScope dstScope, PVMemScope srcScope)
{
    uint64_t paddingSize = (rightPaddingNum + leftPaddingNum) * typeLen;

    uint64_t srcLen = lenBurst + (nBurst - 1) * srcStride;
    uint64_t dstLen = AlignUp((nBurst - 1) * dstStride + lenBurst + paddingSize, AscendC::DEFAULT_C0_SIZE);
    uint64_t writeMemAddr = 0;
    uint64_t readMemAddr = 0;

    encoding::DataCopyAlignV2SrcGmEncoding encoding(type, sid, nBurst, lenBurst, leftPaddingNum, rightPaddingNum,
        constant_padding_ctl, l2CacheCtl, srcStride, dstStride);
    encoding.path = (dstScope == PVMemScope::UB) ? 0b10010 : 0b10000;

    ModelFactory &modelFactory = ModelFactory::Instance();
#if (defined(__NPU_ARCH__) && (__NPU_ARCH__ == 5102))
        modelFactory.SetSubCoreId(0);
#else
        modelFactory.SetSubCoreId(1);
#endif
    GPRRegPairList gprRegPairList{
        { static_cast<uint64_t>(encoding.xd), readMemAddr },
        { static_cast<uint64_t>(encoding.xn), writeMemAddr },
        { static_cast<uint64_t>(encoding.xm), encoding.xmValue },
        { static_cast<uint64_t>(encoding.xt), encoding.xtValue },
    };

    if (g_isSetPad) {
#if (defined(__NPU_ARCH__) && (__NPU_ARCH__ == 5102))
        SPRRegPairList sprRegPairList{
            { "PAD_VAL_OUTTOUB", g_padValue },
        };
#else
        SPRRegPairList sprRegPairList{
            { "MOV_PAD_VAL", g_padValue },
        };
#endif
        modelFactory.SetSPRRegisters(sprRegPairList);
        g_isSetPad = false;
    }
    modelFactory.SetGPRRegisters(gprRegPairList);
    modelFactory.SetInput(writeMemAddr, srcScope, src, srcLen);
    modelFactory.SetInput(readMemAddr, dstScope, dst, dstLen);
    modelFactory.Run(encoding.instrValue);
    // in multi thread cases, gm write should be precise

    modelFactory.GetOutput(readMemAddr, dstScope, dst, dstLen);
}
}
#endif

#if defined (__NPU_ARCH__) && ((__NPU_ARCH__ == 3113))
void DataCopyAlignV2Compute(uint8_t type, uint8_t typeLen, void *dst, void *src, uint8_t sid, uint32_t nBurst,
                            uint32_t lenBurst, uint8_t leftPaddingCount, uint8_t rightPaddingCount,
                            uint32_t burstSrcStride, uint32_t burstDstStride, PVMemScope dstScope, PVMemScope srcScope,
                            bool isUB2GM, uint32_t subCoreId = 0)
{
    int32_t defaultBlockSize = AscendC::DEFAULT_C0_SIZE;
    uint64_t paddingSize = (rightPaddingCount + leftPaddingCount) * typeLen;
    uint64_t srcLen = (srcScope == PVMemScope::OUT) ?
        (lenBurst + (nBurst - 1) * burstSrcStride) :
        (((lenBurst + defaultBlockSize - 1) / defaultBlockSize * defaultBlockSize) + (nBurst - 1) * burstSrcStride);
    uint64_t dstLen = (dstScope == PVMemScope::OUT) ?
        (lenBurst + (nBurst - 1) * burstDstStride) :
        (((lenBurst + paddingSize + defaultBlockSize - 1) / defaultBlockSize * defaultBlockSize) +
        (nBurst - 1) * burstDstStride);
    uint64_t writeMemAddr = 0;
    uint64_t readMemAddr = 0;

    encoding::DataCopyAlignV2Encoding encoding = isUB2GM ?
            encoding::DataCopyAlignV2Encoding(type, sid, nBurst, lenBurst, leftPaddingCount, rightPaddingCount,
                burstDstStride, burstSrcStride) :
            encoding::DataCopyAlignV2Encoding(type, sid, nBurst, lenBurst, leftPaddingCount, rightPaddingCount,
                burstSrcStride, burstDstStride);

    if (srcScope == PVMemScope::OUT) {
        encoding.path = (dstScope == PVMemScope::UB) ? 0b10010 : 0b10000;
    } else {
        encoding.path = (srcScope == PVMemScope::UB) ? 0b10011 : 0b10001;
    }
    ModelFactory& modelFactory = ModelFactory::Instance();
    modelFactory.SetSubCoreId(subCoreId);
    // Inline Reduce operate address should be aligned according to dtype
    GPRRegPairList gprRegPairList {
        { static_cast<uint64_t>(encoding.xd), readMemAddr },
        { static_cast<uint64_t>(encoding.xn), writeMemAddr },
        { static_cast<uint64_t>(encoding.xm), encoding.xmValue },
        { static_cast<uint64_t>(encoding.xt), encoding.xtValue },
    };

    if (g_isSetPad) {
        SPRRegPairList sprRegPairList {
            { "MOV_PAD_VAL", g_padValue },
        };
        modelFactory.SetSPRRegisters(sprRegPairList);
        g_isSetPad = false;
    }
    modelFactory.SetGPRRegisters(gprRegPairList);
    modelFactory.SetInput(writeMemAddr, srcScope, src, srcLen);
    modelFactory.SetInput(readMemAddr, dstScope, dst, dstLen);
    modelFactory.Run(encoding.instrValue);
    // in multi thread cases, gm write should be precise
    if (dstScope == PVMemScope::OUT) {
        uint8_t* dstPtr = reinterpret_cast<uint8_t*>(dst);
        for (unsigned int i = 0; i < nBurst; ++i) {
            modelFactory.GetOutput(readMemAddr + i * burstDstStride, dstScope,
                static_cast<void*>(dstPtr + i *  burstDstStride), lenBurst);
        }
    } else {
        modelFactory.GetOutput(readMemAddr, dstScope, dst, dstLen);
    }
}
#endif

void copy_cbuf_to_ubuf(__ubuf__ void* dst, __cbuf__ void* src, uint8_t sid, uint16_t nBurst, uint16_t lenBurst,
    uint16_t srcStride, uint16_t dstStride)
{
    ASCENDC_LOG(ASCENDC_LOG_DEBUG,
        "%s((__ubuf__ %s*)dst, (__cbuf__ %s*)src, sid=%hhu, nBurst=%hu, lenBurst=%hu, srcStride=%hu, "
        "dstStride=%hu);",
        __func__, "void", "void", sid, nBurst, lenBurst, srcStride, dstStride);
#if defined (__NPU_ARCH__) && ((__NPU_ARCH__ == 3002) || (__NPU_ARCH__ == 3102) ||                       \
     (__NPU_ARCH__ == 3101) || (__NPU_ARCH__ == 5102) || (__NPU_ARCH__ == 3003))
    DataCopyCompute(dst, src, sid, nBurst, lenBurst, dstStride, srcStride, PVMemScope::UB, PVMemScope::L1, "void", 0, 0,
        BlockMode::BLOCK_MODE_NORMAL, ConvRelu_t::CRMODE_NONE, pad_t::PAD_NONE, 0);
#else
    DataCopyCompute(dst, src, sid, nBurst, lenBurst, dstStride, srcStride, PVMemScope::UB, PVMemScope::L1, "void", 0, 0,
        BlockMode::BLOCK_MODE_NORMAL);
#endif
}

void copy_gm_to_cbuf(__cbuf__ void* dst, __gm__ void* src, uint8_t sid, uint16_t nBurst, uint16_t lenBurst,
    uint16_t srcStride, uint16_t dstStride, pad_t padMode)
{
    ASCENDC_LOG(ASCENDC_LOG_DEBUG,
        "%s((__cbuf__ %s*)dst, (__gm__ %s*)src, sid=%hhu, nBurst=%hu, lenBurst=%hu, srcStride=%hu, "
        "dstStride=%hu, padMode=%d);",
        __func__, "void", "void", sid, nBurst, lenBurst, srcStride, dstStride, static_cast<uint8_t>(padMode));
    DataCopyCompute(dst, src, sid, nBurst, lenBurst, dstStride, srcStride, PVMemScope::L1, PVMemScope::OUT, "void", 0,
        0, BlockMode::BLOCK_MODE_NORMAL, ConvRelu_t::CRMODE_NONE, padMode, 0);
}

#if defined (__NPU_ARCH__) && ((__NPU_ARCH__ == 1001) || (__NPU_ARCH__ == 2002) || (__NPU_ARCH__ == 2201) || \
     (__NPU_ARCH__ == 3002) || (__NPU_ARCH__ == 3003)) 
void copy_gm_to_ubuf(__ubuf__ void* dst, __gm__ void* src, uint8_t sid, uint16_t nBurst, uint16_t lenBurst,
    uint16_t srcStride, uint16_t dstStride)
{
    ASCENDC_LOG(ASCENDC_LOG_DEBUG,
        "%s((__ubuf__ %s*)dst, (__gm__ %s*)src, sid=%hhu, nBurst=%hu, lenBurst=%hu, srcStride=%hu, "
        "dstStride=%hu);",
        __func__, "void", "void", sid, nBurst, lenBurst, srcStride, dstStride);
    DataCopyCompute(dst, src, sid, nBurst, lenBurst, dstStride, srcStride, PVMemScope::UB, PVMemScope::OUT, "void", 0,
        0, BlockMode::BLOCK_MODE_NORMAL);
}
#endif // ((__NPU_ARCH__ == 1001) || (__NPU_ARCH__ == 2002) || (__NPU_ARCH__ == 2201) || (__NPU_ARCH__ == 3002))

void copy_ubuf_to_cbuf(__cbuf__ void* dst, __ubuf__ void* src, uint8_t sid, uint16_t nBurst, uint16_t lenBurst,
    uint16_t srcStride, uint16_t dstStride)
{
    ASCENDC_LOG(ASCENDC_LOG_DEBUG,
        "%s((__cbuf__ %s*)dst, (__ubuf__ %s*)src, sid=%hhu, nBurst=%hu, lenBurst=%hu, srcStride=%hu, "
        "dstStride=%hu);",
        __func__, "void", "void", sid, nBurst, lenBurst, srcStride, dstStride);
#if defined (__NPU_ARCH__) && ((__NPU_ARCH__ == 3002) || (__NPU_ARCH__ == 3102) || (__NPU_ARCH__ == 3101) || (__NPU_ARCH__ == 3003))
    DataCopyCompute(dst, src, sid, nBurst, lenBurst, dstStride, srcStride, PVMemScope::L1, PVMemScope::UB, "void", 0, 0,
        BlockMode::BLOCK_MODE_NORMAL, ConvRelu_t::CRMODE_NONE, pad_t::PAD_NONE, 0);
#else
    DataCopyCompute(dst, src, sid, nBurst, lenBurst, dstStride, srcStride, PVMemScope::L1, PVMemScope::UB, "void", 0, 0,
        BlockMode::BLOCK_MODE_NORMAL);
#endif
}

#if defined (__NPU_ARCH__) && ((__NPU_ARCH__ == 1001) || (__NPU_ARCH__ == 2002) || (__NPU_ARCH__ == 2201) || (__NPU_ARCH__ == 3002))
void copy_ubuf_to_gm(__gm__ void* dst, __ubuf__ void* src, uint8_t sid, uint16_t nBurst, uint16_t lenBurst,
    uint16_t srcStride, uint16_t dstStride)
{
    ASCENDC_LOG(ASCENDC_LOG_DEBUG,
        "%s((__gm__ %s*)dst, (__ubuf__ %s*)src, sid=%hhu, nBurst=%hu, lenBurst=%hu, srcStride=%hu, "
        "dstStride=%hu);",
        __func__, "void", "void", sid, nBurst, lenBurst, srcStride, dstStride);
    DataCopyCompute(dst, src, sid, nBurst, lenBurst, dstStride, srcStride, PVMemScope::OUT, PVMemScope::UB, "void", 0,
        0, BlockMode::BLOCK_MODE_NORMAL);
}
#endif // ((__NPU_ARCH__ == 1001) || (__NPU_ARCH__ == 2002) || (__NPU_ARCH__ == 2201) || (__NPU_ARCH__ == 3002))

#if defined(__NPU_ARCH__) && ((__NPU_ARCH__ != 3101) && (__NPU_ARCH__ != 5102) || \
(__NPU_ARCH__ == 3003) || (__NPU_ARCH__ == 3103) || (__NPU_ARCH__ == 3113))
void copy_ubuf_to_ubuf(__ubuf__ void* dst, __ubuf__ void* src, uint8_t sid, uint16_t nBurst, uint16_t lenBurst,
    uint16_t srcStride, uint16_t dstStride)
{
    ASCENDC_LOG(ASCENDC_LOG_DEBUG,
        "%s((__ubuf__ %s*)dst, (__ubuf__ %s*)src, sid=%hhu, nBurst=%hu, lenBurst=%hu, srcStride=%hu, "
        "dstStride=%hu);",
        __func__, "void", "void", sid, nBurst, lenBurst, srcStride, dstStride);
#if defined (__NPU_ARCH__) && ((__NPU_ARCH__ == 3002) || (__NPU_ARCH__ == 3102) || (__NPU_ARCH__ == 3101))
    DataCopyCompute(dst, src, sid, nBurst, lenBurst, dstStride, srcStride, PVMemScope::L1, PVMemScope::UB, "void", 0, 0,
        BlockMode::BLOCK_MODE_NORMAL, ConvRelu_t::CRMODE_NONE, pad_t::PAD_NONE, 0);
#else
    DataCopyCompute(dst, src, sid, nBurst, lenBurst, dstStride, srcStride, PVMemScope::UB, PVMemScope::UB, "void", 0, 0,
        BlockMode::BLOCK_MODE_NORMAL);
#endif
}
#endif

#if defined (__NPU_ARCH__) && (__NPU_ARCH__ == 5102)
void copy_ubuf_to_ubuf(__ubuf__ void* dst, __ubuf__ void* src, uint16_t nBurst, uint16_t lenBurst,
    uint16_t srcStride, uint16_t dstStride)
{
    ASCENDC_LOG(ASCENDC_LOG_DEBUG,
        "%s((__ubuf__ %s*)dst, (__ubuf__ %s*)src, nBurst=%hu, lenBurst=%hu, srcStride=%hu, "
        "dstStride=%hu);",
        __func__, "void", "void", nBurst, lenBurst, srcStride, dstStride);

    DataCopyUB2UBCompute(dst, src, nBurst, lenBurst, srcStride, dstStride, PVMemScope::UB, PVMemScope::UB);
}
#endif

#if defined (__NPU_ARCH__) && ((__NPU_ARCH__ == 3101) || (__NPU_ARCH__ == 5102))
void copy_ubuf_to_ubuf(__ubuf__ void* dst, __ubuf__ void* src, uint8_t sid, uint16_t nBurst, uint16_t lenBurst,
    uint16_t srcStride, uint16_t dstStride)
{
    ASCENDC_LOG(ASCENDC_LOG_DEBUG,
        "%s((__ubuf__ %s*)dst, (__ubuf__ %s*)src, sid=%hhu, nBurst=%hu, lenBurst=%hu, srcStride=%hu, "
        "dstStride=%hu);",
        __func__, "void", "void", sid, nBurst, lenBurst, srcStride, dstStride);

    DataCopyUB2UBCompute(dst, src, nBurst, lenBurst, srcStride, dstStride, PVMemScope::UB, PVMemScope::UB);
}

void set_mte2_nz_para(uint64_t config)
{
    AscendC::ModelFactory::Instance().SetMte2NZPara(config);
    ASCENDC_LOG(ASCENDC_LOG_DEBUG, "set_mte2_nz_para(%lu);", config);
}
#define REGISTER_COPY_GM_TO_CBUF_MULTI_ND2NZ(DST_TYPE, SRC_TYPE)                                                      \
    void copy_gm_to_cbuf_multi_nd2nz(__cbuf__ DST_TYPE *dst, __gm__ SRC_TYPE *src, uint8_t sid,                       \
        uint64_t loop1SrcStride, uint8_t l2CacheCtl, uint16_t nValue, uint32_t dValue, uint64_t loop4SrcStride,       \
        bool smallc0En)                                                                                               \
    {                                                                                                                 \
        ASCENDC_LOG(ASCENDC_LOG_DEBUG,                                                                                \
            "%s((__cbuf__ %s*)dst, (__gm__ %s*)src, sid=%hhu, loop1SrcStride=%lu, nValue=%hu, dValue=%u, "           \
            "loop4SrcStride=%lu, smallc0En=%hhu);",                                                                  \
            __func__, #DST_TYPE, #SRC_TYPE, sid, loop1SrcStride, nValue, dValue, loop4SrcStride, smallc0En);          \
        DataCopyGM2L1ND2NZ(dst, src, sid, loop1SrcStride, l2CacheCtl, nValue, dValue, loop4SrcStride,                 \
            static_cast<uint8_t>(smallc0En), PVMemScope::L1, PVMemScope::OUT);                                        \
    }
REGISTER_COPY_GM_TO_CBUF_MULTI_ND2NZ(bfloat16_t, bfloat16_t);
REGISTER_COPY_GM_TO_CBUF_MULTI_ND2NZ(half, half);
REGISTER_COPY_GM_TO_CBUF_MULTI_ND2NZ(float, float);
REGISTER_COPY_GM_TO_CBUF_MULTI_ND2NZ(uint32_t, uint32_t);
REGISTER_COPY_GM_TO_CBUF_MULTI_ND2NZ(int32_t, int32_t);
REGISTER_COPY_GM_TO_CBUF_MULTI_ND2NZ(uint16_t, uint16_t);
REGISTER_COPY_GM_TO_CBUF_MULTI_ND2NZ(int16_t, int16_t);
REGISTER_COPY_GM_TO_CBUF_MULTI_ND2NZ(int8_t, int8_t);
REGISTER_COPY_GM_TO_CBUF_MULTI_ND2NZ(uint8_t, uint8_t);
REGISTER_COPY_GM_TO_CBUF_MULTI_ND2NZ(fp8_e5m2_t, fp8_e5m2_t);
REGISTER_COPY_GM_TO_CBUF_MULTI_ND2NZ(fp8_e4m3fn_t, fp8_e4m3fn_t);
REGISTER_COPY_GM_TO_CBUF_MULTI_ND2NZ(hifloat8_t, hifloat8_t);

#define REGISTER_COPY_GM_TO_CBUF_MULTI_DN2NZ(DST_TYPE, SRC_TYPE)                                                      \
    void copy_gm_to_cbuf_multi_dn2nz(__cbuf__ DST_TYPE *dst, __gm__ SRC_TYPE *src, uint8_t sid,                       \
        uint64_t loop1SrcStride, uint8_t l2CacheCtl, uint16_t nValue, uint32_t dValue, uint64_t loop4SrcStride,       \
        bool smallc0En)                                                                                               \
    {                                                                                                                 \
        ASCENDC_LOG(ASCENDC_LOG_DEBUG,                                                                                \
            "%s((__cbuf__ %s*)dst, (__gm__ %s*)src, sid=%hhu, loop1SrcStride=%lu, nValue=%hu, dValue=%u, "            \
            "loop4SrcStride=%lu, smallc0En=%hhu);",                                                                   \
            __func__, #DST_TYPE, #SRC_TYPE, sid, loop1SrcStride, nValue, dValue, loop4SrcStride, smallc0En);          \
        DataCopyGM2L1DN2NZ(dst, src, sid, loop1SrcStride, l2CacheCtl, nValue, dValue, loop4SrcStride,                 \
            static_cast<uint8_t>(smallc0En), PVMemScope::L1, PVMemScope::OUT);                                        \
    }
REGISTER_COPY_GM_TO_CBUF_MULTI_DN2NZ(bfloat16_t, bfloat16_t);
REGISTER_COPY_GM_TO_CBUF_MULTI_DN2NZ(half, half);
REGISTER_COPY_GM_TO_CBUF_MULTI_DN2NZ(float, float);
REGISTER_COPY_GM_TO_CBUF_MULTI_DN2NZ(int8_t, int8_t);
REGISTER_COPY_GM_TO_CBUF_MULTI_DN2NZ(uint8_t, uint8_t);
REGISTER_COPY_GM_TO_CBUF_MULTI_DN2NZ(fp8_e4m3fn_t, fp8_e4m3fn_t);
REGISTER_COPY_GM_TO_CBUF_MULTI_DN2NZ(fp8_e5m2_t, fp8_e5m2_t);
REGISTER_COPY_GM_TO_CBUF_MULTI_DN2NZ(hifloat8_t, hifloat8_t);
REGISTER_COPY_GM_TO_CBUF_MULTI_DN2NZ(int16_t, int16_t);
REGISTER_COPY_GM_TO_CBUF_MULTI_DN2NZ(uint16_t, uint16_t);
REGISTER_COPY_GM_TO_CBUF_MULTI_DN2NZ(int32_t, int32_t);
REGISTER_COPY_GM_TO_CBUF_MULTI_DN2NZ(uint32_t, uint32_t);

#elif defined (__NPU_ARCH__) && ((__NPU_ARCH__ == 2201) || (__NPU_ARCH__ == 3002) || (__NPU_ARCH__ == 3102))
#define REGISTER_COPY_GM_TO_CBUF_MULTI_ND2NZ(DATATYPE, DST_TYPE, SRC_TYPE)                                           \
    void copy_gm_to_cbuf_multi_nd2nz_##DATATYPE(__cbuf__ DST_TYPE* dst, __gm__ SRC_TYPE* src, uint8_t sid,           \
        uint16_t ndNum, uint16_t nValue, uint16_t dValue, uint16_t srcNdMatrixStride, uint16_t srcDValue,            \
        uint16_t dstNzC0Stride, uint16_t dstNzNStride, uint16_t dstNzMatrixStride)                                   \
    {                                                                                                                \
        ASCENDC_LOG(ASCENDC_LOG_DEBUG,                                                                               \
            "%s((__cbuf__ %s*)dst, (__gm__ %s*)src, sid=%hhu, ndNum=%hu, nValue=%hu, dValue=%hu, "                   \
            "srcNdMatrixStride=%hu, srcDValue=%hu, dstNzC0Stride=%hu, dstNzNStride=%hu, dstNzMatrixStride=%hu);",    \
            __func__, #DST_TYPE, #SRC_TYPE, sid, ndNum, nValue, dValue, srcNdMatrixStride, srcDValue, dstNzC0Stride, \
            dstNzNStride, dstNzMatrixStride);                                                                        \
        DataCopyND2NZCompute(dst, src, sid, ndNum, nValue, dValue, srcNdMatrixStride, srcDValue, dstNzC0Stride,      \
            dstNzNStride, dstNzMatrixStride, PVMemScope::L1, PVMemScope::OUT, 0);                                    \
    }
REGISTER_COPY_GM_TO_CBUF_MULTI_ND2NZ(b16, half, half);
REGISTER_COPY_GM_TO_CBUF_MULTI_ND2NZ(b16, int16_t, int16_t);
REGISTER_COPY_GM_TO_CBUF_MULTI_ND2NZ(b16, uint16_t, uint16_t);
REGISTER_COPY_GM_TO_CBUF_MULTI_ND2NZ(b16, bfloat16_t, bfloat16_t);

REGISTER_COPY_GM_TO_CBUF_MULTI_ND2NZ(b32s, float, float);
REGISTER_COPY_GM_TO_CBUF_MULTI_ND2NZ(b32s, int32_t, int32_t);
REGISTER_COPY_GM_TO_CBUF_MULTI_ND2NZ(b32s, uint32_t, uint32_t);

REGISTER_COPY_GM_TO_CBUF_MULTI_ND2NZ(b8, int8_t, int8_t);
REGISTER_COPY_GM_TO_CBUF_MULTI_ND2NZ(b8, uint8_t, uint8_t);
#endif

#if defined (__NPU_ARCH__) && ((__NPU_ARCH__ == 3101) || (__NPU_ARCH__ == 5102))
#define REGISTER_COPY_GM_TO_UBUF_ALIGN_V2(TYPE, pathValue)                                                         \
    void copy_gm_to_ubuf_align_v2(__ubuf__ TYPE *dst_addr, __gm__ TYPE *src_addr, uint8_t sid, uint32_t burst_num, \
        uint32_t burst_len, uint8_t left_padding_count, uint8_t right_padding_count, bool constant_padding_ctl,    \
        uint8_t l2_cache_ctl, uint64_t burst_src_stride, uint32_t burst_dst_stride)                                \
    {                                                                                                              \
        uint8_t typeLen = sizeof(TYPE);                                                                            \
        DataCopyAlignV2SrcGmCompute(pathValue, typeLen, dst_addr, src_addr, sid, burst_num, burst_len,             \
        left_padding_count, right_padding_count, constant_padding_ctl, l2_cache_ctl,                               \
        burst_src_stride, burst_dst_stride, PVMemScope::UB, PVMemScope::OUT);                                      \
    }

REGISTER_COPY_GM_TO_UBUF_ALIGN_V2(int8_t, 0b00);
REGISTER_COPY_GM_TO_UBUF_ALIGN_V2(uint8_t, 0b00);
REGISTER_COPY_GM_TO_UBUF_ALIGN_V2(int16_t, 0b01);
REGISTER_COPY_GM_TO_UBUF_ALIGN_V2(uint16_t, 0b01);
REGISTER_COPY_GM_TO_UBUF_ALIGN_V2(bfloat16_t, 0b01);
REGISTER_COPY_GM_TO_UBUF_ALIGN_V2(half, 0b01);
REGISTER_COPY_GM_TO_UBUF_ALIGN_V2(int32_t, 0b10);
REGISTER_COPY_GM_TO_UBUF_ALIGN_V2(uint32_t, 0b10);
REGISTER_COPY_GM_TO_UBUF_ALIGN_V2(float, 0b10);
REGISTER_COPY_GM_TO_UBUF_ALIGN_V2(fp8_e4m3fn_t, 0b00);
REGISTER_COPY_GM_TO_UBUF_ALIGN_V2(fp8_e5m2_t, 0b00);
REGISTER_COPY_GM_TO_UBUF_ALIGN_V2(hifloat8_t, 0b00);

#define REGISTER_COPY_UBUF_TO_GM_ALIGN_V2(pathValue)                                                    \
    void copy_ubuf_to_gm_align_v2(__gm__ void *dst_addr, __ubuf__ void *src_addr, uint8_t sid, uint32_t burst_num,  \
        uint32_t burst_len, uint8_t l2_cache_ctl, uint64_t burst_dst_stride, uint32_t burst_src_stride)            \
    {                                                                                                              \
        DataCopyAlignV2SrcLocalCompute(pathValue, dst_addr, src_addr, sid, burst_num, burst_len,         \
        l2_cache_ctl, burst_src_stride, burst_dst_stride, PVMemScope::OUT, PVMemScope::UB);                  \
    }

REGISTER_COPY_UBUF_TO_GM_ALIGN_V2(0b01);

#define REGISTER_COPY_CBUF_TO_GM_ALIGN_V2(pathValue)                                                                \
    void copy_cbuf_to_gm_align_v2(__gm__ void *dst_addr, __cbuf__ void *src_addr, uint8_t sid, uint32_t burst_num,  \
        uint32_t burst_len, uint8_t l2_cache_ctl, uint64_t burst_dst_stride, uint32_t burst_src_stride)             \
    {                                                                                                               \
        DataCopyAlignV2SrcLocalCompute(pathValue, dst_addr, src_addr, sid, burst_num, burst_len,                    \
        l2_cache_ctl, burst_src_stride, burst_dst_stride, PVMemScope::OUT, PVMemScope::L1);                         \
    }

REGISTER_COPY_CBUF_TO_GM_ALIGN_V2(0b00)

#define REGISTER_COPY_GM_TO_CBUF_ALIGN_V2(TYPE, pathValue)                                                         \
    void copy_gm_to_cbuf_align_v2(__cbuf__ TYPE *dst_addr, __gm__ TYPE *src_addr, uint8_t sid, uint32_t burst_num, \
        uint32_t burst_len, uint8_t left_padding_count, uint8_t right_padding_count, bool constant_padding_ctl,    \
        uint8_t l2_cache_ctl, uint64_t burst_src_stride, uint32_t burst_dst_stride)                                \
    {                                                                                                              \
        uint8_t typeLen = sizeof(TYPE);                                                                            \
        DataCopyAlignV2SrcGmCompute(pathValue, typeLen, dst_addr, src_addr, sid, burst_num,                        \
        burst_len, left_padding_count, right_padding_count, constant_padding_ctl, l2_cache_ctl,                    \
        burst_src_stride, burst_dst_stride, PVMemScope::L1, PVMemScope::OUT);                                      \
    }
REGISTER_COPY_GM_TO_CBUF_ALIGN_V2(int8_t, 0b00)
REGISTER_COPY_GM_TO_CBUF_ALIGN_V2(uint8_t, 0b00)
REGISTER_COPY_GM_TO_CBUF_ALIGN_V2(int16_t, 0b01)
REGISTER_COPY_GM_TO_CBUF_ALIGN_V2(uint16_t, 0b01)
REGISTER_COPY_GM_TO_CBUF_ALIGN_V2(bfloat16_t, 0b01)
REGISTER_COPY_GM_TO_CBUF_ALIGN_V2(half, 0b01)
REGISTER_COPY_GM_TO_CBUF_ALIGN_V2(int32_t, 0b10)
REGISTER_COPY_GM_TO_CBUF_ALIGN_V2(uint32_t, 0b10)
REGISTER_COPY_GM_TO_CBUF_ALIGN_V2(float, 0b10)
REGISTER_COPY_GM_TO_CBUF_ALIGN_V2(fp8_e4m3fn_t, 0b00)
REGISTER_COPY_GM_TO_CBUF_ALIGN_V2(fp8_e5m2_t, 0b00)
REGISTER_COPY_GM_TO_CBUF_ALIGN_V2(hifloat8_t, 0b00)
#endif

#if defined (__NPU_ARCH__) && __NPU_ARCH__ == 3113
#define REGISTER_COPY_UBUF_TO_GM_ALIGN_V2_311(DTYPE, pathValue)                                                     \
    void copy_ubuf_to_gm_align_v2(__gm__ DTYPE* dst, __ubuf__ DTYPE* src, uint8_t sid, uint16_t nBurst,             \
        uint32_t lenBurst, uint64_t burstDstStride, uint32_t burstSrcStride)                                        \
    {                                                                                                               \
        uint8_t typeLen = sizeof(DTYPE);                                                                            \
        uint8_t leftPadding = 0;                                                                                    \
        uint8_t rightPadding = 0;                                                                                   \
        DataCopyAlignV2Compute(pathValue, typeLen, dst, src, sid, nBurst, lenBurst, leftPadding, rightPadding,      \
            burstSrcStride, burstDstStride, PVMemScope::OUT, PVMemScope::UB, true, 0);                              \
    }

REGISTER_COPY_UBUF_TO_GM_ALIGN_V2_311(int8_t, 0b00);
REGISTER_COPY_UBUF_TO_GM_ALIGN_V2_311(uint8_t, 0b00);
REGISTER_COPY_UBUF_TO_GM_ALIGN_V2_311(int16_t, 0b01);
REGISTER_COPY_UBUF_TO_GM_ALIGN_V2_311(uint16_t, 0b01);
REGISTER_COPY_UBUF_TO_GM_ALIGN_V2_311(int32_t, 0b10);
REGISTER_COPY_UBUF_TO_GM_ALIGN_V2_311(uint32_t, 0b10);
REGISTER_COPY_UBUF_TO_GM_ALIGN_V2_311(half, 0b01);
REGISTER_COPY_UBUF_TO_GM_ALIGN_V2_311(float, 0b10);

#define REGISTER_COPY_GM_TO_UBUF_ALIGN_V2_311(DTYPE, pathValue)                                                       \
    void copy_gm_to_ubuf_align_v2(__ubuf__ DTYPE* dst, __gm__ DTYPE* src, uint8_t sid, uint32_t burst_num,               \
        uint32_t lenBurst, uint8_t leftPaddingCount, uint8_t rightPaddingCount, bool dataSelectBit,            \
        uint64_t burstSrcStride, uint32_t burstDstStride)            \
    {                                                                                                              \
        (void)dataSelectBit;                                                                        \
        uint8_t typeLen = sizeof(DTYPE);                                                                           \
        DataCopyAlignV2Compute(pathValue, typeLen, dst, src, sid, burst_num, lenBurst, leftPaddingCount, rightPaddingCount,       \
            burstSrcStride, burstDstStride, PVMemScope::UB, PVMemScope::OUT, false, 0);                                                      \
    }
REGISTER_COPY_GM_TO_UBUF_ALIGN_V2_311(int8_t, 0b00);
REGISTER_COPY_GM_TO_UBUF_ALIGN_V2_311(uint8_t, 0b00);
REGISTER_COPY_GM_TO_UBUF_ALIGN_V2_311(int16_t, 0b01);
REGISTER_COPY_GM_TO_UBUF_ALIGN_V2_311(uint16_t, 0b01);
REGISTER_COPY_GM_TO_UBUF_ALIGN_V2_311(int32_t, 0b10);
REGISTER_COPY_GM_TO_UBUF_ALIGN_V2_311(uint32_t, 0b10);
REGISTER_COPY_GM_TO_UBUF_ALIGN_V2_311(half, 0b01);
REGISTER_COPY_GM_TO_UBUF_ALIGN_V2_311(float, 0b10);

#endif // __DAV_L311__

#if defined (__NPU_ARCH__) && __NPU_ARCH__ == 2201
#define REGISTER_COPY_GM_TO_UBUF_ALIGN(typeBit, pathValue)                                                          \
    void copy_gm_to_ubuf_align_##typeBit(__ubuf__ void* dst, __gm__ void* src, uint8_t sid, uint16_t nBurst,        \
        uint32_t lenBurst, uint8_t leftPadding, uint8_t rightPadding, uint32_t srcGap, uint32_t dstGap)             \
    {                                                                                                               \
        uint8_t typeLen = sizeof(typeBit);                                                                          \
        DataCopyAlignCompute(pathValue, typeLen, dst, src, sid, nBurst, lenBurst, leftPadding, rightPadding,        \
            srcGap, dstGap, PVMemScope::UB, PVMemScope::OUT);                                                       \
    }
REGISTER_COPY_GM_TO_UBUF_ALIGN(b8, 0b00);
REGISTER_COPY_GM_TO_UBUF_ALIGN(b16, 0b01);
REGISTER_COPY_GM_TO_UBUF_ALIGN(b32, 0b10);

#define REGISTER_COPY_UBUF_TO_GM_ALIGN(typeBit, pathValue)                                                          \
    void copy_ubuf_to_gm_align_##typeBit(__gm__ void* dst, __ubuf__ void* src, uint8_t sid, uint16_t nBurst,        \
        uint32_t lenBurst, uint8_t leftPadding, uint8_t rightPadding, uint32_t srcGap, uint32_t dstGap)             \
    {                                                                                                               \
        uint8_t typeLen = sizeof(typeBit);                                                                          \
        DataCopyAlignCompute(pathValue, typeLen, dst, src, sid, nBurst, lenBurst, leftPadding, rightPadding,        \
            srcGap, dstGap, PVMemScope::OUT, PVMemScope::UB);                                                       \
    }
REGISTER_COPY_UBUF_TO_GM_ALIGN(b8, 0b00);
REGISTER_COPY_UBUF_TO_GM_ALIGN(b16, 0b01);
REGISTER_COPY_UBUF_TO_GM_ALIGN(b32, 0b10);
#endif // __NPU_ARCH__ == 2201

#if defined (__NPU_ARCH__) && ( __NPU_ARCH__ == 3002 || __NPU_ARCH__ == 3003)
#define REGISTER_COPY_GM_TO_UBUF_ALIGN_300(DTYPE, pathValue)                                                       \
    void copy_gm_to_ubuf_align(__ubuf__ DTYPE* dst, __gm__ DTYPE* src, uint8_t sid, uint16_t nBurst,               \
        uint32_t lenBurst, uint8_t leftPadding, uint8_t rightPadding, uint32_t srcGap, uint32_t dstGap)            \
    {                                                                                                              \
        uint8_t typeLen = sizeof(DTYPE);                                                                           \
        DataCopyAlignCompute(pathValue, typeLen, dst, src, sid, nBurst, lenBurst, leftPadding, rightPadding,       \
            srcGap, dstGap, PVMemScope::UB, PVMemScope::OUT);                                                      \
    }
REGISTER_COPY_GM_TO_UBUF_ALIGN_300(int8_t, 0b00);
REGISTER_COPY_GM_TO_UBUF_ALIGN_300(uint8_t, 0b00);
REGISTER_COPY_GM_TO_UBUF_ALIGN_300(int16_t, 0b01);
REGISTER_COPY_GM_TO_UBUF_ALIGN_300(uint16_t, 0b01);
REGISTER_COPY_GM_TO_UBUF_ALIGN_300(int32_t, 0b10);
REGISTER_COPY_GM_TO_UBUF_ALIGN_300(uint32_t, 0b10);
REGISTER_COPY_GM_TO_UBUF_ALIGN_300(half, 0b01);
REGISTER_COPY_GM_TO_UBUF_ALIGN_300(float, 0b10);

#define REGISTER_COPY_UBUF_TO_GM_ALIGN_300(DTYPE, pathValue)                                                   \
    void copy_ubuf_to_gm_align(__gm__ DTYPE* dst, __ubuf__ DTYPE* src, uint8_t sid, uint16_t nBurst,           \
        uint32_t lenBurst, uint32_t srcGap, uint32_t dstGap)                                                   \
    {                                                                                                          \
    uint8_t typeLen = sizeof(DTYPE);                                                                           \
    uint8_t leftPadding = 0;                                                                                   \
    uint8_t rightPadding = 0;                                                                                  \
    DataCopyAlignCompute(pathValue, typeLen, dst, src, sid, nBurst, lenBurst, leftPadding, rightPadding,       \
        srcGap, dstGap, PVMemScope::OUT, PVMemScope::UB, 0);                                                   \
    }
REGISTER_COPY_UBUF_TO_GM_ALIGN_300(int8_t, 0b00);
REGISTER_COPY_UBUF_TO_GM_ALIGN_300(uint8_t, 0b00);
REGISTER_COPY_UBUF_TO_GM_ALIGN_300(int16_t, 0b01);
REGISTER_COPY_UBUF_TO_GM_ALIGN_300(uint16_t, 0b01);
REGISTER_COPY_UBUF_TO_GM_ALIGN_300(int32_t, 0b10);
REGISTER_COPY_UBUF_TO_GM_ALIGN_300(uint32_t, 0b10);
REGISTER_COPY_UBUF_TO_GM_ALIGN_300(half, 0b01);
REGISTER_COPY_UBUF_TO_GM_ALIGN_300(float, 0b10);
#endif // __NPU_ARCH__ == 3002

#if defined (__NPU_ARCH__) && ( __NPU_ARCH__ == 3003)


void set_atomic_none()
{
    // reserved for KirinX90 link, will be deleted later
    ASCENDC_LOG(ASCENDC_LOG_ERROR, "KirinX90 not support this API");
}

#define REGISTER_COPY_L1_TO_GM_ALIGN_300(DTYPE, pathValue)                                                     \
    void copy_cbuf_to_gm_align(__gm__ DTYPE* dst, __cbuf__ DTYPE* src, uint8_t sid, uint16_t nBurst,           \
    uint32_t lenBurst, uint32_t srcGap, uint32_t dstGap)                                                       \
{                                                                                                              \
    uint8_t typeLen = sizeof(DTYPE);                                                                           \
    uint8_t leftPadding = 0;                                                                                   \
    uint8_t rightPadding = 0;                                                                                  \
    DataCopyAlignCompute(pathValue, typeLen, dst, src, sid, nBurst, lenBurst, leftPadding, rightPadding,       \
        srcGap, dstGap, PVMemScope::OUT, PVMemScope::L1, 0);                                                   \
}

REGISTER_COPY_L1_TO_GM_ALIGN_300(uint8_t, 0b00);

#define REGISTER_COPY_GM_TO_CBUF_ALIGN_300(DTYPE, pathValue)                                                    \
    void copy_gm_to_cbuf_align(__cbuf__ DTYPE* dst, __gm__ DTYPE* src, uint8_t sid, uint16_t nBurst,            \
        uint32_t lenBurst, uint8_t leftPadding, uint8_t rightPadding, uint32_t srcGap, uint32_t dstGap)         \
    {                                                                                                           \
        uint8_t typeLen = sizeof(DTYPE);                                                                        \
        DataCopyAlignCompute(pathValue, typeLen, dst, src, sid, nBurst, lenBurst, leftPadding, rightPadding,    \
            srcGap, dstGap, PVMemScope::L1, PVMemScope::OUT, 0);                                                \
    }
REGISTER_COPY_GM_TO_CBUF_ALIGN_300(uint8_t, 0b00);
REGISTER_COPY_GM_TO_CBUF_ALIGN_300(uint16_t, 0b01);
REGISTER_COPY_GM_TO_CBUF_ALIGN_300(uint32_t, 0b10);

#endif

#if defined (__NPU_ARCH__) && (__NPU_ARCH__ == 3102 || __NPU_ARCH__ == 3103 || __NPU_ARCH__ == 3113)
#define REGISTER_COPY_GM_TO_UBUF_ALIGN_310(DTYPE, pathValue)                                                    \
    void copy_gm_to_ubuf_align(__ubuf__ DTYPE* dst, __gm__ DTYPE* src, uint8_t sid, uint16_t nBurst,            \
        uint32_t lenBurst, uint8_t leftPadding, uint8_t rightPadding, uint32_t srcGap, uint32_t dstGap)         \
    {                                                                                                           \
        uint8_t typeLen = sizeof(DTYPE);                                                                        \
        DataCopyAlignCompute(pathValue, typeLen, dst, src, sid, nBurst, lenBurst, leftPadding, rightPadding,    \
            srcGap, dstGap, PVMemScope::UB, PVMemScope::OUT, 0);                                                \
    }
REGISTER_COPY_GM_TO_UBUF_ALIGN_310(int8_t, 0b00);
REGISTER_COPY_GM_TO_UBUF_ALIGN_310(uint8_t, 0b00);
REGISTER_COPY_GM_TO_UBUF_ALIGN_310(int16_t, 0b01);
REGISTER_COPY_GM_TO_UBUF_ALIGN_310(uint16_t, 0b01);
REGISTER_COPY_GM_TO_UBUF_ALIGN_310(half, 0b01);
REGISTER_COPY_GM_TO_UBUF_ALIGN_310(int32_t, 0b10);
REGISTER_COPY_GM_TO_UBUF_ALIGN_310(uint32_t, 0b10);
REGISTER_COPY_GM_TO_UBUF_ALIGN_310(float, 0b10);

#define REGISTER_COPY_UBUF_TO_GM_ALIGN_310(DTYPE, pathValue)                                                   \
    void copy_ubuf_to_gm_align(__gm__ DTYPE* dst, __ubuf__ DTYPE* src, uint8_t sid, uint16_t nBurst,           \
    uint32_t lenBurst, uint32_t srcGap, uint32_t dstGap)                                                       \
{                                                                                                              \
    uint8_t typeLen = sizeof(DTYPE);                                                                           \
    uint8_t leftPadding = 0;                                                                                   \
    uint8_t rightPadding = 0;                                                                                  \
    DataCopyAlignCompute(pathValue, typeLen, dst, src, sid, nBurst, lenBurst, leftPadding, rightPadding,       \
        srcGap, dstGap, PVMemScope::OUT, PVMemScope::UB, 0);                                                   \
}
REGISTER_COPY_UBUF_TO_GM_ALIGN_310(int8_t, 0b00);
REGISTER_COPY_UBUF_TO_GM_ALIGN_310(uint8_t, 0b00);
REGISTER_COPY_UBUF_TO_GM_ALIGN_310(int16_t, 0b01);
REGISTER_COPY_UBUF_TO_GM_ALIGN_310(uint16_t, 0b01);
REGISTER_COPY_UBUF_TO_GM_ALIGN_310(half, 0b01);
REGISTER_COPY_UBUF_TO_GM_ALIGN_310(int32_t, 0b10);
REGISTER_COPY_UBUF_TO_GM_ALIGN_310(uint32_t, 0b10);
REGISTER_COPY_UBUF_TO_GM_ALIGN_310(float, 0b10);

#define REGISTER_COPY_GM_TO_CBUF_ALIGN_310(DTYPE, pathValue)                                                    \
    void copy_gm_to_cbuf_align(__cbuf__ DTYPE* dst, __gm__ DTYPE* src, uint8_t sid, uint16_t nBurst,            \
        uint32_t lenBurst, uint8_t leftPadding, uint8_t rightPadding, uint32_t srcGap, uint32_t dstGap)         \
    {                                                                                                           \
        uint8_t typeLen = sizeof(DTYPE);                                                                        \
        DataCopyAlignCompute(pathValue, typeLen, dst, src, sid, nBurst, lenBurst, leftPadding, rightPadding,    \
            srcGap, dstGap, PVMemScope::L1, PVMemScope::OUT, 0);                                                \
    }
REGISTER_COPY_GM_TO_CBUF_ALIGN_310(int8_t, 0b00);
REGISTER_COPY_GM_TO_CBUF_ALIGN_310(uint8_t, 0b00);
REGISTER_COPY_GM_TO_CBUF_ALIGN_310(int16_t, 0b01);
REGISTER_COPY_GM_TO_CBUF_ALIGN_310(uint16_t, 0b01);
REGISTER_COPY_GM_TO_CBUF_ALIGN_310(half, 0b01);
REGISTER_COPY_GM_TO_CBUF_ALIGN_310(int32_t, 0b10);
REGISTER_COPY_GM_TO_CBUF_ALIGN_310(uint32_t, 0b10);
REGISTER_COPY_GM_TO_CBUF_ALIGN_310(float, 0b10);

#define REGISTER_COPY_L1_TO_GM_ALIGN_310(DTYPE, pathValue)                                                     \
    void copy_cbuf_to_gm_align(__gm__ DTYPE* dst, __cbuf__ DTYPE* src, uint8_t sid, uint16_t nBurst,           \
    uint32_t lenBurst, uint32_t srcGap, uint32_t dstGap)                                                       \
{                                                                                                              \
    uint8_t typeLen = sizeof(DTYPE);                                                                           \
    uint8_t leftPadding = 0;                                                                                   \
    uint8_t rightPadding = 0;                                                                                  \
    DataCopyAlignCompute(pathValue, typeLen, dst, src, sid, nBurst, lenBurst, leftPadding, rightPadding,       \
        srcGap, dstGap, PVMemScope::OUT, PVMemScope::L1, 0);                                                   \
}
REGISTER_COPY_L1_TO_GM_ALIGN_310(int8_t, 0b00);
REGISTER_COPY_L1_TO_GM_ALIGN_310(uint8_t, 0b00);
REGISTER_COPY_L1_TO_GM_ALIGN_310(int16_t, 0b01);
REGISTER_COPY_L1_TO_GM_ALIGN_310(uint16_t, 0b01);
REGISTER_COPY_L1_TO_GM_ALIGN_310(half, 0b01);
REGISTER_COPY_L1_TO_GM_ALIGN_310(int32_t, 0b10);
REGISTER_COPY_L1_TO_GM_ALIGN_310(uint32_t, 0b10);
REGISTER_COPY_L1_TO_GM_ALIGN_310(float, 0b10);
#endif // __NPU_ARCH__ == 3102

#if defined (__NPU_ARCH__) && ((__NPU_ARCH__ == 2201) || (__NPU_ARCH__ == 3002) ||                       \
     (__NPU_ARCH__ == 3102) || (__NPU_ARCH__ == 3101) || (__NPU_ARCH__ == 5102))
void copy_cbuf_to_gm(__gm__ void *dst, __cbuf__ void *src, uint8_t sid, uint16_t nBurst, uint16_t lenBurst,
    uint16_t srcStride, uint16_t dstStride)
{
    ASCENDC_LOG(ASCENDC_LOG_DEBUG,
        "%s((__gm__ %s*)dst, (__cbuf__ %s*)src, sid=%hhu, nBurst=%hu, lenBurst=%hu, srcStride=%hu, "
        "dstStride=%hu);",
        __func__, "void", "void", sid, nBurst, lenBurst, srcStride, dstStride);
    DataCopyCompute(dst, src, sid, nBurst, lenBurst, dstStride, srcStride, PVMemScope::OUT, PVMemScope::L1, "void", 0,
        0, BlockMode::BLOCK_MODE_NORMAL, ConvRelu_t::CRMODE_NONE, pad_t::PAD_NONE, 0);
}
#endif

#if defined(__NPU_ARCH__) && (__NPU_ARCH__ == 5102)
#define REGISTER_COPY_L1_TO_BT_FIX(SRC_TYPE)                                                                                    \
    void copy_cbuf_to_bt(uint64_t dst, __cbuf__ SRC_TYPE *src, uint16_t convControl, uint16_t nBurst,                           \
        uint16_t lenBurst, uint16_t sourceGap, uint16_t dstGap, uint8_t fixVal)                                                 \
    {                                                                                                                           \
         CopyL1ToBt(#SRC_TYPE, reinterpret_cast<void *>(dst), src, convControl, nBurst, lenBurst, sourceGap, dstGap,fixVal); \
    }
REGISTER_COPY_L1_TO_BT_FIX(half)
REGISTER_COPY_L1_TO_BT_FIX(bfloat16_t)
REGISTER_COPY_L1_TO_BT_FIX(float)
REGISTER_COPY_L1_TO_BT_FIX(int32_t)
#endif
#if defined (__NPU_ARCH__) && (__NPU_ARCH__ == 3101)
#define REGISTER_COPY_L1_TO_BT(SRC_TYPE)                                                                             \
    void copy_cbuf_to_bt(uint64_t dst, __cbuf__ SRC_TYPE *src, uint16_t convControl, uint16_t nBurst,                \
        uint16_t lenBurst, uint16_t sourceGap, uint16_t dstGap)                                                      \
    {                                                                                                                \
        CopyL1ToBt(#SRC_TYPE, reinterpret_cast<void *>(dst), src, convControl, nBurst, lenBurst, sourceGap, dstGap); \
    }
REGISTER_COPY_L1_TO_BT(half)
REGISTER_COPY_L1_TO_BT(bfloat16_t)
REGISTER_COPY_L1_TO_BT(float)
REGISTER_COPY_L1_TO_BT(int32_t)

#elif defined (__NPU_ARCH__) && ((__NPU_ARCH__ == 2201) || (__NPU_ARCH__ == 3002) ||                     \
       (__NPU_ARCH__ == 3102) || (__NPU_ARCH__ == 3101) || (__NPU_ARCH__ == 5102))

void copy_cbuf_to_bt(uint64_t dst, __cbuf__ void *src, uint16_t convControl, uint16_t nBurst, uint16_t lenBurst,
    uint16_t sourceGap, uint16_t dstGap)
{
    ASCENDC_LOG(ASCENDC_LOG_DEBUG,
        "%s(%s)dst, (__cbuf__ %s*)src, convControl=%hu, nBurst=%hu, lenBurst=%hu, sourceGap=%hu, "
        "dstGap=%hu);",
        __func__, "uint64_t", "void", convControl, nBurst, lenBurst, sourceGap, dstGap);
    DataCopyCompute(reinterpret_cast<void *>(dst), src, static_cast<uint8_t>(convControl << 3), nBurst, lenBurst,
        sourceGap, dstGap, PVMemScope::BT, PVMemScope::L1, "void", 0, 0, BlockMode::BLOCK_MODE_NORMAL,
        ConvRelu_t::CRMODE_NONE, pad_t::PAD_NONE, 0, static_cast<uint8_t>(convControl));
}
#endif

#if defined (__NPU_ARCH__) && ((__NPU_ARCH__ == 2201) || (__NPU_ARCH__ == 3002) ||                       \
     (__NPU_ARCH__ == 3102) || (__NPU_ARCH__ == 3101) || (__NPU_ARCH__ == 5102))
void copy_cbuf_to_fbuf(__fbuf__ void *dst, __cbuf__ void *src, uint16_t nBurst, uint16_t lenBurst,
    uint16_t sourceGap, uint16_t dstGap)
{
    ASCENDC_LOG(ASCENDC_LOG_DEBUG,
        "%s(__fbuf__ %s*)dst, (__cbuf__ %s*)src, nBurst=%hu, lenBurst=%hu, sourceGap=%hu, "
        "dstGap=%hu);",
        __func__, "void", "void", nBurst, lenBurst, sourceGap, dstGap);
    CopyL1ToFbPv(dst, src, nBurst, lenBurst, sourceGap, dstGap);
}
#endif

#define REGISTER_COPY_DEPTHWISE_CC_TO_UBUF(DST_TYPE, SRC_TYPE)                                                  \
    void copy_depthwise_cc_to_ubuf(__ubuf__ DST_TYPE* dst, __cc__ SRC_TYPE* src, uint8_t sid, uint16_t nBurst,  \
        uint16_t lenBurst, uint16_t srcStride, uint16_t dstStride, ConvRelu_t crMode)                           \
    {                                                                                                           \
        ASCENDC_LOG(ASCENDC_LOG_DEBUG,                                                                          \
            "%s((__ubuf__ %s*)dst, (__cc__ %s*)src, sid=%hhu, nBurst=%hu, lenBurst=%hu, srcStride=%hu, "        \
            "dstStride=%hu, crMode=%hhu);",                                                                     \
            __func__, #DST_TYPE, #SRC_TYPE, sid, nBurst, lenBurst, srcStride, dstStride,                        \
            static_cast<uint8_t>(crMode));                                                                      \
        DataCopyCompute(dst, src, sid, nBurst, lenBurst, dstStride, srcStride, PVMemScope::UB, PVMemScope::L0C, \
            #SRC_TYPE, sizeof(DST_TYPE) * ONE_BYTE_BIT_SIZE, sizeof(SRC_TYPE) * ONE_BYTE_BIT_SIZE,              \
            BlockMode::BLOCK_MODE_DEPTHWISE, crMode);                                                           \
    }
REGISTER_COPY_DEPTHWISE_CC_TO_UBUF(half, half);
REGISTER_COPY_DEPTHWISE_CC_TO_UBUF(float, half);
REGISTER_COPY_DEPTHWISE_CC_TO_UBUF(half, float);
REGISTER_COPY_DEPTHWISE_CC_TO_UBUF(float, float);

#define REGISTER_COPY_MATRIX_CC_TO_UBUF(DST_TYPE, SRC_TYPE)                                                     \
    void copy_matrix_cc_to_ubuf(__ubuf__ DST_TYPE* dst, __cc__ SRC_TYPE* src, uint8_t sid, uint16_t nBurst,     \
        uint16_t lenBurst, uint16_t srcStride, uint16_t dstStride, ConvRelu_t crMode)                           \
    {                                                                                                           \
        ASCENDC_LOG(ASCENDC_LOG_DEBUG,                                                                          \
            "%s((__ubuf__ %s*)dst, (__cc__ %s*)src, sid=%hhu, nBurst=%hu, lenBurst=%hu, srcStride=%hu, "        \
            "dstStride=%hu, crMode=%hhu);",                                                                     \
            __func__, #DST_TYPE, #SRC_TYPE, sid, nBurst, lenBurst, srcStride, dstStride,                        \
            static_cast<uint8_t>(crMode));                                                                      \
        DataCopyCompute(dst, src, sid, nBurst, lenBurst, dstStride, srcStride, PVMemScope::UB, PVMemScope::L0C, \
            #SRC_TYPE, sizeof(DST_TYPE) * ONE_BYTE_BIT_SIZE, sizeof(SRC_TYPE) * ONE_BYTE_BIT_SIZE,              \
            BlockMode::BLOCK_MODE_MATRIX, crMode);                                                              \
    }
REGISTER_COPY_MATRIX_CC_TO_UBUF(half, half);
REGISTER_COPY_MATRIX_CC_TO_UBUF(half, float);
REGISTER_COPY_MATRIX_CC_TO_UBUF(float, float);
REGISTER_COPY_MATRIX_CC_TO_UBUF(half, int32_t);
REGISTER_COPY_MATRIX_CC_TO_UBUF(int16_t, int32_t);
REGISTER_COPY_MATRIX_CC_TO_UBUF(int32_t, int32_t);
REGISTER_COPY_MATRIX_CC_TO_UBUF(int8_t, int32_t);
REGISTER_COPY_MATRIX_CC_TO_UBUF(uint32_t, uint32_t);
REGISTER_COPY_MATRIX_CC_TO_UBUF(uint8_t, int32_t);

#define REGISTER_COPY_MATRIX_UBUF_TO_CC(DST_TYPE, SRC_TYPE)                                                     \
    void copy_matrix_ubuf_to_cc(__cc__ DST_TYPE* dst, __ubuf__ SRC_TYPE* src, uint8_t sid, uint16_t nBurst,     \
        uint16_t lenBurst, uint16_t srcStride, uint16_t dstStride, ConvRelu_t crMode)                           \
    {                                                                                                           \
        ASCENDC_LOG(ASCENDC_LOG_DEBUG,                                                                          \
            "%s((__cc__ %s*)dst, (__ubuf__ %s*)src, sid=%hhu, nBurst=%hu, lenBurst=%hu, srcStride=%hu, "        \
            "dstStride=%hu, crMode=%hhu);",                                                                     \
            __func__, #DST_TYPE, #SRC_TYPE, sid, nBurst, lenBurst, srcStride, dstStride,                        \
            static_cast<uint8_t>(crMode));                                                                      \
        DataCopyCompute(dst, src, sid, nBurst, lenBurst, dstStride, srcStride, PVMemScope::L0C, PVMemScope::UB, \
            #SRC_TYPE, sizeof(DST_TYPE) * ONE_BYTE_BIT_SIZE, sizeof(SRC_TYPE) * ONE_BYTE_BIT_SIZE,              \
            BlockMode::BLOCK_MODE_MATRIX, crMode);                                                              \
    }
REGISTER_COPY_MATRIX_UBUF_TO_CC(half, half);
REGISTER_COPY_MATRIX_UBUF_TO_CC(float, float);
REGISTER_COPY_MATRIX_UBUF_TO_CC(float, half);
REGISTER_COPY_MATRIX_UBUF_TO_CC(int32_t, int32_t);
REGISTER_COPY_MATRIX_UBUF_TO_CC(uint32_t, uint32_t);

#define REGISTER_COPY_VECTOR_CC_TO_UBUF(DST_TYPE, SRC_TYPE)                                                     \
    void copy_vector_cc_to_ubuf(__ubuf__ DST_TYPE* dst, __cc__ SRC_TYPE* src, uint8_t sid, uint16_t nBurst,     \
        uint16_t lenBurst, uint16_t srcStride, uint16_t dstStride, ConvRelu_t crMode)                           \
    {                                                                                                           \
        ASCENDC_LOG(ASCENDC_LOG_DEBUG,                                                                          \
            "%s((__ubuf__ %s*)dst, (__cc__ %s*)src, sid=%hhu, nBurst=%hu, lenBurst=%hu, srcStride=%hu, "        \
            "dstStride=%hu, crMode=%hhu);",                                                                     \
            __func__, #DST_TYPE, #SRC_TYPE, sid, nBurst, lenBurst, srcStride, dstStride,                        \
            static_cast<uint8_t>(crMode));                                                                      \
        DataCopyCompute(dst, src, sid, nBurst, lenBurst, dstStride, srcStride, PVMemScope::UB, PVMemScope::L0C, \
            #SRC_TYPE, sizeof(DST_TYPE) * ONE_BYTE_BIT_SIZE, sizeof(SRC_TYPE) * ONE_BYTE_BIT_SIZE,              \
            BlockMode::BLOCK_MODE_VECTOR, crMode);                                                              \
    }
REGISTER_COPY_VECTOR_CC_TO_UBUF(half, half);
REGISTER_COPY_VECTOR_CC_TO_UBUF(half, float);
REGISTER_COPY_VECTOR_CC_TO_UBUF(float, float);
REGISTER_COPY_VECTOR_CC_TO_UBUF(half, int32_t);
REGISTER_COPY_VECTOR_CC_TO_UBUF(int16_t, int32_t);
REGISTER_COPY_VECTOR_CC_TO_UBUF(int32_t, int32_t);
REGISTER_COPY_VECTOR_CC_TO_UBUF(int8_t, int32_t);
REGISTER_COPY_VECTOR_CC_TO_UBUF(uint32_t, uint32_t);
REGISTER_COPY_VECTOR_CC_TO_UBUF(uint8_t, int32_t);

#define REGISTER_COPY_VECTOR_UBUF_TO_CC(DST_TYPE, SRC_TYPE)                                                     \
    void copy_vector_ubuf_to_cc(__cc__ DST_TYPE* dst, __ubuf__ SRC_TYPE* src, uint8_t sid, uint16_t nBurst,     \
        uint16_t lenBurst, uint16_t srcStride, uint16_t dstStride, ConvRelu_t crMode)                           \
    {                                                                                                           \
        ASCENDC_LOG(ASCENDC_LOG_DEBUG,                                                                          \
            "%s((__cc__ %s*)dst, (__ubuf__ %s*)src, sid=%hhu, nBurst=%hu, lenBurst=%hu, srcStride=%hu, "        \
            "dstStride=%hu, crMode=%hhu);",                                                                     \
            __func__, #DST_TYPE, #SRC_TYPE, sid, nBurst, lenBurst, srcStride, dstStride,                        \
            static_cast<uint8_t>(crMode));                                                                      \
        DataCopyCompute(dst, src, sid, nBurst, lenBurst, dstStride, srcStride, PVMemScope::L0C, PVMemScope::UB, \
            #SRC_TYPE, sizeof(DST_TYPE) * ONE_BYTE_BIT_SIZE, sizeof(SRC_TYPE) * ONE_BYTE_BIT_SIZE,              \
            BlockMode::BLOCK_MODE_VECTOR, crMode);                                                              \
    }
REGISTER_COPY_VECTOR_UBUF_TO_CC(half, half);
REGISTER_COPY_VECTOR_UBUF_TO_CC(float, float);
REGISTER_COPY_VECTOR_UBUF_TO_CC(float, half);
REGISTER_COPY_VECTOR_UBUF_TO_CC(int32_t, int32_t);
REGISTER_COPY_VECTOR_UBUF_TO_CC(uint32_t, uint32_t);

#if defined (__NPU_ARCH__) && ((__NPU_ARCH__ == 2201) || (__NPU_ARCH__ == 3002) ||                       \
     (__NPU_ARCH__ == 3102) || (__NPU_ARCH__ == 3101) || (__NPU_ARCH__ == 5102))
#define REGISTER_COPY_MATRIX_CBUF_TO_CC(DST_TYPE, SRC_TYPE)                                                       \
    void copy_matrix_cbuf_to_cc(__cc__ DST_TYPE* dst, __ubuf__ SRC_TYPE* src, uint16_t nBurst, uint16_t lenBurst, \
        uint16_t srcStride, uint16_t dstStride)                                                                   \
    {                                                                                                             \
        ASCENDC_LOG(ASCENDC_LOG_DEBUG,                                                                            \
            "%s((__cc__ %s*)dst, (__ubuf__ %s*)src, nBurst=%hu, lenBurst=%hu, srcStride=%hu, "                    \
            "dstStride=%hu);",                                                                                    \
            __func__, #DST_TYPE, #SRC_TYPE, nBurst, lenBurst, srcStride, dstStride);                              \
        DataCopyCompute(dst, src, 0, nBurst, lenBurst, dstStride, srcStride, PVMemScope::L0C, PVMemScope::L1,     \
            #SRC_TYPE, sizeof(DST_TYPE) * ONE_BYTE_BIT_SIZE, sizeof(SRC_TYPE) * ONE_BYTE_BIT_SIZE,                \
            BlockMode::BLOCK_MODE_MATRIX, ConvRelu_t::CRMODE_NONE, pad_t::PAD_NONE, 0);                           \
    }

REGISTER_COPY_MATRIX_CBUF_TO_CC(bfloat16_t, bfloat16_t);
REGISTER_COPY_MATRIX_CBUF_TO_CC(bfloat16_t, float);
REGISTER_COPY_MATRIX_CBUF_TO_CC(half, half);
REGISTER_COPY_MATRIX_CBUF_TO_CC(half, float);
REGISTER_COPY_MATRIX_CBUF_TO_CC(float, float);
REGISTER_COPY_MATRIX_CBUF_TO_CC(int32_t, int32_t);
REGISTER_COPY_MATRIX_CBUF_TO_CC(uint32_t, uint32_t);
#endif

#if defined (__NPU_ARCH__) && __NPU_ARCH__ == 2201
uint64_t GetVcopyExtent(ModelFactory& modelFactory, uint16_t repeatTimes, uint16_t blkStride, uint16_t repStride,
    uint16_t blockLen)
{
    if (repeatTimes == 0) {
        return 0;
    }
    uint32_t maskLow = modelFactory.GetMaskLow();
    uint32_t maskHigh = modelFactory.GetMaskHigh();
    uint32_t blkNumLastRep = (maskLow + blockLen - 1) / blockLen;
    uint32_t eleNumLastBlk = ((maskLow % blockLen) != 0) ? (maskLow % blockLen) : blockLen;
    uint64_t maxOffset =
        ((repeatTimes - 1) * repStride + (blkNumLastRep - 1) * blkStride) * blockLen + eleNumLastBlk;
    ASCENDC_LOG(ASCENDC_LOG_DEBUG,
        "maskLow_=%u, maskHigh_=%u, blkNumLastRep=%u, eleNumLastBlk=%u, maxOffset=%lu", maskLow,
        maskHigh, blkNumLastRep, eleNumLastBlk, maxOffset);
    return maxOffset;
}

template <typename T>
void VcopyComputeCCE(std::string dataType, T* dst, T* src, uint8_t repeat, uint16_t dstStride, uint16_t srcStride,
    uint16_t dstRepeatSize, uint16_t srcRepeatSize, uint32_t subCoreId = 1)
{
    ModelFactory& modelFactory = ModelFactory::Instance();
    modelFactory.SetSubCoreId(subCoreId);

    uint64_t dstLen = 0;
    uint64_t srcLen = 0;

    int32_t c0Count = AscendCUtils::GetC0Count(sizeof(T));
    if (modelFactory.GetMaskMode() == 1) {
        dstLen = GetVcopyExtent(modelFactory, repeat, dstStride, dstRepeatSize, c0Count);
        srcLen = GetVcopyExtent(modelFactory, repeat, srcStride, srcRepeatSize, c0Count);
    } else {
        dstLen = modelFactory.GetVectorExtent(repeat, dstStride, dstRepeatSize, c0Count);
        srcLen = modelFactory.GetVectorExtent(repeat, srcStride, srcRepeatSize, c0Count);
    }

    uint64_t writeMemAddr = dstLen * sizeof(T);
    uint64_t readMemAddr = 0;
    encoding::VcopyEncoding encoding(dataType, repeat, dstStride, srcStride, dstRepeatSize, srcRepeatSize);
    GPRRegPairList gprRegPairList {
        { static_cast<uint64_t>(encoding.xd), readMemAddr },
        { static_cast<uint64_t>(encoding.xn), writeMemAddr },
        { static_cast<uint64_t>(encoding.xt), encoding.xtValue },
    };

    SPRRegPairList sprRegPairList { { "MASK0", modelFactory.GetMaskLow() }, { "MASK1", modelFactory.GetMaskHigh() } };

    modelFactory.SetGPRRegisters(gprRegPairList);
    modelFactory.SetSPRRegisters(sprRegPairList);
    modelFactory.SetInput(writeMemAddr, PVMemScope::UB, src, srcLen * sizeof(T));
    modelFactory.SetInput(readMemAddr, PVMemScope::UB, dst, dstLen * sizeof(T));
    modelFactory.Run(encoding.instrValue);
    modelFactory.GetOutput(readMemAddr, PVMemScope::UB, dst, dstLen * sizeof(T));
}

#define REGISTER_VCOPY(TYPE)                                                                                         \
    void vcopy(TYPE* dst, TYPE* src, uint8_t repeat, uint16_t dstStride, uint16_t srcStride, uint16_t dstRepeatSize, \
        uint16_t srcRepeatSize)                                                                                      \
    {                                                                                                                \
        ASCENDC_LOG(ASCENDC_LOG_DEBUG,                                                                               \
            "%s((__ubuf__ %s*)dst, (__ubuf__ %s*)src, repeat=%hhu, dstStride=%hu, "                                  \
            "srcStride=%hu, dstRepeatSize=%hu, srcRepeatSize=%hu);",                                                 \
            __func__, #TYPE, #TYPE, repeat, dstStride, srcStride, dstRepeatSize, srcRepeatSize);                     \
        VcopyComputeCCE(#TYPE, dst, src, repeat, dstStride, srcStride, dstRepeatSize, srcRepeatSize);                \
    }

REGISTER_VCOPY(int16_t);
REGISTER_VCOPY(uint16_t);
REGISTER_VCOPY(int32_t);
REGISTER_VCOPY(uint32_t);
#endif

#if defined (__NPU_ARCH__) && (__NPU_ARCH__ == 2201 || __NPU_ARCH__ == 3102 || (__NPU_ARCH__ == 3101) ||    \
    __NPU_ARCH__ == 3002 || (__NPU_ARCH__ == 5102) || (__NPU_ARCH__ == 3003))
void set_mov_pad_val(uint64_t padValue)
{
    g_isSetPad = true;
    g_padValue = padValue;
}
#endif // #if __NPU_ARCH__ == 2201 || (__NPU_ARCH__ == 3102 ||
       // (__NPU_ARCH__ == 3101) || __NPU_ARCH__ ==
       // 3002 || (__NPU_ARCH__ == 5102)

#if defined (__NPU_ARCH__) && (__NPU_ARCH__ == 3102 || __NPU_ARCH__ == 5102)
void set_pad_val_outtoub(uint64_t padValue)
{
    g_isSetPad = true;
    g_padValue = padValue;
}

void set_pad_val_outtol1(uint64_t padValue)
{
    g_isSetPad = true;
    g_padValue = padValue;
}
#endif

#if defined (__NPU_ARCH__) && ((__NPU_ARCH__ == 3101) || (__NPU_ARCH__ == 5102))
namespace {
void ExtractNDDMAPaddingInfo(uint64_t config, uint8_t loopLpSize[], uint8_t loopRpSize[])
{
    constexpr uint8_t nextOffsetPos = 8;
    constexpr uint8_t nddmaDim = 5;
    for (uint8_t idx = 1, offset = 0; idx < nddmaDim; idx++, offset += nextOffsetPos) {
        loopLpSize[idx] = (config >> offset) & 0xff;
        offset += nextOffsetPos;
        loopRpSize[idx] = (config >> offset) & 0xff;
    }
}
}

namespace {
void DataCopyNDDMACompute(void *dst, void *src, uint8_t sid, uint32_t loop0Size, uint32_t loop1Size, uint32_t loop2Size,
    uint32_t loop3Size, uint32_t loop4Size, uint8_t loop0LpSize, uint8_t loop0RpSize, bool constantPaddingCtl,
    uint8_t l2CacheCtl, const std::string &byteType, uint32_t byteSize)
{
    constexpr uint8_t nddmaDim = 5;
    uint8_t typeOp = AscendC::encoding::GlobalParams::Instance().dataBtypeMap.at(byteType);

    uint64_t srcStrides[nddmaDim] = {0};
    uint32_t dstStrides[nddmaDim] = {0};
    uint32_t loopSize[nddmaDim] = {0};
    uint8_t loopLpSize[nddmaDim] = {0};
    uint8_t loopRpSize[nddmaDim] = {0};

    uint64_t loopStrides[nddmaDim] = {0};
    uint64_t padCount = 0;
    loopSize[0] = loop0Size;
    loopSize[1] = loop1Size;
    loopSize[2] = loop2Size;
    loopSize[3] = loop3Size;
    loopSize[4] = loop4Size;
    loopLpSize[0] = loop0LpSize;
    loopRpSize[0] = loop0RpSize;
    ModelFactory &modelFactory = ModelFactory::Instance();
    #if defined (__NPU_ARCH__) && (__NPU_ARCH__ == 5102)
        modelFactory.SetSubCoreId(0);
    #else
        modelFactory.SetSubCoreId(1);
    #endif

    modelFactory.GetSPRRegister(SPR_LOOP0_STRIDE_NDDMA, &loopStrides[0]);
    modelFactory.GetSPRRegister(SPR_LOOP1_STRIDE_NDDMA, &loopStrides[1]);
    modelFactory.GetSPRRegister(SPR_LOOP2_STRIDE_NDDMA, &loopStrides[2]);
    modelFactory.GetSPRRegister(SPR_LOOP3_STRIDE_NDDMA, &loopStrides[3]);
    modelFactory.GetSPRRegister(SPR_LOOP4_STRIDE_NDDMA, &loopStrides[4]);
    modelFactory.GetSPRRegister(SPR_PAD_CNT_NDDMA, &padCount);

    ExtractNDDMAPaddingInfo(padCount, loopLpSize, loopRpSize);

    constexpr uint8_t leftUnusedBits = 4;
    constexpr uint8_t rightShiftBits = 24;
    for (uint8_t idx = 0; idx < nddmaDim; idx++) {
        srcStrides[idx] = (loopStrides[idx] << leftUnusedBits) >> rightShiftBits;
        dstStrides[idx] = loopStrides[idx] & 0xfffff;
    }
    // Calculates max offset of src and dst.
    uint64_t srcLen = 1;
    uint64_t dstLen = 1;

    for (int8_t idx = nddmaDim - 1; idx >= 0; idx--) {
        srcLen += srcStrides[idx] * (loopSize[idx] - 1);
        dstLen += dstStrides[idx] *
            (static_cast<uint32_t>(loopLpSize[idx]) + static_cast<uint32_t>(loopRpSize[idx]) + loopSize[idx] - 1);
    }
    srcLen *= byteSize;
    dstLen *= byteSize;

    uint64_t writeMemAddr = 0;
    uint64_t readMemAddr = 0;

    encoding::DataCopyNDDMAEncoding encoding(typeOp, sid, loop0Size, loop1Size, loop2Size, loop3Size, loop4Size,
        loop0LpSize, loop0RpSize, constantPaddingCtl, l2CacheCtl);

    GPRRegPairList gprRegPairList{
        { static_cast<uint64_t>(encoding.xd), readMemAddr },
        { static_cast<uint64_t>(encoding.xn), writeMemAddr },
        { static_cast<uint64_t>(encoding.xm), encoding.xmValue },
        { static_cast<uint64_t>(encoding.xt), encoding.xtValue },
    };
    modelFactory.SetGPRRegisters(gprRegPairList);
    modelFactory.SetInput(writeMemAddr, PVMemScope::OUT, src, srcLen);
    modelFactory.SetInput(readMemAddr, PVMemScope::UB, dst, dstLen);

    modelFactory.Run(encoding.instrValue);

    modelFactory.GetOutput(readMemAddr, PVMemScope::UB, dst, dstLen);
}
}

#define REGISTER_NDDMA_OUT_TO_UB(type, byte)                                                                           \
    void nddma_out_to_ub_##type(__ubuf__ void *dst, __gm__ void *src, uint8_t sid, uint32_t loop0_size,                \
        uint32_t loop1_size, uint32_t loop2_size, uint32_t loop3_size, uint32_t loop4_size, uint8_t loop0_lp_size,     \
        uint8_t loop0_rp_size, bool constant_padding_ctl, uint8_t l2_cache_ctl)                                        \
    {                                                                                                                  \
        DataCopyNDDMACompute(dst, src, sid, loop0_size, loop1_size, loop2_size, loop3_size, loop4_size, loop0_lp_size, \
            loop0_rp_size, constant_padding_ctl, l2_cache_ctl, #type, byte);                                           \
    }

REGISTER_NDDMA_OUT_TO_UB(b8, 1)
REGISTER_NDDMA_OUT_TO_UB(b16, 2)
REGISTER_NDDMA_OUT_TO_UB(b32, 4)

void set_loop0_stride_nddma(uint64_t config)
{
    ModelFactory::Instance().SetSPRRegister(SPR_LOOP0_STRIDE_NDDMA, config);
}

void set_loop1_stride_nddma(uint64_t config)
{
    ModelFactory::Instance().SetSPRRegister(SPR_LOOP1_STRIDE_NDDMA, config);
}

void set_loop2_stride_nddma(uint64_t config)
{
    ModelFactory::Instance().SetSPRRegister(SPR_LOOP2_STRIDE_NDDMA, config);
}

void set_loop3_stride_nddma(uint64_t config)
{
    ModelFactory::Instance().SetSPRRegister(SPR_LOOP3_STRIDE_NDDMA, config);
}

void set_loop4_stride_nddma(uint64_t config)
{
    ModelFactory::Instance().SetSPRRegister(SPR_LOOP4_STRIDE_NDDMA, config);
}

void set_pad_cnt_nddma(uint64_t config)
{
    ModelFactory::Instance().SetSPRRegister(SPR_PAD_CNT_NDDMA, config);
}

void set_pad_val_nddma(uint64_t config)
{
    ModelFactory::Instance().SetSPRRegister(SPR_PAD_VAL_NDDMA, config);
}

void set_pcie_rd_ctrl(uint64_t config) {
    (void)config;
}

void set_loop_size_outtoub(uint64_t config)
{
    ModelFactory::Instance().SetSPRRegister(SPR_LOOP_SIZE_OUTTOUB, config);
}

void set_loop1_stride_outtoub(uint64_t config)
{
    ModelFactory::Instance().SetSPRRegister(SPR_LOOP1_STRIDE_OUTTOUB, config);
}

void set_loop2_stride_outtoub(uint64_t config)
{
    ModelFactory::Instance().SetSPRRegister(SPR_LOOP2_STRIDE_OUTTOUB, config);
}

void set_loop_size_ubtoout(uint64_t config)
{
    ModelFactory::Instance().SetSPRRegister(SPR_LOOP_SIZE_UBTOOUT, config);
}

void set_loop1_stride_ubtoout(uint64_t config)
{
    ModelFactory::Instance().SetSPRRegister(SPR_LOOP1_STRIDE_UBTOOUT, config);
}

void set_loop2_stride_ubtoout(uint64_t config)
{
    ModelFactory::Instance().SetSPRRegister(SPR_LOOP2_STRIDE_UBTOOUT, config);
}
#endif
} // namespace AscendC
