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
 * \file kernel_operator_mm_debug.cpp
 * \brief
 */
#include "kernel_utils.h"
#include "encoding/instr_encoding.h"
#include "model/model_factory.h"
#include "common_cpu/kernel_operator_mm_debug_common.h"
#include "ascendc_log.h"

namespace AscendC {
bool g_biasConvFlag = false;

template <typename T>
void CheckLoad3dV1Param(const LoadData3DParamsV1<T>& intriParams)
{
    for (int32_t i = 0; i < PAD_SIZE; ++i) {
        ASSERT(MAX_LOAD3D_PAD >= intriParams.padList[i]);
        ASSERT(intriParams.padList[i] >= MIN_LOAD3D_PAD);
    }
    ASSERT(intriParams.strideH >= MIN_LOAD3D_STRIDE);
    ASSERT(MAX_LOAD3D_FILTER >= intriParams.filterW);
    ASSERT(intriParams.filterW >= MIN_LOAD3D_FILTER);
    ASSERT(MAX_LOAD3D_FILTER >= intriParams.filterH);
    ASSERT(intriParams.filterH >= MIN_LOAD3D_FILTER);
    ASSERT(MAX_LOAD3D_FILTER >= intriParams.dilationFilterW);
    ASSERT(intriParams.dilationFilterW >= MIN_LOAD3D_DILATION_FILTER);
    ASSERT(MAX_LOAD3D_FILTER >= intriParams.dilationFilterH);
    ASSERT(intriParams.dilationFilterH >= MIN_LOAD3D_DILATION_FILTER);
    ASSERT(MAX_REPEAT_TIMES >= intriParams.repeatTime);
    ASSERT(intriParams.repeatTime >= MIN_LOAD3D_REPEAT_TIMES);
}

void Load2dv1PvImpl(void* dst, void* src, const UnaryPvParams<DataType>& pvParams, const LoadData2DParams& intriParams)
{
    uint32_t dstID = 0;
    if (pvParams.dstScope == PVMemScope::L0A) {
        dstID = 0;
    } else if (pvParams.dstScope == PVMemScope::L0B) {
        dstID = 1;
    } else if (pvParams.dstScope == PVMemScope::L1) {
        dstID = 0b10;
    } else {
        ASSERT(false && "dst scope unsupported.");
    }

    uint32_t srcID = 0;
    if (pvParams.srcScope == PVMemScope::L1) {
        srcID = 0;
    } else if (pvParams.srcScope == PVMemScope::OUT) {
        srcID = 1;
    }

    uint32_t dataType = static_cast<uint8_t>(pvParams.dstType);

    encoding::LoadSrcToDst2DEncoding encoding(dstID, dataType, srcID, static_cast<uint8_t>(Load2dv1AddrCalMode::INCR),
        intriParams);
    GPRRegPairList gprRegPairList {
        { static_cast<uint64_t>(encoding.xd), pvParams.readMemAddr },
        { static_cast<uint64_t>(encoding.xn), pvParams.writeMemAddr },
        { static_cast<uint64_t>(encoding.xm), encoding.xmValue },
    };
    SPRRegPairList sprRegPairList {
        { "MASK0", UINT64_MAX },
        { "MASK1", UINT64_MAX },
    };
    ModelFactory& modelFactory = ModelFactory::Instance();
    modelFactory.SetSubCoreId(0);
    modelFactory.SetGPRRegisters(gprRegPairList);
    modelFactory.SetSPRRegisters(sprRegPairList);
    modelFactory.SetInput(pvParams.writeMemAddr, pvParams.srcScope, src, pvParams.srcLen);
    modelFactory.SetInput(pvParams.readMemAddr, pvParams.dstScope, dst, pvParams.dstLen);
    modelFactory.Run(encoding.instrValue);
    modelFactory.GetOutput(pvParams.readMemAddr, pvParams.dstScope, dst, pvParams.dstLen);
}

#if defined (__NPU_ARCH__) && ((__NPU_ARCH__ == 2201) || (__NPU_ARCH__ == 3002) ||                       \
     (__NPU_ARCH__ == 3102) || (__NPU_ARCH__ == 3101) || (__NPU_ARCH__ == 5102))
void Load2dv1PvTransposeImpl(void* dst, void* src, const UnaryPvParams<DataType>& pvParams,
    const LoadData2dTransposeParams& intriParams)
{
    uint32_t dstID = 0;
    if (pvParams.dstScope == PVMemScope::L0A) {
        dstID = 0;
    } else if (pvParams.dstScope == PVMemScope::L0B) {
        dstID = 1;
    } else {
        ASSERT(false && "dst scope only support l0a/l0b.");
    }

    uint32_t dataType = static_cast<uint8_t>(pvParams.dstType);

    encoding::LoadSrcToDst2DTransEncoding encoding(dstID, dataType, static_cast<uint8_t>(Load2dv1AddrCalMode::INCR),
        intriParams);
    GPRRegPairList gprRegPairList {
        { static_cast<uint64_t>(encoding.xd), pvParams.readMemAddr },
        { static_cast<uint64_t>(encoding.xn), pvParams.writeMemAddr },
        { static_cast<uint64_t>(encoding.xm), encoding.xmValue },
        { static_cast<uint64_t>(encoding.xt), encoding.xtValue },
    };
    SPRRegPairList sprRegPairList {
        { "MASK0", UINT64_MAX },
        { "MASK1", UINT64_MAX },
    };
    ModelFactory& modelFactory = ModelFactory::Instance();
    modelFactory.SetSubCoreId(0);
    modelFactory.SetGPRRegisters(gprRegPairList);
    modelFactory.SetSPRRegisters(sprRegPairList);
    modelFactory.SetInput(pvParams.writeMemAddr, pvParams.srcScope, src, pvParams.srcLen);
    modelFactory.SetInput(pvParams.readMemAddr, pvParams.dstScope, dst, pvParams.dstLen);
    modelFactory.Run(encoding.instrValue);
    modelFactory.GetOutput(pvParams.readMemAddr, pvParams.dstScope, dst, pvParams.dstLen);
}
#endif

template <typename T>
void Load2DPv(T* dst, T* src, Hardware dstPos, Hardware srcPos, const LoadData2DParams& loadDataParams)
{
    CheckLoad2dParam(loadDataParams);

    const PVMemScope srcScope = GetPvMemType(srcPos);
    const PVMemScope dstScope = GetPvMemType(dstPos);

    DataType dataType = InferDataType<T>();

    int32_t dataLen = (loadDataParams.repeatTimes - 1) * loadDataParams.srcStride + 1;

    struct UnaryPvParams<DataType> pvParams;
    // unit byte
    pvParams.srcLen = (loadDataParams.startIndex + dataLen) * BYTE_PER_FRACTAL;
    // c100 does not support dst gap
    pvParams.dstLen = loadDataParams.repeatTimes * BYTE_PER_FRACTAL +
        (loadDataParams.repeatTimes - 1) * loadDataParams.dstGap * BYTE_PER_FRACTAL;
    pvParams.dstScope = dstScope;
    pvParams.srcScope = srcScope;
    pvParams.dstType = dataType;
    pvParams.srcType = dataType;
    pvParams.readMemAddr = 0;
    pvParams.writeMemAddr = 0;

    Load2dv1PvImpl(static_cast<void*>(dst), static_cast<void*>(src), pvParams, loadDataParams);
}

#if defined (__NPU_ARCH__) && ((__NPU_ARCH__ == 2201) || (__NPU_ARCH__ == 3002) ||                       \
     (__NPU_ARCH__ == 3102) || (__NPU_ARCH__ == 3101) || (__NPU_ARCH__ == 5102))
template <typename T>
void Load2DTransposePv(T* dst, T* src, Hardware dstPos, Hardware srcPos,
    const LoadData2dTransposeParams& loadDataParams)
{
    const PVMemScope srcScope = GetPvMemType(srcPos);
    const PVMemScope dstScope = GetPvMemType(dstPos);

    DataType dataType = InferDataType<T>();
    int fracNum = 1;
    if constexpr (IsSameType<T, int4b_t>::value) {
        fracNum = B4_FRACT_NUM;
    } else if constexpr (sizeof(T) == sizeof(int16_t)) {
        fracNum = 1;
    } else if constexpr (sizeof(T) == sizeof(int8_t)) {
        fracNum = B8_FRACT_NUM;
    } else if constexpr (sizeof(T) == sizeof(int32_t)) {
        fracNum = B32_FRACT_NUM;
    } else {
        ASSERT(false && "Unsupported dataType for Load2DTranspose.");
    }
    int32_t dataLen = (loadDataParams.repeatTimes - 1) * loadDataParams.srcStride + 1;

    struct UnaryPvParams<DataType> pvParams;
    // unit byte
    pvParams.srcLen = (loadDataParams.startIndex + dataLen) * fracNum * BYTE_PER_FRACTAL;
    // c100 does not support dst gap
    if constexpr (sizeof(T) == sizeof(int16_t)) {
        pvParams.dstLen = (loadDataParams.repeatTimes - 1) * (loadDataParams.dstGap + 1) * BYTE_PER_FRACTAL +
            fracNum * BYTE_PER_FRACTAL;
    } else {
        pvParams.dstLen = (loadDataParams.dstFracGap + 1 + 1) * (fracNum - 1) * BYTE_PER_FRACTAL +
            (loadDataParams.repeatTimes - 1) * (loadDataParams.dstGap + 1) * BYTE_PER_FRACTAL;
    }
    if constexpr (IsSameType<T, int4b_t>::value) {
        pvParams.dstLen = pvParams.srcLen;
    }
    pvParams.dstScope = dstScope;
    pvParams.srcScope = srcScope;
    pvParams.dstType = dataType;
    pvParams.srcType = dataType;
    pvParams.readMemAddr = 0;
    pvParams.writeMemAddr = 0;

    Load2dv1PvTransposeImpl(static_cast<void*>(dst), static_cast<void*>(src), pvParams, loadDataParams);
}
#endif

/* **************************************** load3dv1 ****************************************** */
template <typename T>
void Load3dv1(void* dst, void* src, const UnaryPvParams<DataType>& pvParams, const LoadData3DParamsV1<T>& intriParams)
{
    uint32_t dst0 = LOAD3D_DST0_SCOPE_MAP.at(pvParams.dstScope);
    uint32_t dst1 = LOAD3D_DST1_SCOPE_MAP.at(pvParams.dstScope);

    encoding::LoadL1ToDst3Dv1Encoding<T> encoding(dst0, dst1, static_cast<uint32_t>(pvParams.dstType), intriParams);
    GPRRegPairList gprRegPairList {
        { static_cast<uint64_t>(encoding.xd), pvParams.readMemAddr },
        { static_cast<uint64_t>(encoding.xn), pvParams.writeMemAddr },
        { static_cast<uint64_t>(encoding.xm), encoding.xmValue },
        { static_cast<uint64_t>(encoding.xt), encoding.xtValue },
    };
    SPRRegPairList sprRegPairList {
        { "MASK0", pvParams.iMASK0 },
        { "MASK1", pvParams.iMASK1 },
        { "FMATRIX", ModelFactory::Instance().GetSprFMatrix() },
        { "L1_3D_SIZE", ModelFactory::Instance().GetSprL13DSize() },
        { "PADDING", ModelFactory::Instance().GetSprPadding() },
    };

    ModelFactory& modelFactory = ModelFactory::Instance();
    modelFactory.SetSubCoreId(0);
    modelFactory.SetGPRRegisters(gprRegPairList);
    modelFactory.SetSPRRegisters(sprRegPairList);
    modelFactory.SetInput(pvParams.writeMemAddr, pvParams.srcScope, src, pvParams.srcLen);
    modelFactory.SetInput(pvParams.readMemAddr, pvParams.dstScope, dst, pvParams.dstLen);
    modelFactory.Run(encoding.instrValue);
    modelFactory.GetOutput(pvParams.readMemAddr, pvParams.dstScope, dst, pvParams.dstLen);
}

template <typename T>
void Load3DV1Pv(T* dst, T* src, Hardware dstPos, Hardware srcPos, const LoadData3DParamsV1<T>& loadDataParams)
{
    CheckLoad3dV1Param<T>(loadDataParams);

    const PVMemScope dstScope = GetPvMemType(dstPos);
    const PVMemScope srcScope = GetPvMemType(srcPos);

    DataType dataType = InferDataType<T>();

    int32_t dstExtent;
    if (loadDataParams.repeatMode == 0) {
        dstExtent = loadDataParams.repeatTime * BYTE_PER_FRACTAL;
    } else {
        dstExtent = (loadDataParams.repeatTime - 1) * loadDataParams.jumpStride * BYTE_PER_FRACTAL + BYTE_PER_FRACTAL;
    }

    struct UnaryPvParams<DataType> pvParams;
    pvParams.dstLen = dstExtent;
    pvParams.srcLen = TOTAL_L1_SIZE;
    pvParams.dstScope = dstScope;
    pvParams.srcScope = srcScope;
    pvParams.dstType = dataType;
    pvParams.srcType = dataType;
    pvParams.readMemAddr = 0;
    pvParams.writeMemAddr = 0;

    Load3dv1<T>(static_cast<void*>(dst), static_cast<void*>(src), pvParams, loadDataParams);
}

/* **************************************** load3dv2 ****************************************** */
template <typename T>
void Load3dv2(void* dst, void* src, const UnaryPvParams<DataType>& pvParams, const LoadData3DParamsV2<T>& intriParams)
{
    uint32_t dst0 = LOAD3D_DST0_SCOPE_MAP.at(pvParams.dstScope);
    uint32_t dst1 = LOAD3D_DST1_SCOPE_MAP.at(pvParams.dstScope);

    uint32_t dataType0 = 0;
    uint32_t dataType1 = 0;
    if (pvParams.dstType == DataType::B8) {
        dataType0 = 0;
        dataType1 = 0;
    } else if (pvParams.dstType == DataType::F16) {
        dataType0 = 1;
        dataType1 = 0;
    } else if (pvParams.dstType == DataType::B32) {
        dataType0 = 1;
        dataType1 = 1;
    } else if (pvParams.dstType == DataType::B4) {
        dataType0 = 0;
        dataType1 = 1;
    }

    encoding::LoadL1ToDst3Dv2Encoding<T> encoding(dst0, dst1, dataType0, dataType1, intriParams);
    GPRRegPairList gprRegPairList {
        { static_cast<uint64_t>(encoding.xd), pvParams.readMemAddr },
        { static_cast<uint64_t>(encoding.xn), pvParams.writeMemAddr },
        { static_cast<uint64_t>(encoding.xm), encoding.xmValue },
        { static_cast<uint64_t>(encoding.xt), encoding.xtValue },
    };
    SPRRegPairList sprRegPairList {
        { "MASK0", pvParams.iMASK0 },
        { "MASK1", pvParams.iMASK1 },
        { "L1_3D_SIZE", ModelFactory::Instance().GetSprL13DSize() },
        { "PADDING", ModelFactory::Instance().GetSprPadding() },
    };

    ModelFactory& modelFactory = ModelFactory::Instance();
    modelFactory.SetSubCoreId(0);
    modelFactory.SetGPRRegisters(gprRegPairList);
    modelFactory.SetSPRRegisters(sprRegPairList);
#if defined (__NPU_ARCH__) && ((__NPU_ARCH__ == 2201) || (__NPU_ARCH__ == 3002) ||                       \
     (__NPU_ARCH__ == 3102) || (__NPU_ARCH__ == 3101) || (__NPU_ARCH__ == 5102))
    if (intriParams.fMatrixCtrl) {
        modelFactory.SetSPRRegisters({ { "FMATRIX_B", ModelFactory::Instance().GetSprFMatrixB() } });
    } else {
        modelFactory.SetSPRRegisters({ { "FMATRIX", ModelFactory::Instance().GetSprFMatrix() } });
    }
#else
    modelFactory.SetSPRRegisters({ { "FMATRIX", ModelFactory::Instance().GetSprFMatrix() } });
#endif
    modelFactory.SetInput(pvParams.writeMemAddr, PVMemScope::L1, src, pvParams.srcLen);
    modelFactory.SetInput(pvParams.readMemAddr, pvParams.dstScope, dst, pvParams.dstLen);
    modelFactory.Run(encoding.instrValue);
    modelFactory.GetOutput(pvParams.readMemAddr, pvParams.dstScope, dst, pvParams.dstLen);
}

template <typename T>
void Load3DV2Pv(T* dst, T* src, Hardware dstPos, Hardware srcPos, const LoadData3DParamsV2<T>& loadDataParams)
{
    CheckLoad3dV2Param<T>(loadDataParams);

#if defined (__NPU_ARCH__) && ((__NPU_ARCH__ == 2201) || (__NPU_ARCH__ == 3002) ||                       \
     (__NPU_ARCH__ == 3102) || (__NPU_ARCH__ == 3101) || (__NPU_ARCH__ == 5102))
    CheckLoad3dV2Dst<T>(dstPos);
#endif
    const PVMemScope dstScope = GetPvMemType(dstPos);
    const PVMemScope srcScope = GetPvMemType(srcPos);

    DataType dataType = InferDataType<T>();

    uint32_t l1W = 0;
    uint32_t l1H = 0;
    uint32_t fMatrixBitWidth = 16;
#if defined (__NPU_ARCH__) && ((__NPU_ARCH__ == 2201) || (__NPU_ARCH__ == 3002) ||                       \
     (__NPU_ARCH__ == 3102) || (__NPU_ARCH__ == 3101) || (__NPU_ARCH__ == 5102))
    if (!loadDataParams.fMatrixCtrl) {
        l1W = ModelFactory::Instance().GetSprFMatrix() & 0xffff;
        l1H = (ModelFactory::Instance().GetSprFMatrix() >> fMatrixBitWidth) & 0xffff;
    } else {
        l1W = ModelFactory::Instance().GetSprFMatrixB() & 0xffff;
        l1H = (ModelFactory::Instance().GetSprFMatrixB() >> fMatrixBitWidth) & 0xffff;
    }
#else
    l1W = ModelFactory::Instance().GetSprFMatrix() & 0xffff;
    l1H = (ModelFactory::Instance().GetSprFMatrix() >> fMatrixBitWidth) & 0xffff;
#endif

    ASSERT(l1W > 0);
    ASSERT(l1H > 0);
    int32_t dstExtent = loadDataParams.mExtension * loadDataParams.kExtension * sizeof(T);
    int32_t srcExtent = l1W * l1H * loadDataParams.channelSize * sizeof(T);

    struct UnaryPvParams<DataType> pvParams;
    pvParams.dstLen = dstExtent;
    pvParams.srcLen = srcExtent;
    pvParams.dstScope = dstScope;
    pvParams.srcScope = srcScope;
    pvParams.dstType = dataType;
    pvParams.srcType = dataType;
    pvParams.readMemAddr = 0;
    pvParams.writeMemAddr = 0;

    Load3dv2(static_cast<void*>(dst), static_cast<void*>(src), pvParams, loadDataParams);
}

/* **************************************** mmad ****************************************** */
void MmadPvImpl(void* dst, void* srcFm, void* srcFilter, const BinaryPvParams<MMADDataType>& pvParams, uint16_t m,
    uint16_t k, uint16_t n, uint8_t unitFlag, bool kDirectionAlign, bool cmatrixSource, bool cmatrixInitVal,
    uint64_t bias)
{
    (void)unitFlag;
    (void)kDirectionAlign;
    (void)bias;
#if defined (__NPU_ARCH__) && ((__NPU_ARCH__ == 2201) || (__NPU_ARCH__ == 3002) ||                       \
     (__NPU_ARCH__ == 3102) || (__NPU_ARCH__ == 3101) || (__NPU_ARCH__ == 5102))
    encoding::MmadMmadEncoding encoding(static_cast<uint32_t>(pvParams.dstType), m, k, n, unitFlag, kDirectionAlign,
        cmatrixSource, cmatrixInitVal);
#else
    (void)cmatrixSource;
    encoding::MmadMmadEncoding encoding(static_cast<uint32_t>(pvParams.dstType), m, k, n, cmatrixInitVal);
#endif
    ModelFactory& modelFactory = ModelFactory::Instance();
    modelFactory.SetSubCoreId(0);
    GPRRegPairList gprRegPairList {
        { static_cast<uint64_t>(encoding.xd), pvParams.writeMemAddr },
        { static_cast<uint64_t>(encoding.xn), pvParams.readMem0Addr },
        { static_cast<uint64_t>(encoding.xm), pvParams.readMem1Addr },
        { static_cast<uint64_t>(encoding.xt), encoding.xtValue },
    };

    modelFactory.SetGPRRegisters(gprRegPairList);
    modelFactory.SetInput(pvParams.writeMemAddr, pvParams.dstScope, dst, pvParams.dstLen);
    modelFactory.SetInput(pvParams.readMem0Addr, pvParams.src0Scope, srcFm, pvParams.src0Len);
    modelFactory.SetInput(pvParams.readMem1Addr, pvParams.src1Scope, srcFilter, pvParams.src1Len);
#if defined (__NPU_ARCH__) && ((__NPU_ARCH__ == 2201) || (__NPU_ARCH__ == 3002) ||                       \
     (__NPU_ARCH__ == 3102) || (__NPU_ARCH__ == 3101) || (__NPU_ARCH__ == 5102))
    PVMemScope biasScope = PVMemScope::BT;
    if (cmatrixSource == 0) {
        biasScope = PVMemScope::L0C;
    }

    uint64_t biasAddr = bias;
    if (cmatrixInitVal == 0) {
        modelFactory.SetInput(0, biasScope, reinterpret_cast<void *>(biasAddr), n * sizeof(pvParams.dstType));
    }
#endif
    modelFactory.Run(encoding.instrValue);
    modelFactory.GetOutput(pvParams.writeMemAddr, pvParams.dstScope, dst, pvParams.dstLen);
}

template <typename DstT, typename Src0T, typename Src1T>
void MmadPv(DstT *dst, Src0T *fm, Src1T *filter, uint16_t m, uint16_t k, uint16_t n, uint8_t unitFlag,
    bool kDirectionAlign, bool cmatrixSource, bool cmatrixInitVal, uint64_t bias = 0)
{
    MMADDataType dataType = InferMmadDtype<DstT, Src0T, Src1T>();

    struct BinaryPvParams<MMADDataType> pvParams;

    int32_t mRound = DivCeil(m, BLOCK_CUBE) * BLOCK_CUBE;
    int32_t kRoundBlkParam = k * sizeof(Src1T);
    int32_t kRound = DivCeil(kRoundBlkParam, DEFAULT_C0_SIZE) * DEFAULT_C0_SIZE / sizeof(Src1T);
    int32_t nRound = DivCeil(n, BLOCK_CUBE) * BLOCK_CUBE;

    pvParams.dstLen = mRound * nRound * sizeof(DstT);
    pvParams.src0Len = mRound * kRound * sizeof(Src0T);
    pvParams.src1Len = kRound * nRound * sizeof(Src1T);
    pvParams.dstScope = PVMemScope::L0C;
    pvParams.src0Scope = PVMemScope::L0A;
    pvParams.src1Scope = PVMemScope::L0B;
    pvParams.dstType = dataType;
    pvParams.src0Type = dataType;
    pvParams.src1Type = dataType;
    pvParams.readMem0Addr = 0;
    pvParams.readMem1Addr = 0;
    pvParams.writeMemAddr = 0;
    MmadPvImpl(static_cast<void*>(dst), static_cast<void*>(fm), static_cast<void*>(filter), pvParams, m, k, n, unitFlag,
        kDirectionAlign, cmatrixSource, cmatrixInitVal, bias);
}

/* **************************************** broadcast_ub_to_l0c ****************************************** */
void BroadcastUbToL0cModel(void* dst, void* src, int32_t dstLen, int32_t srcLen, BRCDstIDType idType,
    int32_t isConversion, int64_t readMemAddr, int64_t writeMemAddr, uint64_t iMASK0, uint64_t iMASK1, int32_t nburst,
    int32_t burstLen, int32_t strides[2])
{
    encoding::BrcUbToDstEncoding encoding(static_cast<uint32_t>(idType), isConversion, nburst, burstLen, strides[0],
        strides[1]);
    GPRRegPairList gprRegPairList {
        { static_cast<uint64_t>(encoding.xd), 0 },
        { static_cast<uint64_t>(encoding.xn), 0 },
        { static_cast<uint64_t>(encoding.xm), encoding.xmValue },
    };
    SPRRegPairList sprRegPairList {
        { "MASK0", iMASK0 },
        { "MASK1", iMASK1 },
    };

    ModelFactory& modelFactory = ModelFactory::Instance();
    modelFactory.SetSubCoreId(0);
    modelFactory.SetGPRRegisters(gprRegPairList);
    modelFactory.SetSPRRegisters(sprRegPairList);
    modelFactory.SetInput(writeMemAddr, PVMemScope::UB, src, srcLen);
    modelFactory.SetInput(readMemAddr, PVMemScope::L0C, dst, dstLen);
    modelFactory.Run(encoding.instrValue);
    modelFactory.GetOutput(readMemAddr, PVMemScope::L0C, dst, dstLen);
}

template <typename T, typename U>
void BroadCastVecToMM(T* dst, U* src, const uint8_t blockCount, const uint8_t blockLen, const uint8_t srcGap,
    const uint8_t dstGap)
{
    CheckBroadCastParam(blockCount, blockLen);

    BRCDstIDType dtype = BRCDstIDType::L0C16;
    if constexpr (SupportType<T, int32_t, float>()) {
        dtype = BRCDstIDType::L0C32;
    }
    if constexpr (std::is_same<T, half>::value) {
        dtype = BRCDstIDType::L0C16;
    }
    int32_t strides[2] { srcGap, dstGap };

    int32_t dstLen =
        (blockCount * (blockLen + dstGap) * DST_BURST_LEN_SIZE_ELE - dstGap * DST_BURST_LEN_SIZE_ELE) * sizeof(T);
    int32_t srcLen = (blockCount * (blockLen * SRC_BURST_LEN_SIZE_ELE + srcGap * SRC_GAP_SIZE_BYTE / sizeof(U)) -
        srcGap * SRC_GAP_SIZE_BYTE / sizeof(U)) * sizeof(U);
    int32_t isConversion = std::is_same<T, U>::value ? 0 : 1;
    BroadcastUbToL0cModel(static_cast<void*>(dst), static_cast<void*>(src), dstLen, srcLen, dtype, isConversion, 0, 0,
        static_cast<uint64_t>(-1), static_cast<uint64_t>(-1), static_cast<uint32_t>(blockCount),
        static_cast<uint32_t>(blockLen), strides);
}

/* **************************************************************************************************
 * register create_ca_cb_l1_matrix instructions                                             *
 * ************************************************************************************************* */
template <typename L0_T, typename S_T>
void CreateCaCbL1MatrixPv(Hardware dstPos, L0_T* dst, int64_t repeat, S_T scalar)
{
    uint32_t dstID = 0;
    if (dstPos == Hardware::L0A) {
        dstID = 0;
    } else if (dstPos == Hardware::L0B) {
        dstID = 1;
    } else if (dstPos == Hardware::L1) {
        dstID = 0b10;
    } else {
        ASSERT(false && "dst pos unsupported.");
    }

#if defined (__NPU_ARCH__) && ((__NPU_ARCH__ == 1001) || (__NPU_ARCH__ == 2002))
    half* dstx = static_cast<half*>(dst);
    uint64_t realScalar = GetScalarBitcode(scalar);
    int32_t repeatTimes = static_cast<uint32_t>(repeat) & 0xFF;
    int32_t blockNumberBytes = BYTE_PER_FRACTAL;
    int32_t repeatGapBytes = 0;
    int32_t typeSize = sizeof(half);
#else
    L0_T* dstx = dst;
    uint64_t realScalar = 0;
    if constexpr (SupportType<S_T, half, bfloat16_t>()) {
        realScalar = GetScalarBitcode(scalar);
    } else {
        realScalar = static_cast<uint32_t>(scalar);
    }
    int32_t repeatTimes = static_cast<uint32_t>(repeat) & 0x7FFF;
    int32_t blockNumberBytes = static_cast<uint32_t>(static_cast<uint64_t>(repeat) >> 16) & 0x7FFF;
    int32_t repeatGapBytes = static_cast<uint32_t>(static_cast<uint64_t>(repeat) >> 32) & 0x7FFF;
    int32_t typeSize = sizeof(L0_T);
    if (dstPos == Hardware::L1) {
        blockNumberBytes *= ONE_BLK_SIZE;
        repeatGapBytes *= ONE_BLK_SIZE;
    } else {
        blockNumberBytes *= BYTE_PER_FRACTAL;
        repeatGapBytes *= BYTE_PER_FRACTAL;
    }
#endif

    int32_t dstLen = repeatTimes * blockNumberBytes + (repeatTimes - 1) * repeatGapBytes;
    int64_t readMemAddr = 0;
    encoding::CreateCxMatrixEncoding encoding(dstID, repeat, typeSize);
    GPRRegPairList gprRegPairList {
        { static_cast<uint64_t>(encoding.xd), readMemAddr },
        { static_cast<uint64_t>(encoding.xm), encoding.xmValue },
    };

    SPRRegPairList sprRegPairList {
        { "L0_SET_VALUE", realScalar },
    };

    ModelFactory& modelFactory = ModelFactory::Instance();
    modelFactory.SetSubCoreId(0);
    modelFactory.SetGPRRegisters(gprRegPairList);
    modelFactory.SetSPRRegisters(sprRegPairList);
    modelFactory.SetInput(readMemAddr, GetPvMemType(dstPos), dstx, dstLen);
    modelFactory.Run(encoding.instrValue);
    modelFactory.GetOutput(readMemAddr, GetPvMemType(dstPos), dstx, dstLen);
}

/* **************************************************************************************************
 * register load data cce instructions                                             *
 * ************************************************************************************************* */
#define REGISTER_LOAD_CBUF2CX_WITH_DST_STRIDE(TYPE, INSTR_NAME, DST_SCOPE, SRC_SCOPE, DST_POS, SRC_POS)             \
    void INSTR_NAME(DST_SCOPE TYPE* dst, SRC_SCOPE TYPE* src, uint16_t baseIdx, uint8_t repeat, uint16_t srcStride, \
        uint16_t dstStride, uint8_t sid, bool transpose, addr_cal_mode_t addrCalMode)                               \
    {                                                                                                               \
        ASCENDC_LOG(ASCENDC_LOG_DEBUG,                                                                              \
            "%s((%s %s*)dst, (%s %s*)src, baseIdx=%hu, repeat=%hhu, srcStride=%hu, dstStride=%hu, sid=%hhu, "       \
            "transpose=%hhu, addr_cal_mode_t=%hhu);",                                                               \
            __func__, #DST_SCOPE, #TYPE, #SRC_SCOPE, #TYPE, baseIdx, repeat, srcStride, dstStride, sid,             \
            static_cast<uint8_t>(transpose), static_cast<uint8_t>(addrCalMode));                                    \
        Load2DPv(dst, src, Hardware::DST_POS, Hardware::SRC_POS,                                                    \
            { baseIdx, repeat, srcStride, sid, dstStride, transpose, static_cast<uint8_t>(addrCalMode) });          \
    }

#define REGISTER_LOAD_CBUF2CX_WITHOUT_DST_STRIDE(TYPE, INSTR_NAME, DST_SCOPE, SRC_SCOPE, DST_POS, SRC_POS)          \
    void INSTR_NAME(DST_SCOPE TYPE* dst, SRC_SCOPE TYPE* src, uint16_t baseIdx, uint8_t repeat, uint16_t srcStride, \
        uint8_t sid, bool transpose, addr_cal_mode_t addrCalMode)                                                   \
    {                                                                                                               \
        ASCENDC_LOG(ASCENDC_LOG_DEBUG,                                                                              \
            "%s((%s %s*)dst, (%s %s*)src, baseIdx=%hu, repeat=%hhu, srcStride=%hu, sid=%hhu, transpose=%hhu, "      \
            "addr_cal_mode_t=%hhu);",                                                                               \
            __func__, #DST_SCOPE, #TYPE, #SRC_SCOPE, #TYPE, baseIdx, repeat, srcStride, sid,                        \
            static_cast<uint8_t>(transpose), static_cast<uint8_t>(addrCalMode));                                    \
        Load2DPv(dst, src, Hardware::DST_POS, Hardware::SRC_POS,                                                    \
            { baseIdx, repeat, srcStride, sid, 0, transpose, static_cast<uint8_t>(addrCalMode) });                  \
    }

#define REGISTER_LOAD_GM2CXX_WITH_DST_STRIDE(TYPE, INSTR_NAME, DST_SCOPE, SRC_SCOPE, DST_POS, SRC_POS)              \
    void INSTR_NAME(DST_SCOPE TYPE* dst, SRC_SCOPE TYPE* src, uint16_t baseIdx, uint8_t repeat, uint16_t srcStride, \
        uint16_t dstStride, uint8_t sid, addr_cal_mode_t addrCalMode)                                               \
    {                                                                                                               \
        ASCENDC_LOG(ASCENDC_LOG_DEBUG,                                                                              \
            "%s((%s %s*)dst, (%s %s*)src, baseIdx=%hu, repeat=%hhu, srcStride=%hu, dstStride=%hu, sid=%hhu, "       \
            "addr_cal_mode_t=%hhu);",                                                                               \
            __func__, #DST_SCOPE, #TYPE, #SRC_SCOPE, #TYPE, baseIdx, repeat, srcStride, dstStride, sid,             \
            static_cast<uint8_t>(addrCalMode));                                                                     \
        Load2DPv(dst, src, Hardware::DST_POS, Hardware::SRC_POS,                                                    \
            { baseIdx, repeat, srcStride, sid, dstStride, 0, static_cast<uint8_t>(addrCalMode) });                  \
    }

#define REGISTER_LOAD_GM2CXX_WITHOUT_DST_STRIDE(TYPE, INSTR_NAME, DST_SCOPE, SRC_SCOPE, DST_POS, SRC_POS)           \
    void INSTR_NAME(DST_SCOPE TYPE* dst, SRC_SCOPE TYPE* src, uint16_t baseIdx, uint8_t repeat, uint16_t srcStride, \
        uint8_t sid, addr_cal_mode_t addrCalMode)                                                                   \
    {                                                                                                               \
        ASCENDC_LOG(ASCENDC_LOG_DEBUG,                                                                              \
            "%s((%s %s*)dst, (%s %s*)src, baseIdx=%hu, repeat=%hhu, srcStride=%hu, sid=%hhu, "                      \
            "addr_cal_mode_t=%hhu);",                                                                               \
            __func__, #DST_SCOPE, #TYPE, #SRC_SCOPE, #TYPE, baseIdx, repeat, srcStride, sid,                        \
            static_cast<uint8_t>(addrCalMode));                                                                     \
        Load2DPv(dst, src, Hardware::DST_POS, Hardware::SRC_POS,                                                    \
            { baseIdx, repeat, srcStride, sid, 0, 0, static_cast<uint8_t>(addrCalMode) });                          \
    }

#if defined (__NPU_ARCH__) && ((__NPU_ARCH__ == 2201) || (__NPU_ARCH__ == 3002) ||                       \
     (__NPU_ARCH__ == 3102) || (__NPU_ARCH__ == 3101) || (__NPU_ARCH__ == 5102))
#define REGISTER_LOAD_CBUF2CX_TRANSPOSE(TYPE, INSTR_NAME, DST_SCOPE, SRC_SCOPE, DST_POS, SRC_POS)                   \
    void INSTR_NAME(DST_SCOPE TYPE* dst, SRC_SCOPE TYPE* src, uint16_t indexID, uint8_t repeat, uint16_t srcStride, \
        uint16_t dstGap, bool addrCalMode, uint16_t dstFracGap)                                                     \
    {                                                                                                               \
        ASCENDC_LOG(ASCENDC_LOG_DEBUG,                                                                              \
            "%s((%s %s*)dst, (%s %s*)src, indexId=%hu, repeat=%hhu, srcStride=%hu, dstGap=%hu, "                    \
            "addr_cal_mode_t=%hhu, dstFracGap=%hu);",                                                               \
            __func__, #DST_SCOPE, #TYPE, #SRC_SCOPE, #TYPE, indexID, repeat, srcStride, dstGap,                     \
            static_cast<uint8_t>(addrCalMode), dstFracGap);                                                         \
        Load2DTransposePv(dst, src, Hardware::DST_POS, Hardware::SRC_POS,                                           \
            { indexID, repeat, srcStride, dstGap, dstFracGap, static_cast<uint8_t>(addrCalMode)});                  \
    }

#define REGISTER_LOAD_CBUF2CX_TRANSPOSE_ALL(INSTR_NAME, DST_SCOPE, SRC_SCOPE, DST_POS, SRC_POS)          \
    REGISTER_LOAD_CBUF2CX_TRANSPOSE(uint8_t, INSTR_NAME, DST_SCOPE, SRC_SCOPE, DST_POS, SRC_POS)         \
    REGISTER_LOAD_CBUF2CX_TRANSPOSE(int8_t, INSTR_NAME, DST_SCOPE, SRC_SCOPE, DST_POS, SRC_POS)          \
    REGISTER_LOAD_CBUF2CX_TRANSPOSE(uint32_t, INSTR_NAME, DST_SCOPE, SRC_SCOPE, DST_POS, SRC_POS)        \
    REGISTER_LOAD_CBUF2CX_TRANSPOSE(int32_t, INSTR_NAME, DST_SCOPE, SRC_SCOPE, DST_POS, SRC_POS)         \
    REGISTER_LOAD_CBUF2CX_TRANSPOSE(float, INSTR_NAME, DST_SCOPE, SRC_SCOPE, DST_POS, SRC_POS)           \
    REGISTER_LOAD_CBUF2CX_TRANSPOSE(bfloat16_t, INSTR_NAME, DST_SCOPE, SRC_SCOPE, DST_POS, SRC_POS)      \
    REGISTER_LOAD_CBUF2CX_TRANSPOSE(half, INSTR_NAME, DST_SCOPE, SRC_SCOPE, DST_POS, SRC_POS)

REGISTER_LOAD_CBUF2CX_TRANSPOSE_ALL(load_cbuf_to_ca_transpose, __ca__, __cbuf__, L0A, L1);
REGISTER_LOAD_CBUF2CX_TRANSPOSE_ALL(load_cbuf_to_cb_transpose, __cb__, __cbuf__, L0B, L1);

void load_cbuf_to_cb_transpose_s4(__cb__ void *dst, __cbuf__ void *src, uint16_t indexID, uint8_t repeat,
    uint16_t srcStride, uint16_t dstStride, bool addrmode, uint16_t dstFracStride)
{
    ASCENDC_LOG(ASCENDC_LOG_DEBUG,
        "%s(__cb__ void *dst, __cbuf__ void *src, indexId=%hu, repeat=%hhu, srcStride=%hu, dstGap=%hu, "
        "addr_cal_mode_t=%hhu, dstFracGap=%hu);",
        __func__, indexID, repeat, srcStride, dstStride, static_cast<uint8_t>(addrmode), dstFracStride);
    Load2DTransposePv<int4b_t>((int4b_t*)dst, (int4b_t*)src, Hardware::L0B, Hardware::L1,
        { indexID, repeat, srcStride, dstStride, dstFracStride, static_cast<uint8_t>(addrmode) });
}

#endif

#if defined (__NPU_ARCH__) && ((__NPU_ARCH__ == 2201) || (__NPU_ARCH__ == 3002) ||                       \
     (__NPU_ARCH__ == 3102) || (__NPU_ARCH__ == 3101) || (__NPU_ARCH__ == 5102))
/* **************************************** load2dv2 ****************************************** */
#define REGISTER_LOAD_CBUF2CX_ALL(INSTR_NAME, DST_SCOPE, SRC_SCOPE, DST_POS, SRC_POS)                   \
    REGISTER_LOAD_CBUF2CX_WITH_DST_STRIDE(uint8_t, INSTR_NAME, DST_SCOPE, SRC_SCOPE, DST_POS, SRC_POS)  \
    REGISTER_LOAD_CBUF2CX_WITH_DST_STRIDE(int8_t, INSTR_NAME, DST_SCOPE, SRC_SCOPE, DST_POS, SRC_POS)   \
    REGISTER_LOAD_CBUF2CX_WITH_DST_STRIDE(uint16_t, INSTR_NAME, DST_SCOPE, SRC_SCOPE, DST_POS, SRC_POS) \
    REGISTER_LOAD_CBUF2CX_WITH_DST_STRIDE(int16_t, INSTR_NAME, DST_SCOPE, SRC_SCOPE, DST_POS, SRC_POS)  \
    REGISTER_LOAD_CBUF2CX_WITH_DST_STRIDE(half, INSTR_NAME, DST_SCOPE, SRC_SCOPE, DST_POS, SRC_POS)     \
    REGISTER_LOAD_CBUF2CX_WITH_DST_STRIDE(uint32_t, INSTR_NAME, DST_SCOPE, SRC_SCOPE, DST_POS, SRC_POS) \
    REGISTER_LOAD_CBUF2CX_WITH_DST_STRIDE(int32_t, INSTR_NAME, DST_SCOPE, SRC_SCOPE, DST_POS, SRC_POS)  \
    REGISTER_LOAD_CBUF2CX_WITH_DST_STRIDE(float, INSTR_NAME, DST_SCOPE, SRC_SCOPE, DST_POS, SRC_POS)    \
    REGISTER_LOAD_CBUF2CX_WITH_DST_STRIDE(bfloat16_t, INSTR_NAME, DST_SCOPE, SRC_SCOPE, DST_POS, SRC_POS)

#define REGISTER_LOAD_GM2CXX_ALL(INSTR_NAME, DST_SCOPE, SRC_SCOPE, DST_POS, SRC_POS)                     \
    REGISTER_LOAD_GM2CXX_WITH_DST_STRIDE(uint8_t, INSTR_NAME, DST_SCOPE, SRC_SCOPE, DST_POS, SRC_POS)    \
    REGISTER_LOAD_GM2CXX_WITH_DST_STRIDE(int8_t, INSTR_NAME, DST_SCOPE, SRC_SCOPE, DST_POS, SRC_POS)     \
    REGISTER_LOAD_GM2CXX_WITH_DST_STRIDE(uint16_t, INSTR_NAME, DST_SCOPE, SRC_SCOPE, DST_POS, SRC_POS)   \
    REGISTER_LOAD_GM2CXX_WITH_DST_STRIDE(int16_t, INSTR_NAME, DST_SCOPE, SRC_SCOPE, DST_POS, SRC_POS)    \
    REGISTER_LOAD_GM2CXX_WITH_DST_STRIDE(half, INSTR_NAME, DST_SCOPE, SRC_SCOPE, DST_POS, SRC_POS)       \
    REGISTER_LOAD_GM2CXX_WITH_DST_STRIDE(uint32_t, INSTR_NAME, DST_SCOPE, SRC_SCOPE, DST_POS, SRC_POS)   \
    REGISTER_LOAD_GM2CXX_WITH_DST_STRIDE(int32_t, INSTR_NAME, DST_SCOPE, SRC_SCOPE, DST_POS, SRC_POS)    \
    REGISTER_LOAD_GM2CXX_WITH_DST_STRIDE(bfloat16_t, INSTR_NAME, DST_SCOPE, SRC_SCOPE, DST_POS, SRC_POS) \
    REGISTER_LOAD_GM2CXX_WITH_DST_STRIDE(float, INSTR_NAME, DST_SCOPE, SRC_SCOPE, DST_POS, SRC_POS)

#elif defined (__NPU_ARCH__) && ((__NPU_ARCH__ == 2002) || (__NPU_ARCH__ == 2201) ||                     \
       (__NPU_ARCH__ == 3002) || (__NPU_ARCH__ == 3102) ||                     \
       (__NPU_ARCH__ == 3101))
#define REGISTER_LOAD_CBUF2CX_ALL(INSTR_NAME, DST_SCOPE, SRC_SCOPE, DST_POS, SRC_POS)                   \
    REGISTER_LOAD_CBUF2CX_WITH_DST_STRIDE(uint8_t, INSTR_NAME, DST_SCOPE, SRC_SCOPE, DST_POS, SRC_POS)  \
    REGISTER_LOAD_CBUF2CX_WITH_DST_STRIDE(int8_t, INSTR_NAME, DST_SCOPE, SRC_SCOPE, DST_POS, SRC_POS)   \
    REGISTER_LOAD_CBUF2CX_WITH_DST_STRIDE(uint16_t, INSTR_NAME, DST_SCOPE, SRC_SCOPE, DST_POS, SRC_POS) \
    REGISTER_LOAD_CBUF2CX_WITH_DST_STRIDE(int16_t, INSTR_NAME, DST_SCOPE, SRC_SCOPE, DST_POS, SRC_POS)  \
    REGISTER_LOAD_CBUF2CX_WITH_DST_STRIDE(half, INSTR_NAME, DST_SCOPE, SRC_SCOPE, DST_POS, SRC_POS)

#define REGISTER_LOAD_GM2CXX_ALL(INSTR_NAME, DST_SCOPE, SRC_SCOPE, DST_POS, SRC_POS)                   \
    REGISTER_LOAD_GM2CXX_WITH_DST_STRIDE(uint8_t, INSTR_NAME, DST_SCOPE, SRC_SCOPE, DST_POS, SRC_POS)  \
    REGISTER_LOAD_GM2CXX_WITH_DST_STRIDE(int8_t, INSTR_NAME, DST_SCOPE, SRC_SCOPE, DST_POS, SRC_POS)   \
    REGISTER_LOAD_GM2CXX_WITH_DST_STRIDE(uint16_t, INSTR_NAME, DST_SCOPE, SRC_SCOPE, DST_POS, SRC_POS) \
    REGISTER_LOAD_GM2CXX_WITH_DST_STRIDE(int16_t, INSTR_NAME, DST_SCOPE, SRC_SCOPE, DST_POS, SRC_POS)  \
    REGISTER_LOAD_GM2CXX_WITH_DST_STRIDE(half, INSTR_NAME, DST_SCOPE, SRC_SCOPE, DST_POS, SRC_POS)
#else
/* **************************************** load2dv1 ****************************************** */
#define REGISTER_LOAD_CBUF2CX_ALL(INSTR_NAME, DST_SCOPE, SRC_SCOPE, DST_POS, SRC_POS)                      \
    REGISTER_LOAD_CBUF2CX_WITHOUT_DST_STRIDE(uint8_t, INSTR_NAME, DST_SCOPE, SRC_SCOPE, DST_POS, SRC_POS)  \
    REGISTER_LOAD_CBUF2CX_WITHOUT_DST_STRIDE(int8_t, INSTR_NAME, DST_SCOPE, SRC_SCOPE, DST_POS, SRC_POS)   \
    REGISTER_LOAD_CBUF2CX_WITHOUT_DST_STRIDE(uint16_t, INSTR_NAME, DST_SCOPE, SRC_SCOPE, DST_POS, SRC_POS) \
    REGISTER_LOAD_CBUF2CX_WITHOUT_DST_STRIDE(int16_t, INSTR_NAME, DST_SCOPE, SRC_SCOPE, DST_POS, SRC_POS)  \
    REGISTER_LOAD_CBUF2CX_WITHOUT_DST_STRIDE(half, INSTR_NAME, DST_SCOPE, SRC_SCOPE, DST_POS, SRC_POS)

#define REGISTER_LOAD_GM2CXX_ALL(INSTR_NAME, DST_SCOPE, SRC_SCOPE, DST_POS, SRC_POS)                      \
    REGISTER_LOAD_GM2CXX_WITHOUT_DST_STRIDE(uint8_t, INSTR_NAME, DST_SCOPE, SRC_SCOPE, DST_POS, SRC_POS)  \
    REGISTER_LOAD_GM2CXX_WITHOUT_DST_STRIDE(int8_t, INSTR_NAME, DST_SCOPE, SRC_SCOPE, DST_POS, SRC_POS)   \
    REGISTER_LOAD_GM2CXX_WITHOUT_DST_STRIDE(uint16_t, INSTR_NAME, DST_SCOPE, SRC_SCOPE, DST_POS, SRC_POS) \
    REGISTER_LOAD_GM2CXX_WITHOUT_DST_STRIDE(int16_t, INSTR_NAME, DST_SCOPE, SRC_SCOPE, DST_POS, SRC_POS)  \
    REGISTER_LOAD_GM2CXX_WITHOUT_DST_STRIDE(half, INSTR_NAME, DST_SCOPE, SRC_SCOPE, DST_POS, SRC_POS)
#endif

REGISTER_LOAD_CBUF2CX_ALL(load_cbuf_to_ca, __ca__, __cbuf__, L0A, L1);
REGISTER_LOAD_CBUF2CX_ALL(load_cbuf_to_cb, __cb__, __cbuf__, L0B, L1);

REGISTER_LOAD_GM2CXX_ALL(load_gm_to_ca, __ca__, __gm__, L0A, GM);
REGISTER_LOAD_GM2CXX_ALL(load_gm_to_cb, __cb__, __gm__, L0B, GM);
REGISTER_LOAD_GM2CXX_ALL(load_gm_to_cbuf, __cbuf__, __gm__, L1, GM);

/* **************************************************************************************************
 * register load3dv1 cce instructions                                             *
 * ************************************************************************************************* */
#define REGISTER_IMG2COL_CBUF2CA(TYPE)                                                                               \
    void img2col_cbuf_to_ca(__ca__ TYPE* dst, __cbuf__ TYPE* src, uint8_t posWk, uint8_t posHk, int16_t firstWi,     \
        int16_t firstHi, uint16_t idxChannel, uint8_t strideW, uint8_t strideH, uint8_t Wk, uint8_t Hk,              \
        uint8_t dilationW, uint8_t dilationH, uint8_t dstJmpOffset, uint8_t enRepeat, uint8_t nRepeat, csize_t c)    \
    {                                                                                                                \
        ASCENDC_LOG(ASCENDC_LOG_DEBUG,                                                                               \
            "%s((__ca__ %s*)dst, (__cbuf__ %s*)src, posWk=%hhu, posHk=%hhu, firstWi=%hu, firstHi=%hu, "              \
            "idxChannel=%hu, "                                                                                       \
            "strideW=%hhu, strideH=%hhu, Wk=%hhu, Hk=%hhu, dilationW=%hhu, dilationH=%hhu, dstJmpOffset=%hhu, "      \
            "enRepeat=%hhu, nRepeat=%hhu, c=%hhu);",                                                                 \
            __func__, #TYPE, #TYPE, posWk, posHk, firstWi, firstHi, idxChannel, strideW, strideH, Wk, Hk, dilationW, \
            dilationH, dstJmpOffset, enRepeat, nRepeat, static_cast<uint8_t>(c));                                    \
        uint8_t padList[PAD_SIZE] { 0, 0, 0, 0 };                                                                    \
        Load3DV1Pv(dst, src, Hardware::L0A, Hardware::L1,                                                            \
            { padList, 1, 1, idxChannel, posWk, posHk, firstWi, firstHi, strideW, strideH, Wk, Hk, dilationW,        \
            dilationH, dstJmpOffset, enRepeat, nRepeat, static_cast<uint8_t>(c), 0 });                               \
    }
REGISTER_IMG2COL_CBUF2CA(uint8_t);
REGISTER_IMG2COL_CBUF2CA(int8_t);
REGISTER_IMG2COL_CBUF2CA(half);

#define REGISTER_IMG2COL_CBUF2CB(TYPE)                                                                               \
    void img2col_cbuf_to_cb(__cb__ TYPE* dst, __cbuf__ TYPE* src, uint8_t posWk, uint8_t posHk, int16_t firstWi,     \
        int16_t firstHi, uint16_t idxChannel, uint8_t strideW, uint8_t strideH, uint8_t Wk, uint8_t Hk,              \
        uint8_t dilationW, uint8_t dilationH, uint8_t dstJmpOffset, uint8_t enRepeat, uint8_t nRepeat, csize_t c)    \
    {                                                                                                                \
        ASCENDC_LOG(ASCENDC_LOG_DEBUG,                                                                               \
            "%s((__cb__ %s*)dst, (__cbuf__ %s*)src, posWk=%hhu, posHk=%hhu, firstWi=%hu, firstHi=%hu, "              \
            "idxChannel=%hu, "                                                                                       \
            "strideW=%hhu, strideH=%hhu, Wk=%hhu, Hk=%hhu, dilationW=%hhu, dilationH=%hhu, dstJmpOffset=%hhu, "      \
            "enRepeat=%hhu, nRepeat=%hhu, c=%hhu);",                                                                 \
            __func__, #TYPE, #TYPE, posWk, posHk, firstWi, firstHi, idxChannel, strideW, strideH, Wk, Hk, dilationW, \
            dilationH, dstJmpOffset, enRepeat, nRepeat, static_cast<uint8_t>(c));                                    \
        uint8_t padList[PAD_SIZE] { 0, 0, 0, 0 };                                                                    \
        Load3DV1Pv(dst, src, Hardware::L0B, Hardware::L1,                                                            \
            { padList, 1, 1, idxChannel, posWk, posHk, firstWi, firstHi, strideW, strideH, Wk, Hk, dilationW,        \
            dilationH, dstJmpOffset, enRepeat, nRepeat, static_cast<uint8_t>(c), 0 });                               \
    }
REGISTER_IMG2COL_CBUF2CB(uint8_t);
REGISTER_IMG2COL_CBUF2CB(int8_t);
REGISTER_IMG2COL_CBUF2CB(half);

#define REGISTER_IMG2COL_CBUF2UB(TYPE)                                                                               \
    void img2col_cbuf_to_ub(__ubuf__ TYPE* dst, __cbuf__ TYPE* src, uint8_t posWk, uint8_t posHk, int16_t firstWi,   \
        int16_t firstHi, uint16_t idxChannel, uint8_t strideW, uint8_t strideH, uint8_t Wk, uint8_t Hk,              \
        uint8_t dilationW, uint8_t dilationH, uint8_t dstJmpOffset, uint8_t enRepeat, uint8_t nRepeat, csize_t c)    \
    {                                                                                                                \
        ASCENDC_LOG(ASCENDC_LOG_DEBUG,                                                                               \
            "%s((__ubuf__ %s*)dst, (__cbuf__ %s*)src, posWk=%hhu, posHk=%hhu, firstWi=%hu, firstHi=%hu, "            \
            "idxChannel=%hu, "                                                                                       \
            "strideW=%hhu, strideH=%hhu, Wk=%hhu, Hk=%hhu, dilationW=%hhu, dilationH=%hhu, dstJmpOffset=%hhu, "      \
            "enRepeat=%hhu, nRepeat=%hhu, c=%hhu);",                                                                 \
            __func__, #TYPE, #TYPE, posWk, posHk, firstWi, firstHi, idxChannel, strideW, strideH, Wk, Hk, dilationW, \
            dilationH, dstJmpOffset, enRepeat, nRepeat, static_cast<uint8_t>(c));                                    \
        uint8_t padList[PAD_SIZE] { 0, 0, 0, 0 };                                                                    \
        Load3DV1Pv(dst, src, Hardware::UB, Hardware::L1,                                                             \
            { padList, 1, 1, idxChannel, posWk, posHk, firstWi, firstHi, strideW, strideH, Wk, Hk, dilationW,        \
            dilationH, dstJmpOffset, enRepeat, nRepeat, static_cast<uint8_t>(c), 0 });                               \
    }
REGISTER_IMG2COL_CBUF2UB(uint8_t);
REGISTER_IMG2COL_CBUF2UB(int8_t);
REGISTER_IMG2COL_CBUF2UB(half);

/* **************************************************************************************************
 * register load3dv2 cce instructions                                             *
 * ************************************************************************************************* */
#if defined (__NPU_ARCH__) && ((__NPU_ARCH__ == 2201) || (__NPU_ARCH__ == 3002) ||                       \
     (__NPU_ARCH__ == 3102) || (__NPU_ARCH__ == 3101) || (__NPU_ARCH__ == 5102))
#define REGISTER_IMG2COLV2_CBUF2CA(TYPE)                                                                              \
    void img2colv2_cbuf_to_ca(__ca__ TYPE* dst, __cbuf__ TYPE* src, uint16_t kExtension, uint16_t mExtension,         \
        uint16_t kStartPt, uint16_t mStartPt, uint8_t strideW, uint8_t strideH, uint8_t Wk, uint8_t Hk,               \
        uint8_t dilationFilterW, uint8_t dilationFilterH, bool filterSizeW, bool filterSizeH, bool transpose,         \
        bool fMatrixCtrl, uint16_t sizeChannel)                                                                       \
    {                                                                                                                 \
        ASCENDC_LOG(ASCENDC_LOG_DEBUG,                                                                                \
            "%s((__ca__ %s*)dst, (__cbuf__ %s*)src, kExtension=%hu, mExtension=%hu, kStartPt=%hu, "                   \
            "mStartPt=%hu, strideW=%hhu, strideH=%hhu, Wk=%hu, Hk=%hu, dilationFilterW=%hhu, dilationFilterH=%hhu, "  \
            "filterSizeW=%hhu, filterSizeH=%hhu, transpose=%hhu, fMatrixCtrl=%hhu, sizeChannel=%hu);",                \
            __func__, #TYPE, #TYPE, kExtension, mExtension, kStartPt, mStartPt, strideW, strideH, Wk, Hk,             \
            dilationFilterW, dilationFilterH, filterSizeW, filterSizeH, static_cast<uint8_t>(transpose), fMatrixCtrl, \
            sizeChannel);                                                                                             \
        uint8_t padList[PAD_SIZE] { 0, 0, 0, 0 };                                                                     \
        Load3DV2Pv(dst, src, Hardware::L0A, Hardware::L1,                                                             \
            { padList,   1,       1,       sizeChannel, kExtension,  mExtension,      kStartPt,                       \
            mStartPt,  strideW, strideH, Wk,          Hk,          dilationFilterW, dilationFilterH,                  \
            transpose, 0,       0,       filterSizeW, filterSizeH, fMatrixCtrl });                                    \
    }

REGISTER_IMG2COLV2_CBUF2CA(bfloat16_t);
REGISTER_IMG2COLV2_CBUF2CA(half);
REGISTER_IMG2COLV2_CBUF2CA(float);
REGISTER_IMG2COLV2_CBUF2CA(uint32_t);
REGISTER_IMG2COLV2_CBUF2CA(int32_t);
REGISTER_IMG2COLV2_CBUF2CA(uint8_t);
REGISTER_IMG2COLV2_CBUF2CA(int8_t);

#define REGISTER_IMG2COLV2_CBUF2CB(TYPE)                                                                              \
    void img2colv2_cbuf_to_cb(__cb__ TYPE* dst, __cbuf__ TYPE* src, uint16_t kExtension, uint16_t mExtension,         \
        uint16_t kStartPt, uint16_t mStartPt, uint8_t strideW, uint8_t strideH, uint8_t Wk, uint8_t Hk,               \
        uint8_t dilationFilterW, uint8_t dilationFilterH, bool filterSizeW, bool filterSizeH, bool transpose,         \
        bool fMatrixCtrl, uint16_t sizeChannel)                                                                       \
    {                                                                                                                 \
        ASCENDC_LOG(ASCENDC_LOG_DEBUG,                                                                                \
            "%s((__cb__ %s*)dst, (__cbuf__ %s*)src, kExtension=%hu, mExtension=%hu, kStartPt=%hu, "                   \
            "mStartPt=%hu, strideW=%hhu, strideH=%hhu, Wk=%hu, Hk=%hu, dilationFilterW=%hhu, dilationFilterH=%hhu, "  \
            "filterSizeW=%hhu, filterSizeH=%hhu, transpose=%hhu, fMatrixCtrl=%hhu, sizeChannel=%hu);",                \
            __func__, #TYPE, #TYPE, kExtension, mExtension, kStartPt, mStartPt, strideW, strideH, Wk, Hk,             \
            dilationFilterW, dilationFilterH, filterSizeW, filterSizeH, static_cast<uint8_t>(transpose), fMatrixCtrl, \
            sizeChannel);                                                                                             \
        uint8_t padList[PAD_SIZE] { 0, 0, 0, 0 };                                                                     \
        Load3DV2Pv(dst, src, Hardware::L0B, Hardware::L1,                                                             \
            { padList,   1,       1,       sizeChannel, kExtension,  mExtension,      kStartPt,                       \
            mStartPt,  strideW, strideH, Wk,          Hk,          dilationFilterW, dilationFilterH,                  \
            transpose, 0,       0,       filterSizeW, filterSizeH, fMatrixCtrl });                                    \
    }

REGISTER_IMG2COLV2_CBUF2CB(bfloat16_t);
REGISTER_IMG2COLV2_CBUF2CB(half);
REGISTER_IMG2COLV2_CBUF2CB(float);
REGISTER_IMG2COLV2_CBUF2CB(uint32_t);
REGISTER_IMG2COLV2_CBUF2CB(int32_t);

#elif defined (__NPU_ARCH__) && ((__NPU_ARCH__ == 2002) || (__NPU_ARCH__ == 2201) ||                     \
       (__NPU_ARCH__ == 3002) || (__NPU_ARCH__ == 3102) ||                     \
       (__NPU_ARCH__ == 3101))
#define REGISTER_IMG2COLV2_CBUF2CA(TYPE)                                                                               \
    void img2colv2_cbuf_to_ca(__ca__ TYPE* dst, __cbuf__ TYPE* src, uint16_t stepK, uint16_t stepM, uint16_t posK,     \
        uint16_t posM, uint8_t strideW, uint8_t strideH, uint8_t Wk, uint8_t Hk, uint8_t dilationW, uint8_t dilationH, \
        bool transpose, uint16_t sizeChannel)                                                                          \
    {                                                                                                                  \
        ASCENDC_LOG(ASCENDC_LOG_DEBUG,                                                                                 \
            "%s((__ca__ %s*)dst, (__cbuf__ %s*)src, stepK=%hu, stepM=%hu, posK=%hu, posM=%hu, strideW=%hhu, "          \
            "strideH=%hhu, Wk=%hhu, Hk=%hhu, dilationW=%hhu, dilationH=%hhu, transpose=%hhu, "                         \
            "sizeChannel=%hu);",                                                                                       \
            __func__, #TYPE, #TYPE, stepK, stepM, posK, posM, strideW, strideH, Wk, Hk, dilationW, dilationH,          \
            static_cast<uint8_t>(transpose), sizeChannel);                                                             \
        uint8_t padList[PAD_SIZE] { 0, 0, 0, 0 };                                                                      \
        Load3DV2Pv(dst, src, Hardware::L0A, Hardware::L1,                                                              \
            { padList, 1,  1,         sizeChannel, stepK,     stepM, posK, posM, strideW, strideH,                     \
            Wk,      Hk, dilationW, dilationH,   transpose, 0,     0,    0,    0,       0 });                          \
    }
REGISTER_IMG2COLV2_CBUF2CA(uint8_t);
REGISTER_IMG2COLV2_CBUF2CA(int8_t);
REGISTER_IMG2COLV2_CBUF2CA(half);

#define REGISTER_IMG2COLV2_CBUF2CB(TYPE)                                                                               \
    void img2colv2_cbuf_to_cb(__cb__ TYPE* dst, __cbuf__ TYPE* src, uint16_t stepK, uint16_t stepM, uint16_t posK,     \
        uint16_t posM, uint8_t strideW, uint8_t strideH, uint8_t Wk, uint8_t Hk, uint8_t dilationW, uint8_t dilationH, \
        bool transpose, uint16_t sizeChannel)                                                                          \
    {                                                                                                                  \
        ASCENDC_LOG(ASCENDC_LOG_DEBUG,                                                                                 \
            "%s((__cb__ %s*)dst, (__cbuf__ %s*)src, stepK=%hu, stepM=%hu, posK=%hu, posM=%hu, strideW=%hhu, "          \
            "strideH=%hhu, Wk=%hhu, Hk=%hhu, dilationW=%hhu, dilationH=%hhu, transpose=%hhu, "                         \
            "sizeChannel=%hu);",                                                                                       \
            __func__, #TYPE, #TYPE, stepK, stepM, posK, posM, strideW, strideH, Wk, Hk, dilationW, dilationH,          \
            static_cast<uint8_t>(transpose), sizeChannel);                                                             \
        uint8_t padList[PAD_SIZE] { 0, 0, 0, 0 };                                                                      \
        Load3DV2Pv(dst, src, Hardware::L0B, Hardware::L1,                                                              \
            { padList, 1,  1,         sizeChannel, stepK,     stepM, posK, posM, strideW, strideH,                     \
            Wk,      Hk, dilationW, dilationH,   transpose, 0,     0,    0,    0,       0 });                          \
    }
REGISTER_IMG2COLV2_CBUF2CB(uint8_t);
REGISTER_IMG2COLV2_CBUF2CB(int8_t);
REGISTER_IMG2COLV2_CBUF2CB(half);

#define REGISTER_IMG2COLV2_CBUF2UB(TYPE)                                                                               \
    void img2colv2_cbuf_to_ub(__ubuf__ TYPE* dst, __cbuf__ TYPE* src, uint16_t stepK, uint16_t stepM, uint16_t posK,   \
        uint16_t posM, uint8_t strideW, uint8_t strideH, uint8_t Wk, uint8_t Hk, uint8_t dilationW, uint8_t dilationH, \
        bool transpose, uint16_t sizeChannel)                                                                          \
    {                                                                                                                  \
        ASCENDC_LOG(ASCENDC_LOG_DEBUG,                                                                                 \
            "%s((__ubuf__ %s*)dst, (__cbuf__ %s*)src, stepK=%hu, stepM=%hu, posK=%hu, posM=%hu, strideW=%hhu, "        \
            "strideH=%hhu, Wk=%hhu, Hk=%hhu, dilationW=%hhu, dilationH=%hhu, transpose=%hhu, "                         \
            "sizeChannel=%hu);",                                                                                       \
            __func__, #TYPE, #TYPE, stepK, stepM, posK, posM, strideW, strideH, Wk, Hk, dilationW, dilationH,          \
            static_cast<uint8_t>(transpose), sizeChannel);                                                             \
        uint8_t padList[PAD_SIZE] { 0, 0, 0, 0 };                                                                      \
        Load3DV2Pv(dst, src, Hardware::UB, Hardware::L1,                                                               \
            { padList, 1,  1,         sizeChannel, stepK,     stepM, posK, posM, strideW, strideH,                     \
            Wk,      Hk, dilationW, dilationH,   transpose, 0,     0,    0,    0,       0 });                          \
    }
REGISTER_IMG2COLV2_CBUF2UB(uint8_t);
REGISTER_IMG2COLV2_CBUF2UB(int8_t);
REGISTER_IMG2COLV2_CBUF2UB(half);
#endif
/* **************************************************************************************************
 * register mmad cce instructions                                             *
 * ************************************************************************************************* */
#define REGISTER_MAD(DST_TYPE, SRC0_TYPE, SRC1_TYPE)                                                           \
    void mad(__cc__ DST_TYPE* c, __ca__ SRC0_TYPE* a, __cb__ SRC1_TYPE* b, uint16_t m, uint16_t k, uint16_t n, \
        bool init_val_controlC)                                                                                \
    {                                                                                                          \
        ASCENDC_LOG(ASCENDC_LOG_DEBUG,                                                                         \
            "%s((__cc__ %s*)c, (__ca__ %s*)a, (__cb__ %s*)b, m=%hu, "                                         \
            "k=%hu, n=%hu, init_val_controlC=%hhu);",                                                          \
            __func__, #DST_TYPE, #SRC0_TYPE, #SRC1_TYPE, m, k, n, static_cast<uint8_t>(init_val_controlC));    \
        MmadPv(c, a, b, m, k, n, 0, 0, 0, init_val_controlC);                                                  \
    }
REGISTER_MAD(uint32_t, uint8_t, uint8_t);
REGISTER_MAD(int32_t, uint8_t, uint8_t);
REGISTER_MAD(int32_t, int8_t, int8_t);
REGISTER_MAD(int32_t, uint8_t, int8_t);
REGISTER_MAD(half, half, half);
REGISTER_MAD(float, half, half);

#define REGISTER_MAD_BIAS(DST_TYPE, SRC0_TYPE, SRC1_TYPE)                                                          \
    void mad(__cc__ DST_TYPE* c, __ca__ SRC0_TYPE* a, __cb__ SRC1_TYPE* b, uint16_t m, uint16_t k, uint16_t n,     \
        uint8_t unitFlag, bool kDirectionAlign, bool cmatrixSource, bool cmatrixInitVal)                           \
    {                                                                                                              \
        ASCENDC_LOG(ASCENDC_LOG_DEBUG,                                                                             \
            "%s((__cc__ %s*)c, (__ca__ %s*)a, (__cb__ %s*)b, m=%hu, "                                              \
            "k=%hu, n=%hu, unitFlag=%hhu, kDirectionAlign=%hhu, cmatrixSource=%hhu, cmatrixInitVal=%hhu);",        \
            __func__, #DST_TYPE, #SRC0_TYPE, #SRC1_TYPE, m, k, n, unitFlag, static_cast<uint8_t>(kDirectionAlign), \
            static_cast<uint8_t>(cmatrixSource), static_cast<uint8_t>(cmatrixInitVal));                            \
        MmadPv(c, a, b, m, k, n, unitFlag, kDirectionAlign, cmatrixSource, cmatrixInitVal);                        \
    }

REGISTER_MAD_BIAS(uint32_t, uint8_t, uint8_t);
REGISTER_MAD_BIAS(int32_t, uint8_t, uint8_t);
REGISTER_MAD_BIAS(int32_t, int8_t, int8_t);
REGISTER_MAD_BIAS(int32_t, uint8_t, int8_t);
REGISTER_MAD_BIAS(half, half, half);
REGISTER_MAD_BIAS(float, half, half);
REGISTER_MAD_BIAS(float, float, float);
REGISTER_MAD_BIAS(float, bfloat16_t, bfloat16_t);

#define REGISTER_MAD_BIAS_WITH_ADDR(DST_TYPE, SRC0_TYPE, SRC1_TYPE)                                               \
    void mad(__cc__ DST_TYPE *c, __ca__ SRC0_TYPE *a, __cb__ SRC1_TYPE *b, uint64_t bias, uint16_t m, uint16_t k, \
        uint16_t n, uint8_t unitFlag, bool kDirectionAlign, bool cmatrixSource, bool cmatrixInitVal)              \
    {                                                                                                             \
        ASCENDC_LOG(ASCENDC_LOG_DEBUG,                                                                            \
            "%s((__cc__ %s*)c, (__ca__ %s*)a, (__cb__ %s*)b, bias=%lu, m=%hu, "                                   \
            "k=%hu, n=%hu, unitFlag=%hhu, kDirectionAlign=%hhu, cmatrixSource=%hhu, cmatrixInitVal=%hhu);",       \
            __func__, #DST_TYPE, #SRC0_TYPE, #SRC1_TYPE, bias, m, k, n, unitFlag,                                 \
            static_cast<uint8_t>(kDirectionAlign), static_cast<uint8_t>(cmatrixSource),                           \
            static_cast<uint8_t>(cmatrixInitVal));                                                                \
        MmadPv(c, a, b, m, k, n, unitFlag, kDirectionAlign, cmatrixSource, cmatrixInitVal, bias);                 \
    }

REGISTER_MAD_BIAS_WITH_ADDR(int32_t, int8_t, int8_t);
REGISTER_MAD_BIAS_WITH_ADDR(float, half, half);
REGISTER_MAD_BIAS_WITH_ADDR(float, float, float);
REGISTER_MAD_BIAS_WITH_ADDR(float, bfloat16_t, bfloat16_t);

/* **************************************************************************************************
 * register load data cce instructions                                             *
 * ************************************************************************************************* */
void load_cbuf_to_ca_s4(__ca__ void *dst, __cbuf__ void *src, uint16_t baseIdx, uint8_t repeat, uint16_t srcStride,
    uint16_t dstStride, uint8_t sid, bool transpose, addr_cal_mode_t addr_cal_mode)
{
    ASCENDC_LOG(ASCENDC_LOG_DEBUG,
        "%s(__ca__ void *dst, __cbuf__ void *src, baseIdx=%hu, repeat=%hhu, srcStride=%hu, dstStride=%hu, sid=%hhu, "
        "transpose=%hhu, addr_cal_mode_t=%hhu);",
        __func__, baseIdx, repeat, srcStride, dstStride, sid, static_cast<uint8_t>(transpose),
        static_cast<uint8_t>(addr_cal_mode));
    Load2DPv<int4b_t>((int4b_t*)dst, (int4b_t*)src, Hardware::L0A, Hardware::L1,
        { baseIdx, repeat, srcStride, sid, dstStride, transpose, static_cast<uint8_t>(addr_cal_mode) });
}

void load_cbuf_to_cb_s4(__cb__ void *dst, __cbuf__ void *src, uint16_t baseIdx, uint8_t repeat, uint16_t srcStride,
    uint16_t dstStride, uint8_t sid, bool transpose, addr_cal_mode_t addr_cal_mode)
{
    ASCENDC_LOG(ASCENDC_LOG_DEBUG,
        "%s(__cb__ void *dst, __cbuf__ void *src, baseIdx=%hu, repeat=%hhu, srcStride=%hu, dstStride=%hu, sid=%hhu, "
        "transpose=%hhu, addr_cal_mode_t=%hhu);",
        __func__, baseIdx, repeat, srcStride, dstStride, sid, static_cast<uint8_t>(transpose),
        static_cast<uint8_t>(addr_cal_mode));
    Load2DPv<int4b_t>((int4b_t*)dst, (int4b_t*)src, Hardware::L0B, Hardware::L1,
        { baseIdx, repeat, srcStride, sid, dstStride, transpose, static_cast<uint8_t>(addr_cal_mode) });
}

#if defined (__NPU_ARCH__) && ((__NPU_ARCH__ == 2201) || (__NPU_ARCH__ == 3002) ||                       \
     (__NPU_ARCH__ == 3102) || (__NPU_ARCH__ == 3101) || (__NPU_ARCH__ == 5102))
/* **************************************************************************************************
 * register load3dv2 cce instructions                                             *
 * ************************************************************************************************* */
void img2colv2_cbuf_to_ca_s4(__ca__ void *dst, __cbuf__ void *src, uint16_t kExtension, uint16_t mExtension,
    uint16_t kStartPt, uint16_t mStartPt, uint8_t strideW, uint8_t strideH, uint8_t Wk, uint8_t Hk,
    uint8_t dilationFilterW, uint8_t dilationFilterH, bool filterSizeW, bool filterSizeH, bool transpose,
    bool fMatrixCtrl, uint16_t sizeChannel)
{
    ASCENDC_LOG(ASCENDC_LOG_DEBUG,
        "%s((__ca__ void*)dst, (__cbuf__ void*)src, kExtension=%hu, mExtension=%hu, kStartPt=%hu, "
        "mStartPt=%hu, strideW=%hhu, strideH=%hhu, Wk=%hu, Hk=%hu, dilationFilterW=%hhu, dilationFilterH=%hhu, "
        "filterSizeW=%hhu, filterSizeH=%hhu, transpose=%hhu, fMatrixCtrl=%hhu, sizeChannel=%hu);",
        __func__, kExtension, mExtension, kStartPt, mStartPt, strideW, strideH, Wk, Hk, dilationFilterW,
        dilationFilterH, filterSizeW, filterSizeH, static_cast<uint8_t>(transpose), fMatrixCtrl, sizeChannel);
    uint8_t padList[PAD_SIZE]{ 0, 0, 0, 0 };
    Load3DV2Pv<int4b_t>((int4b_t*)dst, (int4b_t*)src, Hardware::L0A, Hardware::L1,
        { padList,   1,       1,       sizeChannel, kExtension,  mExtension,      kStartPt,
        mStartPt,  strideW, strideH, Wk,          Hk,          dilationFilterW, dilationFilterH,
        transpose, 0,       0,       filterSizeW, filterSizeH, fMatrixCtrl });
}

/* **************************************************************************************************
 * register mmads4 cce instructions                                             *
 * ************************************************************************************************* */
void MmadS4Pv(int32_t *dst, void *fm, void *filter, uint16_t m, uint16_t k, uint16_t n, uint8_t unitFlag,
    bool kDirectionAlign, bool cmatrixSource, bool cmatrixInitVal)
{
    struct BinaryPvParams<MMADDataType> pvParams;

    int32_t mRound = DivCeil(m, BLOCK_CUBE) * BLOCK_CUBE;
    int32_t kRoundBlkParam = k * sizeof(int8_t);
    int32_t kRound = DivCeil(kRoundBlkParam, DEFAULT_C0_SIZE) * DEFAULT_C0_SIZE / sizeof(int8_t);
    int32_t nRound = DivCeil(n, BLOCK_CUBE) * BLOCK_CUBE;
    constexpr int32_t HALF_INT8_SIZE = 2;
    pvParams.dstLen = mRound * nRound * sizeof(int32_t);
    pvParams.src0Len = mRound * kRound * sizeof(int8_t) / HALF_INT8_SIZE;
    pvParams.src1Len = kRound * nRound * sizeof(int8_t) / HALF_INT8_SIZE;
    pvParams.dstScope = PVMemScope::L0C;
    pvParams.src0Scope = PVMemScope::L0A;
    pvParams.src1Scope = PVMemScope::L0B;
    pvParams.dstType = MMADDataType::S4;
    pvParams.src0Type = MMADDataType::S4;
    pvParams.src1Type = MMADDataType::S4;
    pvParams.readMem0Addr = 0;
    pvParams.readMem1Addr = 0;
    pvParams.writeMemAddr = 0;
    MmadPvImpl(static_cast<void *>(dst), static_cast<void *>(fm), static_cast<void *>(filter), pvParams, m, k, n,
        unitFlag, kDirectionAlign, cmatrixSource, cmatrixInitVal, 0);
}

void mad_s4(__cc__ int32_t *c, __ca__ void *a, __cb__ void *b, uint16_t m, uint16_t k, uint16_t n, uint8_t unitFlag,
    bool kDirectionAlign, bool cmatrixSource, bool cmatrixInitVal)
{
    ASCENDC_LOG(ASCENDC_LOG_DEBUG,
        "%s((__cc__ int32_t*)c, (__ca__ void*)a, (__cb__ void*)b, m=%hu, "
        "k=%hu, n=%hu, unitFlag=%hhu, kDirectionAlign=%hhu, cmatrixSource=%hhu, cmatrixInitVal=%hhu);",
        __func__, m, k, n, unitFlag, static_cast<uint8_t>(kDirectionAlign), static_cast<uint8_t>(cmatrixSource),
        static_cast<uint8_t>(cmatrixInitVal));
    MmadS4Pv(c, a, b, m, k, n, unitFlag, kDirectionAlign, cmatrixSource, cmatrixInitVal);
}

/* **************************************************************************************************
 * register mmadsp cce instructions                                             *
 * ************************************************************************************************* */
void MmadSpPvImpl(void *dst, void *srcFm, void *srcFilter, const BinaryPvParams<MMADDataType> &pvParams, uint16_t m,
    uint16_t k, uint16_t n, uint8_t unitFlag, bool cmatrixSource, bool cmatrixInitVal)
{
    (void)unitFlag;
    encoding::MmadMmadSpEncoding encoding(static_cast<uint32_t>(pvParams.dstType), m, k, n, unitFlag, cmatrixSource,
        cmatrixInitVal);
    ModelFactory &modelFactory = ModelFactory::Instance();
    modelFactory.SetSubCoreId(0);
    GPRRegPairList gprRegPairList{
        { static_cast<uint64_t>(encoding.xd), pvParams.writeMemAddr },
        { static_cast<uint64_t>(encoding.xn), pvParams.readMem0Addr },
        { static_cast<uint64_t>(encoding.xm), pvParams.readMem1Addr },
        { static_cast<uint64_t>(encoding.xt), encoding.xtValue },
    };
    modelFactory.SetGPRRegisters(gprRegPairList);
    modelFactory.SetInput(pvParams.writeMemAddr, pvParams.dstScope, dst, pvParams.dstLen);
    modelFactory.SetInput(pvParams.readMem0Addr, pvParams.src0Scope, srcFm, pvParams.src0Len);
    modelFactory.SetInput(pvParams.readMem1Addr, pvParams.src1Scope, srcFilter, pvParams.src1Len);
    modelFactory.Run(encoding.instrValue);
    modelFactory.GetOutput(pvParams.writeMemAddr, pvParams.dstScope, dst, pvParams.dstLen);
}

void MmadSpPv(int32_t *dst, int8_t *fm, int8_t *filter, uint16_t m, uint16_t k, uint16_t n, uint8_t unitFlag,
    bool cmatrixSource, bool cmatrixInitVal)
{
    struct BinaryPvParams<MMADDataType> pvParams;

    int32_t mRound = DivCeil(m, BLOCK_CUBE) * BLOCK_CUBE;
    int32_t kRoundBlkParam = k * sizeof(int8_t);
    int32_t kRound = DivCeil(kRoundBlkParam, DEFAULT_C0_SIZE) * DEFAULT_C0_SIZE / sizeof(int8_t);
    int32_t nRound = DivCeil(n, BLOCK_CUBE) * BLOCK_CUBE;

    pvParams.dstLen = mRound * nRound * sizeof(int32_t);
    pvParams.src0Len = mRound * kRound * sizeof(int8_t);
    pvParams.src1Len = kRound * nRound * sizeof(int8_t);
    pvParams.dstScope = PVMemScope::L0C;
    pvParams.src0Scope = PVMemScope::L0A;
    pvParams.src1Scope = PVMemScope::L0B;
    pvParams.dstType = MMADDataType::S8;
    pvParams.src0Type = MMADDataType::S8;
    pvParams.src1Type = MMADDataType::S8;
    pvParams.readMem0Addr = 0;
    pvParams.readMem1Addr = 0;
    pvParams.writeMemAddr = 0;
    MmadSpPvImpl(static_cast<void *>(dst), static_cast<void *>(fm), static_cast<void *>(filter), pvParams, m, k, n,
        unitFlag, cmatrixSource, cmatrixInitVal);
}

void mad_sp(__cc__ int32_t *c, __ca__ int8_t *a, __cb__ int8_t *b, uint16_t m, uint16_t k, uint16_t n,
    uint8_t unitFlagMode, bool cmatrixSource, bool cmatrixInitVal)
{
    ASCENDC_LOG(ASCENDC_LOG_DEBUG,
        "%s((__cc__ int32_t*)c, (__ca__ int8_t*)a, (__cb__ int8_t*)b, m=%hu, "
        "k=%hu, n=%hu, unitFlagMode=%hhu, cmatrixSource=%hhu, cmatrixInitVal=%hhu);",
        __func__, m, k, n, unitFlagMode, static_cast<uint8_t>(cmatrixSource), static_cast<uint8_t>(cmatrixInitVal));
    MmadSpPv(c, a, b, m, k, n, unitFlagMode, cmatrixSource, cmatrixInitVal);
}

void load_cbuf_to_cb_sp(__cb__ int8_t *dst, __cbuf__ int8_t *src, uint16_t startID, uint8_t repeatTime)
{
    struct BinaryPvParams<int8_t> pvParams;
    // unit byte
    pvParams.src0Len = (startID + repeatTime) * BYTE_PER_FRACTAL;
    pvParams.dstLen = pvParams.src0Len;
    constexpr uint32_t quarterOfBMat = 4;
    pvParams.src1Len = pvParams.src0Len / quarterOfBMat; // quarter of B mat
    pvParams.dstScope = PVMemScope::L0B;
    pvParams.src0Scope = PVMemScope::L1;
    pvParams.src1Scope = PVMemScope::L1;

    // src[31:0], dense weight matrix addr.
    // src[63:32], index matrix addr.
    uint64_t xnAddr =
        (pvParams.readMem0Addr & 0xffffffff) | (((pvParams.readMem0Addr + pvParams.src0Len) & 0xffffffff) << 32);

    encoding::LoadCbuf2CbSPEncoding encoding(startID, repeatTime);
    GPRRegPairList gprRegPairList{
        { static_cast<uint64_t>(encoding.xd), pvParams.writeMemAddr },
        { static_cast<uint64_t>(encoding.xn), xnAddr },
        { static_cast<uint64_t>(encoding.xm), encoding.xmValue },
    };
    ModelFactory &modelFactory = ModelFactory::Instance();
    modelFactory.SetSubCoreId(0);
    modelFactory.SetGPRRegisters(gprRegPairList);
    modelFactory.SetInput(0, pvParams.src0Scope, src, pvParams.src0Len);
    modelFactory.SetInput(0 + pvParams.src0Len, pvParams.src1Scope, (__cbuf__ uint8_t *)modelFactory.indexMatrix_,
        pvParams.src1Len);
    modelFactory.SetInput(pvParams.writeMemAddr, pvParams.dstScope, dst, pvParams.dstLen);
    modelFactory.Run(encoding.instrValue);
    modelFactory.GetOutput(0, pvParams.dstScope, dst, pvParams.dstLen);
}
#endif

#if defined (__NPU_ARCH__) && __NPU_ARCH__ == 2002
void load_unzip_index_from_gm(__gm__ void *src, uint32_t numOfIndexTabEntry, uint8_t sid)
{
    static_cast<void>(sid);
    ASCENDC_LOG(ASCENDC_LOG_DEBUG,
        "%s((__gm__ void*)src, numOfIndexTabEntry=%u, sid=0", __func__, numOfIndexTabEntry);
    struct UnaryPvParams<int8_t> pvParams;
    constexpr int32_t sizeOfUnzipIndex = 8;
    // unit byte
    pvParams.srcLen = numOfIndexTabEntry * sizeOfUnzipIndex;
    pvParams.srcScope = PVMemScope::OUT;

    encoding::LoadUnzipIndexEncoding encoding(numOfIndexTabEntry);
    GPRRegPairList gprRegPairList{
        { static_cast<uint64_t>(encoding.xn), pvParams.readMemAddr },
        { static_cast<uint64_t>(encoding.xm), encoding.xmValue },
    };
    ModelFactory &modelFactory = ModelFactory::Instance();
    modelFactory.SetSubCoreId(0);
    modelFactory.SetGPRRegisters(gprRegPairList);
    modelFactory.SetInput(0, pvParams.srcScope, src, pvParams.srcLen);
    modelFactory.Run(encoding.instrValue);
}

/* **************************************************************************************************
 * register load3dv2 cce instructions                                             *
 * ************************************************************************************************* */
void img2colv2_cbuf_to_ca_s4(__ca__ void *dst, __cbuf__ void *src, uint16_t kExtension, uint16_t mExtension,
    uint16_t kStartPt, uint16_t mStartPt, uint8_t strideW, uint8_t strideH, uint8_t Wk, uint8_t Hk,
    uint8_t dilationFilterW, uint8_t dilationFilterH, bool transpose, uint16_t sizeChannel)
{
    ASCENDC_LOG(ASCENDC_LOG_DEBUG,
        "%s((__ca__ void*)dst, (__cbuf__ void*)src, kExtension=%hu, mExtension=%hu, kStartPt=%hu, "
        "mStartPt=%hu, strideW=%hhu, strideH=%hhu, Wk=%hu, Hk=%hu, dilationFilterW=%hhu, dilationFilterH=%hhu, "
        "transpose=%hhu, sizeChannel=%hu);",
        __func__, kExtension, mExtension, kStartPt, mStartPt, strideW, strideH, Wk, Hk, dilationFilterW,
        dilationFilterH, static_cast<uint8_t>(transpose), sizeChannel);
    uint8_t padList[PAD_SIZE]{ 0, 0, 0, 0 };
    Load3DV2Pv<int4b_t>((int4b_t*)dst, (int4b_t*)src, Hardware::L0A, Hardware::L1,
        { padList,   1,       1,       sizeChannel, kExtension,  mExtension,      kStartPt,
        mStartPt,  strideW, strideH, Wk,          Hk,          dilationFilterW, dilationFilterH,
        transpose, 0,    0});
}

void img2colv2_cbuf_to_cb_s4(__cb__ void *dst, __cbuf__ void *src, uint16_t kExtension, uint16_t mExtension,
    uint16_t kStartPt, uint16_t mStartPt, uint8_t strideW, uint8_t strideH, uint8_t Wk, uint8_t Hk,
    uint8_t dilationFilterW, uint8_t dilationFilterH, bool transpose, uint16_t sizeChannel)
{
    ASCENDC_LOG(ASCENDC_LOG_DEBUG,
        "%s((__ca__ void*)dst, (__cbuf__ void*)src, kExtension=%hu, mExtension=%hu, kStartPt=%hu, "
        "mStartPt=%hu, strideW=%hhu, strideH=%hhu, Wk=%hu, Hk=%hu, dilationFilterW=%hhu, dilationFilterH=%hhu, "
        "transpose=%hhu, sizeChannel=%hu);",
        __func__, kExtension, mExtension, kStartPt, mStartPt, strideW, strideH, Wk, Hk, dilationFilterW,
        dilationFilterH, static_cast<uint8_t>(transpose), sizeChannel);
    uint8_t padList[PAD_SIZE]{ 0, 0, 0, 0 };
    Load3DV2Pv<int4b_t>((int4b_t*)dst, (int4b_t*)src, Hardware::L0A, Hardware::L1,
        { padList,   1,       1,       sizeChannel, kExtension,  mExtension,      kStartPt,
        mStartPt,  strideW, strideH, Wk,          Hk,          dilationFilterW, dilationFilterH,
        transpose, 0,    0});
}
/* **************************************************************************************************
 * register mmads4 cce instructions                                             *
 * ************************************************************************************************* */
void MmadS4Pv(int32_t *dst, void *fm, void *filter, uint16_t m, uint16_t k, uint16_t n, bool cmatrixInitVal)
{
    struct BinaryPvParams<MMADDataType> pvParams;

    int32_t mRound = DivCeil(m, BLOCK_CUBE) * BLOCK_CUBE;
    int32_t kRoundBlkParam = k * sizeof(int8_t);
    int32_t kRound = DivCeil(kRoundBlkParam, DEFAULT_C0_SIZE) * DEFAULT_C0_SIZE / sizeof(int8_t);
    int32_t nRound = DivCeil(n, BLOCK_CUBE) * BLOCK_CUBE;
    constexpr int32_t HALF_INT8_SIZE = 2;
    pvParams.dstLen = mRound * nRound * sizeof(int32_t);
    pvParams.src0Len = mRound * kRound * sizeof(int8_t) / HALF_INT8_SIZE;
    pvParams.src1Len = kRound * nRound * sizeof(int8_t) / HALF_INT8_SIZE;
    pvParams.dstScope = PVMemScope::L0C;
    pvParams.src0Scope = PVMemScope::L0A;
    pvParams.src1Scope = PVMemScope::L0B;
    pvParams.dstType = MMADDataType::S4;
    pvParams.src0Type = MMADDataType::S4;
    pvParams.src1Type = MMADDataType::S4;
    pvParams.readMem0Addr = 0;
    pvParams.readMem1Addr = 0;
    pvParams.writeMemAddr = 0;
    MmadPvImpl(static_cast<void *>(dst), static_cast<void *>(fm), static_cast<void *>(filter), pvParams, m, k, n,
        0, 0, 0, cmatrixInitVal, 0);
}

void mad_s4(__cc__ int32_t *c, __ca__ void *a, __cb__ void *b, uint16_t m, uint16_t k, uint16_t n, bool cmatrixInitVal)
{
    ASCENDC_LOG(ASCENDC_LOG_DEBUG,
        "%s((__cc__ int32_t*)c, (__ca__ void*)a, (__cb__ void*)b, m=%hu, "
        "k=%hu, n=%hu, cmatrixInitVal=%hhu);",
        __func__, m, k, n, static_cast<uint8_t>(cmatrixInitVal));
    MmadS4Pv(c, a, b, m, k, n, cmatrixInitVal);
}

#endif


/* **************************************************************************************************
 * register broadcast cce instructions                                             *
 * ************************************************************************************************* */
#define REGISTER_BROADCAST_UB2CC(DST_TYPE, SRC_TYPE)                                                                \
    void broadcast_ub_to_cc(__cc__ DST_TYPE* dst, __ubuf__ SRC_TYPE* src, uint8_t nBurst, uint8_t lenBurst,         \
        uint8_t srcGap, uint8_t dstGap)                                                                             \
    {                                                                                                               \
        ASCENDC_LOG(ASCENDC_LOG_DEBUG,                                                                              \
            "%s((__cc__ %s*)dst, (__ubuf__ %s*)src, nBurst=%hhu, "                                                  \
            "lenBurst=%hhu, srcGap=%hhu, dstGap=%hhu);",                                                            \
            __func__, #DST_TYPE, #SRC_TYPE, nBurst, lenBurst, srcGap, dstGap);                                      \
        BroadCastVecToMM(dst, src, nBurst, lenBurst, srcGap, dstGap);                                               \
    }
REGISTER_BROADCAST_UB2CC(int32_t, int32_t);
REGISTER_BROADCAST_UB2CC(float, float);
REGISTER_BROADCAST_UB2CC(half, half);
REGISTER_BROADCAST_UB2CC(float, half);

/* **************************************************************************************************
 * register create ca cb L1 matrix cce instructions                                             *
 * ************************************************************************************************* */
#define REGISTER_CREATE_MATRIX(L0_SCOPE, L0_POS, L0_TYPE, SCALAR_TYPE)                                                \
    void create_##L0_SCOPE##_matrix(__##L0_SCOPE##__ L0_TYPE *dst, int64_t repeat, SCALAR_TYPE value)                 \
    {                                                                                                                 \
        ASCENDC_LOG(ASCENDC_LOG_DEBUG, "%s((__%s__ %s*)dst, repeat=%ld, value=%s);", __func__, #L0_SCOPE, #L0_TYPE, \
            repeat, ScalarToString(value).c_str());                                                                   \
        CreateCaCbL1MatrixPv(Hardware::L0_POS, dst, repeat, value);                                                   \
    }

#define REGISTER_CREATE_CA_CB_MATRIX(L0_TYPE, SCALAR_TYPE) \
    REGISTER_CREATE_MATRIX(ca, L0A, L0_TYPE, SCALAR_TYPE)  \
    REGISTER_CREATE_MATRIX(cb, L0B, L0_TYPE, SCALAR_TYPE)

#define REGISTER_CREATE_MATRIX_SCALARTYPE(TYPE, L0_SCOPE, L0_POS, L0_TYPE, SCALAR_TYPE)                               \
    void create_##L0_SCOPE##_matrix_##TYPE(__##L0_SCOPE##__ L0_TYPE *dst, int64_t repeat, SCALAR_TYPE value)          \
    {                                                                                                                 \
        ASCENDC_LOG(ASCENDC_LOG_DEBUG, "%s((__%s__ %s*)dst, repeat=%ld, value=%s);", __func__, #L0_SCOPE, #L0_TYPE, \
            repeat, ScalarToString(value).c_str());                                                                   \
        CreateCaCbL1MatrixPv(Hardware::L0_POS, dst, repeat, value);                                                   \
    }

#if defined (__NPU_ARCH__) && ((__NPU_ARCH__ == 2201) || (__NPU_ARCH__ == 3002) ||                       \
     (__NPU_ARCH__ == 3102) || (__NPU_ARCH__ == 3101) || (__NPU_ARCH__ == 5102))
REGISTER_CREATE_CA_CB_MATRIX(half, half);
REGISTER_CREATE_CA_CB_MATRIX(int16_t, half);
REGISTER_CREATE_CA_CB_MATRIX(uint16_t, half);
REGISTER_CREATE_CA_CB_MATRIX(int32_t, uint32_t);
REGISTER_CREATE_CA_CB_MATRIX(uint32_t, uint32_t);
REGISTER_CREATE_CA_CB_MATRIX(float, uint32_t);
REGISTER_CREATE_MATRIX_SCALARTYPE(bf16, ca, L0A, bfloat16_t, bfloat16_t);
REGISTER_CREATE_MATRIX_SCALARTYPE(bf16, cb, L0B, bfloat16_t, bfloat16_t);

REGISTER_CREATE_MATRIX(cbuf, L1, half, half);
REGISTER_CREATE_MATRIX(cbuf, L1, int16_t, half);
REGISTER_CREATE_MATRIX(cbuf, L1, uint16_t, half);
REGISTER_CREATE_MATRIX(cbuf, L1, int32_t, uint32_t);
REGISTER_CREATE_MATRIX(cbuf, L1, uint32_t, uint32_t);
REGISTER_CREATE_MATRIX(cbuf, L1, float, uint32_t);
REGISTER_CREATE_MATRIX_SCALARTYPE(bf16, cbuf, L1, bfloat16_t, bfloat16_t);
#else
REGISTER_CREATE_CA_CB_MATRIX(void, half);
REGISTER_CREATE_MATRIX(cbuf, L1, void, half);
#endif

/* **************************************************************************************************
 * register load_image_to_cbuf cce instructions                                             *
 * ************************************************************************************************* */
#if defined (__NPU_ARCH__) && ((__NPU_ARCH__ == 2002) || (__NPU_ARCH__ == 2201) ||                       \
     (__NPU_ARCH__ == 3002) || (__NPU_ARCH__ == 3102) ||                       \
     (__NPU_ARCH__ == 3101) || (__NPU_ARCH__ == 5102))
constexpr int32_t AIPP1_CSC_ENABLE_OFFSET = 63;
constexpr int32_t AIPP1_INPUT_FORMAT_OFFSET = 19;
constexpr int32_t AIPP1_CHANNEL_PAD_MODE_OFFSET = 40;
constexpr int32_t AIPP1_AREA_PAD_MODE_OFFSET = 27;
void LoadImageToLocalPvImpl(void *dst, const UnaryPvParams<LoadImageDataType> &pvParams,
    const LoadImageToLocalParams &intriParams, uint16_t inputFormat)
{
    uint32_t dataType = static_cast<uint8_t>(pvParams.dstType);

    encoding::LoadImageToLocalEncoding encoding(dataType, intriParams);
    GPRRegPairList gprRegPairList{
        { static_cast<uint64_t>(encoding.xd), pvParams.readMemAddr },
        { static_cast<uint64_t>(encoding.xt), encoding.xtValue },
        { static_cast<uint64_t>(encoding.xs), encoding.xsValue },
    };

    ModelFactory &modelFactory = ModelFactory::Instance();
    modelFactory.SetSubCoreId(0);
    modelFactory.SetGPRRegisters(gprRegPairList);
    /*
        When the input image format is YUV420 or NC1HWC0_DI, there are two inputs:
        (1) YUV420 format: The Y address is specified as src0,
            and the UV address is specified as src1.
        (2) NC1HWC0_DI format: The NCHWC0 address is specified as src0,
            and the DI address is specified as src1.
        The src address needs to be obtained from [0:47] of aipp_0 and aipp_1.
    */
    uint64_t src0Info = 0;
    uint64_t src1Info = 0;
    modelFactory.GetSPRRegister("AIPP_SPR_0", &src0Info);
    modelFactory.GetSPRRegister("AIPP_SPR_1", &src1Info);
    void *src0 = reinterpret_cast<void *>(src0Info & 0xFFFFFFFFFFFF);
    void *src1 = reinterpret_cast<void *>(src1Info & 0xFFFFFFFFFFFF);
    uint64_t cscEnable = (src1Info >> AIPP1_CSC_ENABLE_OFFSET);

    uint64_t src1WriteMemAddr = pvParams.writeMemAddr + pvParams.srcLen;
    modelFactory.SetInput(pvParams.writeMemAddr, PVMemScope::OUT, src0, pvParams.srcLen);
    // The size of src1Len varies according to the input data format.
    // For the YUV420 format, the UV is 1/2 of srcLen.
    if (inputFormat == 0b0000) {
        modelFactory.SetInput(src1WriteMemAddr, PVMemScope::OUT, src1, pvParams.srcLen / 2);
    } else {
        modelFactory.SetInput(pvParams.writeMemAddr, PVMemScope::OUT, src1, pvParams.srcLen / 2);
    }
    modelFactory.SetInput(pvParams.writeMemAddr, PVMemScope::L1, dst, pvParams.dstLen);

    SPRRegPairList sprRegPairList = {
        {"AIPP_SPR_0", pvParams.writeMemAddr},
        {"AIPP_SPR_1", (src1WriteMemAddr | (cscEnable << AIPP1_CSC_ENABLE_OFFSET))},
    };
    modelFactory.SetSPRRegisters(sprRegPairList);
    modelFactory.Run(encoding.instrValue);
    modelFactory.GetOutput(pvParams.readMemAddr, PVMemScope::L1, dst, pvParams.dstLen);
}

uint8_t GetCSizeByFormat(uint8_t inputFormat)
{
    // only YUV420SP, XRGB888, RGB888, and YUV400 are supported.
    if (inputFormat == 0b0000 || inputFormat == 0b0100) {
        return THREE_CHANNELS;
    } else if (inputFormat == 0b0001) {
        return FOUR_CHANNELS;
    } else if (inputFormat == 0b1001) {
        return 1;
    } else {
        ASCENDC_ASSERT(false, { KERNEL_LOG(KERNEL_ERROR, "Unsupported inputFormat for LoadImageToLocal."); });
    }
    return 1;
}

template <typename T> void LoadImageToLocalPv(T *dst, Hardware dstPos, const LoadImageToLocalParams &loadDataParams)
{
    CheckLoadImageToLocalParams(loadDataParams);

    const PVMemScope dstScope = GetPvMemType(dstPos);

    LoadImageDataType dataType = LoadImageDataType::U8;
    if constexpr (std::is_same<T, half>::value) {
        dataType = LoadImageDataType::F16;
    } else if constexpr (std::is_same<T, uint8_t>::value) {
        dataType = LoadImageDataType::U8;
    } else if constexpr (std::is_same<T, int8_t>::value) {
        dataType = LoadImageDataType::S8;
    } else {
        ASCENDC_ASSERT(false, { KERNEL_LOG(KERNEL_ERROR, "Unsupported dataType for LoadImageToLocal."); });
    }

    struct UnaryPvParams<LoadImageDataType> pvParams;
    uint64_t aippInfo = 0;
    uint8_t inputFormat = 0;    // YUV420. The image data type is uint8_t, AIPP_SPR_9[19:22]
    uint8_t channelPadMode = 0; // no_padding, AIPP_SPR_9[40]
    uint8_t areaPadMode = 0;    // constant padding, AIPP_SPR_9[27:28]

    // 1.Initial value of cSize based on the input image format
    AscendC::ModelFactory::Instance().GetSPRRegister("AIPP_SPR_9", &aippInfo);
    inputFormat = (aippInfo >> AIPP1_INPUT_FORMAT_OFFSET) & 0xF;
    channelPadMode = (aippInfo >> AIPP1_CHANNEL_PAD_MODE_OFFSET) & 0x1;
    areaPadMode = (aippInfo >> AIPP1_AREA_PAD_MODE_OFFSET) & 0x1;
    uint8_t cSize = GetCSizeByFormat(inputFormat);

    /*
        Data type corresponding to the input image format.
        Currently, the U8 type is supported.
        1)YUV420SP:srcLen = H*W*sizeof(srcType)
        2)XRGB8888:srcLen = H*W*4*sizeof(srcType)
        3)RGB888:srcLen = H*W*3*sizeof(srcType)
        4)YUV400:srcLen = H*W*sizeof(srcType)
    */
    if (inputFormat == 0b0000) {
        pvParams.srcLen = (loadDataParams.srcHorizSize + 1) *
            (loadDataParams.vertStartPos + (loadDataParams.vertSize + 1)) * sizeof(uint8_t);
    } else if ((inputFormat == 0b0001) || (inputFormat == 0b0100) || (inputFormat == 0b1001)) {
        pvParams.srcLen = (loadDataParams.srcHorizSize + 1) *
            (loadDataParams.vertStartPos + (loadDataParams.vertSize + 1)) * cSize * sizeof(uint8_t);
    }
    // 2.Calculate the padding size of the c dimension based on the C padding parameter.
    if (channelPadMode == 0) {
        cSize = ONE_BLK_SIZE / sizeof(T);
    } else if (channelPadMode == 1) {
        cSize = FOUR_CHANNELS;
    }
    // 3.calculate dstLen after padding based on area_pad_mode.
    if (areaPadMode == 0) {
        // Invalid top and bot pads in constant pad mode.
        pvParams.dstLen = ((loadDataParams.horizSize + 1) + loadDataParams.leftPadSize + loadDataParams.rightPadSize) *
            (loadDataParams.vertSize + 1) * cSize * sizeof(T);
    } else {
        pvParams.dstLen = ((loadDataParams.horizSize + 1) + loadDataParams.leftPadSize + loadDataParams.rightPadSize) *
            ((loadDataParams.vertSize + 1) + loadDataParams.topPadSize + loadDataParams.botPadSize) * cSize * sizeof(T);
    }

    pvParams.dstScope = dstScope;
    pvParams.dstType = dataType;
    pvParams.readMemAddr = 0;
    pvParams.writeMemAddr = 0;
    LoadImageToLocalPvImpl(static_cast<void *>(dst), pvParams, loadDataParams, inputFormat);
}

#define REGISTER_LOAD_IMAGE_TO_CBUF(DST_TYPE)                                                                       \
    void load_image_to_cbuf(__cbuf__ DST_TYPE *dst, uint16_t horSize, uint16_t verSize, uint16_t horStartP,         \
        uint16_t verStartP, uint16_t sHorRes, uint8_t topPadSize, uint8_t botPadSize, uint16_t lPadSize,            \
        uint16_t rPadSize, uint8_t sid)                                                                             \
    {                                                                                                               \
        ASCENDC_LOG(ASCENDC_LOG_DEBUG,                                                                              \
            "%s((__cbuf__ %s*)dst, horSize=%hu, verSize=%hu, horStartP=%hu, verStartP=%hu, sHorRes=%hu, "           \
            "topPadSize=%hhu, "                                                                                     \
            "botPadSize=%hhu, lPadSize=%hu, rPadSize=%hu, sid=%hhu);",                                             \
            __func__, #DST_TYPE, horSize, verSize, horStartP, verStartP, sHorRes, topPadSize, botPadSize, lPadSize, \
            rPadSize, sid);                                                                                         \
        LoadImageToLocalPv(dst, Hardware::L1,                                                                       \
            { horSize, verSize, horStartP, verStartP, sHorRes, topPadSize, botPadSize, lPadSize, rPadSize });       \
    }
REGISTER_LOAD_IMAGE_TO_CBUF(half);
REGISTER_LOAD_IMAGE_TO_CBUF(int16_t);
REGISTER_LOAD_IMAGE_TO_CBUF(int8_t);
REGISTER_LOAD_IMAGE_TO_CBUF(uint8_t);
#endif
/* **************************************************************************************************
 * register set_l3d_rpt cce instructions                                             *
 * ************************************************************************************************* */
void set_l3d_rpt(uint64_t rptConfig)
{
    AscendC::ModelFactory& modelFactory = AscendC::ModelFactory::Instance();
    modelFactory.SetL3dRpt(rptConfig);
    ASCENDC_LOG(ASCENDC_LOG_DEBUG, "set_l3d_rpt(%lu);", rptConfig);
}

#if defined (__NPU_ARCH__) && __NPU_ARCH__ == 2002
constexpr int32_t LOAD_UNZIP_DST_UNIT = 512;
void LoadGmUnzipPv(void *dst, void *src, Hardware dstPos)
{
    uint32_t dstID = 0;
    const PVMemScope dstScope = GetPvMemType(dstPos);
    if (dstScope == PVMemScope::L0A) {
        dstID = 0;
    } else if (dstScope == PVMemScope::L0B) {
        dstID = 1;
    } else if (dstScope == PVMemScope::L1) {
        dstID = 0b10;
    } else {
        ASCENDC_ASSERT(false, { KERNEL_LOG(KERNEL_ERROR, "dst scope unsupported."); });
    }
    uint64_t readMemAddr = 0;
    uint64_t writeMemAddr = 0;
 
    encoding::LoadGmUnzipEncoding encoding(dstID);
    GPRRegPairList gprRegPairList{
        { static_cast<uint64_t>(encoding.xd), readMemAddr },
        { static_cast<uint64_t>(encoding.xn), writeMemAddr },
    };
 
    ModelFactory &modelFactory = ModelFactory::Instance();
    int32_t dstLen = *(reinterpret_cast<int8_t *>(src) + 1) * LOAD_UNZIP_DST_UNIT; // in zipped data
    int32_t srcLen = modelFactory.GetUnzipSrcLen(); // Parsed from the index table and obtained from the model.
    modelFactory.SetSubCoreId(0);
    modelFactory.SetGPRRegisters(gprRegPairList);
    modelFactory.SetInput(writeMemAddr, PVMemScope::OUT, src, srcLen);
    modelFactory.SetInput(readMemAddr, dstScope, dst, dstLen);
    modelFactory.Run(encoding.instrValue);
    modelFactory.GetOutput(readMemAddr, dstScope, dst, dstLen);
}
 
/* **************************************************************************************************
 * register load_gm_unzip cce instructions                                             *
 * ************************************************************************************************* */
#define REGISTER_LOADIMAGE_TO_DST(DST_SCOPE, DST_POS)                                                      \
    void load_gm_to_##DST_SCOPE##_unzip(__##DST_SCOPE##__ void *dst, __gm__ void *src)                     \
    {                                                                                                      \
        ASCENDC_LOG(ASCENDC_LOG_DEBUG, "%s((__%s__ void*)dst, (__gm__ void*)src);", __func__, #DST_SCOPE); \
        LoadGmUnzipPv(dst, src, Hardware::DST_POS);                                                        \
    }
 
REGISTER_LOADIMAGE_TO_DST(cb, L0B);
REGISTER_LOADIMAGE_TO_DST(cbuf, L1);
#endif
} // namespace AscendC
