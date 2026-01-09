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
 * \file kernel_operator_mm_debug.cpp
 * \brief
 */
#include "kernel_utils.h"
#include "encoding/instr_encoding.h"
#include "model/model_factory.h"
#include "common_cpu/kernel_operator_mm_debug_common.h"
#include "ascendc_log.h"
#include <vector>

namespace AscendC {
bool g_biasConvFlag = false;

template <typename DstT, typename Src0T, typename Src1T> void CheckMmadDtype()
{
#if defined (__NPU_ARCH__) && __NPU_ARCH__ == 3102
    // m310 mmad support s42s32, s82s32, f162f32
    auto res = SupportType<Tuple<DstT, Src0T, Src1T>,
        Tuple<int32_t, int4b_t, int4b_t>,
        Tuple<int32_t, int8_t, int8_t>,
        Tuple<float, half, half>>();
#else
    // v220 mmad support s8, f162f32, f322f32, bf162f32
    bool res = (std::is_same_v<DstT, int32_t> && std::is_same_v<Src0T, int8_t> && std::is_same_v<Src1T, int8_t>) ||
               (std::is_same_v<DstT, float> && std::is_same_v<Src0T, half> && std::is_same_v<Src1T, half>) ||
               (std::is_same_v<DstT, float> && std::is_same_v<Src0T, float> && std::is_same_v<Src1T, float>) ||
               (std::is_same_v<DstT, float> && std::is_same_v<Src0T, bfloat16_t> && std::is_same_v<Src1T, bfloat16_t>);
#if defined (__NPU_ARCH__) && ((__NPU_ARCH__ == 3101) || (__NPU_ARCH__ == 5102))
    // c310 extra support fp8_e5m2_t/fp8_e4m3fn_t/hifloat8_t
    res = res || (std::is_same_v<DstT, float> && std::is_same_v<Src0T, fp8_e5m2_t> &&
        std::is_same_v<Src1T, fp8_e5m2_t>);
    res = res || (std::is_same_v<DstT, float> && std::is_same_v<Src0T, fp8_e4m3fn_t> &&
        std::is_same_v<Src1T, fp8_e4m3fn_t>);
    res = res || (std::is_same_v<DstT, float> && std::is_same_v<Src0T, fp8_e5m2_t> &&
        std::is_same_v<Src1T, fp8_e4m3fn_t>);
    res = res || (std::is_same_v<DstT, float> && std::is_same_v<Src0T, fp8_e4m3fn_t> &&
        std::is_same_v<Src1T, fp8_e5m2_t>);
    res = res || (std::is_same_v<DstT, float> && std::is_same_v<Src0T, hifloat8_t> &&
        std::is_same_v<Src1T, hifloat8_t>);
#if defined(__NPU_ARCH__) && (__NPU_ARCH__ == 5102)
    res = res || (std::is_same_v<DstT, int32_t> && std::is_same_v<Src0T, int16_t> &&
        std::is_same_v<Src1T, int8_t>);
    res = res || (std::is_same_v<DstT, int32_t> && std::is_same_v<Src0T, int8_t> &&
        std::is_same_v<Src1T, int4b_t>);
    res = res || (std::is_same_v<DstT, int32_t> && std::is_same_v<Src0T, int16_t> &&
        std::is_same_v<Src1T, int16_t>);
    res = res || (std::is_same_v<DstT, int32_t> && std::is_same_v<Src0T, int4b_t> &&
        std::is_same_v<Src1T, int4b_t>);
#endif
#endif
#if defined (__NPU_ARCH__) && (__NPU_ARCH__ == 3003)
    res = std::is_same<DstT, half>::value && std::is_same<Src0T, half>::value &&
        std::is_same<Src1T, half>::value;
#endif
#endif
    (void)res;
    ASSERT(res && "data type unsupported");
}

#if defined (__NPU_ARCH__) && ((__NPU_ARCH__ == 3101) || (__NPU_ARCH__ == 5102))
namespace {
void Load2dTransposePvC310Impl(void* dst, void* src, const UnaryPvParams<DataType>& pvParams,
    const LoadData2dTransposeParamsV2& intriParams)
{
    uint32_t dstID = 0;
    if (pvParams.dstScope == PVMemScope::L0B) {
        dstID = 1;
    } else {
        ASSERT(false && "Unsupported dst scope for Load2DTranspose on current device.");
    }
    uint32_t dataType = static_cast<uint8_t>(pvParams.dstType);
    encoding::LoadSrcToDst2DTransV2Encoding encoding(dstID, dataType, static_cast<uint8_t>(Load2dv1AddrCalMode::INCR),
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
#if defined (__NPU_ARCH__) && ((__NPU_ARCH__ == 3101) || (__NPU_ARCH__ == 5102))
    modelFactory.RunWithPipeId(encoding.instrValue, static_cast<uint32_t>(PvPipeType::CUBE));
#else
    modelFactory.Run(encoding.instrValue);
#endif
    modelFactory.GetOutput(pvParams.readMemAddr, pvParams.dstScope, dst, pvParams.dstLen);
}
}
 
template <typename T>
void Load2DTransposeC310Pv(T* dst, T* src, Hardware dstPos, Hardware srcPos,
    const LoadData2dTransposeParamsV2& loadDataParams)
{
    const PVMemScope srcScope = GetPvMemType(srcPos);
    const PVMemScope dstScope = GetPvMemType(dstPos);
    DataType dataType;
    int fracNum = 1;
    if constexpr (sizeof(T) == sizeof(int16_t)) {
        dataType = DataType::F16;
        fracNum = 1;
    } else if constexpr (sizeof(T) == sizeof(int8_t)) {
        dataType = DataType::B8;
        fracNum = B8_FRACT_NUM;
    } else if constexpr (sizeof(T) == sizeof(int32_t)) {
        dataType = DataType::B32;
        fracNum = B32_FRACT_NUM;
    } else {
        ASSERT(false && "Unsupported dataType for Load2DTranspose");
    }
    struct UnaryPvParams<DataType> pvParams;
 
    if constexpr (sizeof(T) == sizeof(int16_t)) {
        pvParams.srcLen =
            loadDataParams.startIndex * BYTE_PER_FRACTAL +                                    // Start addr
            (loadDataParams.repeatTimes - 1) * loadDataParams.srcStride * BYTE_PER_FRACTAL +  // N-1 repeat length
            BYTE_PER_FRACTAL;                                                                 // Last repeat length
        pvParams.dstLen =
            (loadDataParams.repeatTimes - 1) * (loadDataParams.dstGap + 1) * BYTE_PER_FRACTAL +  // N-1 repeat length
            BYTE_PER_FRACTAL;
    } else {
        pvParams.srcLen =
            loadDataParams.startIndex * BYTE_PER_FRACTAL +                                    // Start addr
            (loadDataParams.repeatTimes - 1) * loadDataParams.srcStride * BYTE_PER_FRACTAL +  // N-1 repeat length
            (loadDataParams.srcFracGap + 1) * (fracNum - 1) * BYTE_PER_FRACTAL +              // Last repeat length
            BYTE_PER_FRACTAL;  // Last repeat last fractal
        pvParams.dstLen =
            (loadDataParams.repeatTimes - 1) * (loadDataParams.dstGap + 1) * BYTE_PER_FRACTAL +  // N-1 repeat length
            (loadDataParams.dstFracGap + 1) * (fracNum - 1) * BYTE_PER_FRACTAL +                 // Last repeat length
            BYTE_PER_FRACTAL;
    }
 
    pvParams.dstScope = dstScope;
    pvParams.srcScope = srcScope;
    pvParams.dstType = dataType;
    pvParams.srcType = dataType;
    pvParams.readMemAddr = 0;
    pvParams.writeMemAddr = 0;
    Load2dTransposePvC310Impl(static_cast<void*>(dst), static_cast<void*>(src), pvParams, loadDataParams);
}
#endif

#if defined (__NPU_ARCH__) && (__NPU_ARCH__ == 3002 || __NPU_ARCH__ == 3003 || __NPU_ARCH__ == 3103 || __NPU_ARCH__ == 3113)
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

#if defined (__NPU_ARCH__) && (__NPU_ARCH__ != 3103) && (__NPU_ARCH__ != 3113)
template <typename T>
void Load2DTransposePv(T* dst, T* src, Hardware dstPos, Hardware srcPos,
    const LoadData2dTransposeParams& loadDataParams)
{
    const PVMemScope srcScope = GetPvMemType(srcPos);
    const PVMemScope dstScope = GetPvMemType(dstPos);

    DataType dataType = InferDataType<T>();
    int32_t fracNum = 1;
    if constexpr (std::is_same<T, int4b_t>::value) {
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
    pvParams.dstScope = dstScope;
    pvParams.srcScope = srcScope;
    pvParams.dstType = dataType;
    pvParams.srcType = dataType;
    pvParams.readMemAddr = 0;
    pvParams.writeMemAddr = 0;

    Load2dv1PvTransposeImpl(static_cast<void*>(dst), static_cast<void*>(src), pvParams, loadDataParams);
}
#endif
#endif

#if defined (__NPU_ARCH__) && __NPU_ARCH__ == 3102
void Load2dTransposePvM310Impl(void* dst, void* src, const UnaryPvParams<DataType>& pvParams,
    const LoadData2dTransposeParamsV2& intriParams)
{
    uint32_t dstID = 0;
    if (pvParams.dstScope == PVMemScope::L0B) {
        dstID = 1;
    } else {
        ASSERT(false && "Unsupported dst scope for Load2DTranspose BS9SX2A/MC61AM21A.");
    }
    uint32_t dataType = static_cast<uint8_t>(pvParams.dstType);
    encoding::LoadSrcToDst2DTransV2Encoding encoding(dstID, dataType, static_cast<uint8_t>(Load2dv1AddrCalMode::INCR),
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

template <typename T>
void Load2DTransposeM310Pv(T* dst, T* src, Hardware dstPos, Hardware srcPos,
    const LoadData2dTransposeParamsV2& loadDataParams)
{
    const PVMemScope srcScope = GetPvMemType(srcPos);
    const PVMemScope dstScope = GetPvMemType(dstPos);
    DataType dataType = InferDataType<T>();
    int32_t fracNum = 1;
    if constexpr ((std::is_same<T, int4b_t>::value)) {
        fracNum = B4_FRACT_NUM;
    } else if constexpr (sizeof(T) == sizeof(int16_t)) {
        fracNum = 1;
    } else if constexpr (sizeof(T) == sizeof(int8_t)) {
        fracNum = B8_FRACT_NUM;
    } else {
        ASSERT(false && "Unsupported dataType for Load2DTranspose BS9SX2A/MC61AM21A.");
    }
    struct UnaryPvParams<DataType> pvParams;

    if constexpr (sizeof(T) == sizeof(int16_t)) {
        pvParams.srcLen = loadDataParams.startIndex * BYTE_PER_FRACTAL +                                        // Start addr
                          (loadDataParams.repeatTimes - 1) * loadDataParams.srcStride * BYTE_PER_FRACTAL +      // N-1 repeat length
                          BYTE_PER_FRACTAL;                                                                     // Last repeat length
        pvParams.dstLen = (loadDataParams.repeatTimes - 1) * (loadDataParams.dstGap + 1) * BYTE_PER_FRACTAL +   // N-1 repeat length
                          BYTE_PER_FRACTAL;
    } else {
        pvParams.srcLen = loadDataParams.startIndex * BYTE_PER_FRACTAL +                                        // Start addr
                          (loadDataParams.repeatTimes - 1) * loadDataParams.srcStride * BYTE_PER_FRACTAL +      // N-1 repeat length
                          (loadDataParams.srcFracGap + 1) * (fracNum - 1) * BYTE_PER_FRACTAL +                  // Last repeat length
                           BYTE_PER_FRACTAL;                                                                    // Last repeat last fractal
        pvParams.dstLen = (loadDataParams.repeatTimes - 1) * (loadDataParams.dstGap + 1) * BYTE_PER_FRACTAL +   // N-1 repeat length
                          (loadDataParams.dstFracGap + 1) * (fracNum - 1) * BYTE_PER_FRACTAL +                  // Last repeat length
                          BYTE_PER_FRACTAL;
    }

    pvParams.dstScope = dstScope;
    pvParams.srcScope = srcScope;
    pvParams.dstType = dataType;
    pvParams.srcType = dataType;
    pvParams.readMemAddr = 0;
    pvParams.writeMemAddr = 0;
    Load2dTransposePvM310Impl(static_cast<void*>(dst), static_cast<void*>(src), pvParams, loadDataParams);
}
#endif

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
    }

    encoding::LoadL1ToDst3Dv2Encoding<T> encoding(dst0, dst1, dataType0, dataType1, intriParams);
    uint64_t l13DSize = 0;
    GPRRegPairList gprRegPairList {
        { static_cast<uint64_t>(encoding.xd), pvParams.readMemAddr },
        { static_cast<uint64_t>(encoding.xn), pvParams.writeMemAddr },
        { static_cast<uint64_t>(encoding.xm), encoding.xmValue },
        { static_cast<uint64_t>(encoding.xt), encoding.xtValue },
    };
    SPRRegPairList sprRegPairList {
        { "MASK0", pvParams.iMASK0 },
        { "MASK1", pvParams.iMASK1 },
        { "L1_3D_SIZE", l13DSize },
        { "PADDING", ModelFactory::Instance().GetSprPadding() },
    };

    ModelFactory& modelFactory = ModelFactory::Instance();
    modelFactory.SetSubCoreId(0);
    modelFactory.SetGPRRegisters(gprRegPairList);
    modelFactory.SetSPRRegisters(sprRegPairList);
#if defined (__NPU_ARCH__) && (__NPU_ARCH__ == 3102 || (__NPU_ARCH__ == 3101) || \
    (__NPU_ARCH__ == 5102))
    modelFactory.SetSPRRegisters({ { "L3D_RPT", ModelFactory::Instance().GetL3dRpt() } });
#endif
    if (intriParams.fMatrixCtrl) {
        modelFactory.SetSPRRegisters({ { "FMATRIX_B", ModelFactory::Instance().GetSprFMatrixB() } });
    } else {
        modelFactory.SetSPRRegisters({ { "FMATRIX", ModelFactory::Instance().GetSprFMatrix() } });
    }
    modelFactory.SetInput(pvParams.writeMemAddr, PVMemScope::L1, src, pvParams.srcLen);
    modelFactory.SetInput(pvParams.readMemAddr, pvParams.dstScope, dst, pvParams.dstLen);
#if defined (__NPU_ARCH__) && ((__NPU_ARCH__ == 3101) || (__NPU_ARCH__ == 5102))
    modelFactory.RunWithPipeId(encoding.instrValue, static_cast<uint32_t>(PvPipeType::MTE1));
#else
    modelFactory.Run(encoding.instrValue);
#endif
    modelFactory.GetOutput(pvParams.readMemAddr, pvParams.dstScope, dst, pvParams.dstLen);
}

template <typename T>
void Load3DV2Pv(T* dst, T* src, Hardware dstPos, Hardware srcPos, const LoadData3DParamsV2<T>& loadDataParams)
{
    CheckLoad3dV2Param<T>(loadDataParams);
    CheckLoad3dV2Dst<T>(dstPos);
    const PVMemScope dstScope = GetPvMemType(dstPos);
    const PVMemScope srcScope = GetPvMemType(srcPos);

    DataType dataType = InferDataType<T>();
    uint32_t l1W = 0;
    uint32_t l1H = 0;
    uint32_t fMatrixBitWidth = 16;
    if (!loadDataParams.fMatrixCtrl) {
        l1W = ModelFactory::Instance().GetSprFMatrix() & 0xffff;
        l1H = (ModelFactory::Instance().GetSprFMatrix() >> fMatrixBitWidth) & 0xffff;
    } else {
        l1W = ModelFactory::Instance().GetSprFMatrixB() & 0xffff;
        l1H = (ModelFactory::Instance().GetSprFMatrixB() >> fMatrixBitWidth) & 0xffff;
    }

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
namespace {
void MmadPvImpl(void* dst, void* srcFm, void* srcFilter, const BinaryPvParams<MMADDataType>& pvParams, uint16_t m,
    uint16_t k, uint16_t n, uint8_t unitFlag, bool kDirectionAlign, bool cmatrixSource, bool cmatrixInitVal,
    bool biasConvFlagInMmad, bool isHif8, uint64_t bias)
{
    (void)unitFlag;
    // if M310 or C310, kDirectionAlign is replaced by gemvCtrl
    (void)kDirectionAlign;
    (void)bias;
    encoding::MmadMmadEncoding encoding(static_cast<uint32_t>(pvParams.dstType), m, k, n, unitFlag, kDirectionAlign,
        cmatrixSource, cmatrixInitVal);
    ModelFactory& modelFactory = ModelFactory::Instance();
    modelFactory.SetSubCoreId(0);
    GPRRegPairList gprRegPairList {
        { static_cast<uint64_t>(encoding.xd), pvParams.writeMemAddr },
        { static_cast<uint64_t>(encoding.xn), pvParams.readMem0Addr },
        { static_cast<uint64_t>(encoding.xm), pvParams.readMem1Addr },
        { static_cast<uint64_t>(encoding.xt), encoding.xtValue },
    };

    modelFactory.SetGPRRegisters(gprRegPairList);
    // for hifloat8_t need set SPR.CTRL[45] = 1'b1
    if (isHif8) {
        constexpr uint64_t hif8CtrlBit = 45;
        uint64_t value = static_cast<uint64_t>(1) << hif8CtrlBit;
        SPRRegPairList sprRegPairList { { "CTRL", value } };
        modelFactory.SetSPRRegisters(sprRegPairList);
    }
    modelFactory.SetInput(pvParams.writeMemAddr, pvParams.dstScope, dst, pvParams.dstLen);
    modelFactory.SetInput(pvParams.readMem0Addr, pvParams.src0Scope, srcFm, pvParams.src0Len);
    modelFactory.SetInput(pvParams.readMem1Addr, pvParams.src1Scope, srcFilter, pvParams.src1Len);
    PVMemScope biasScope = PVMemScope::BT;
    if (cmatrixSource == 0) {
        biasScope = PVMemScope::L0C;
    }

    uint64_t biasAddr = bias;
    if (cmatrixSource == 1U && biasAddr == 0U && modelFactory.biasTensor_ != nullptr) {
        biasAddr = reinterpret_cast<uint64_t>(modelFactory.biasTensor_);
    }

    if (cmatrixInitVal == 0 && biasAddr != 0) {
        if (biasConvFlagInMmad) {
            std::vector<float> biasConv(n, 0);
            for (uint32_t i = 0; i < n; i++) {
                biasConv[i] = float(*(reinterpret_cast<half*>(modelFactory.biasTensor_) + i));
            }
            modelFactory.SetInput(0, PVMemScope::BT, biasConv.data(), n * sizeof(pvParams.dstType));
        } else {
            modelFactory.SetInput(0, biasScope, reinterpret_cast<void*>(biasAddr), n * sizeof(pvParams.dstType));
        }
    }

#if defined (__NPU_ARCH__) && ((__NPU_ARCH__ == 3101) || (__NPU_ARCH__ == 5102))
    modelFactory.RunWithPipeId(encoding.instrValue, static_cast<uint32_t>(PvPipeType::CUBE));
#else
    modelFactory.Run(encoding.instrValue);
#endif

    modelFactory.GetOutput(pvParams.writeMemAddr, pvParams.dstScope, dst, pvParams.dstLen);
}

#if defined(__NPU_ARCH__) && (__NPU_ARCH__ == 5102)
void MmadPvImpl(void* dst, void* srcFm, void* srcFilter, const BinaryPvParams<MMADDataTypeM510>& pvParams, uint16_t m,
    uint16_t k, uint16_t n, uint8_t fix_shift_val, uint8_t unitFlag, bool sub_dtype, bool kDirectionAlign, bool cmatrixSource, bool cmatrixInitVal,
    bool biasConvFlagInMmad, bool isHif8)
{
    (void)unitFlag;
    (void)kDirectionAlign; // in m510, kDirectionAlign = gemvCtrl
    (void)biasConvFlagInMmad;
    (void)fix_shift_val;
    (void)sub_dtype;
    (void)isHif8;
    encoding::MmadMmadEncoding encoding(static_cast<uint32_t>(pvParams.dstType), m, k, n, unitFlag, kDirectionAlign,
        cmatrixSource, cmatrixInitVal);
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
    if ((cmatrixSource == 1) && (cmatrixInitVal == 0) && (modelFactory.biasTensor_ != nullptr)) {
        if (biasConvFlagInMmad) {
            float biasConv[n] = {0};
            for (uint32_t i = 0; i < n; i++) {
                biasConv[i] = float(*(reinterpret_cast<half*>(modelFactory.biasTensor_) + i));
            }
            modelFactory.SetInput(0, PVMemScope::BT, (void*)biasConv, n * sizeof(pvParams.dstType));
        } else {
            modelFactory.SetInput(0, PVMemScope::BT, modelFactory.biasTensor_, n * sizeof(pvParams.dstType));
        }
    }
    modelFactory.RunWithPipeId(encoding.instrValue, static_cast<uint32_t>(PvPipeType::CUBE));
    modelFactory.GetOutput(pvParams.writeMemAddr, pvParams.dstScope, dst, pvParams.dstLen);
}
#endif
}

template <typename DstT, typename Src0T, typename Src1T>
void MmadPv(DstT* dst, Src0T* fm, Src1T* filter, uint16_t m, uint16_t k, uint16_t n, uint8_t unitFlag,
    bool kDirectionAlign, bool cmatrixSource, bool cmatrixInitVal, uint64_t bias = 0)
{
    CheckMmadDtype<DstT, Src0T, Src1T>();
    MMADDataType dataType = InferMmadDtype<DstT, Src0T, Src1T>();

    bool isHif8 = std::is_same_v<Src0T, hifloat8_t> && std::is_same_v<Src1T, hifloat8_t>;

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
        kDirectionAlign, cmatrixSource, cmatrixInitVal, g_biasConvFlag, isHif8, bias);
}

#if defined(__NPU_ARCH__) && (__NPU_ARCH__ == 5102)
template <typename DstT, typename Src0T, typename Src1T>
void MmadPv(DstT* dst, Src0T* fm, Src1T* filter, uint16_t m, uint16_t k, uint16_t n, uint8_t fix_shift_val, uint8_t unitFlag,
    bool kDirectionAlign, bool cmatrixSource, bool cmatrixInitVal)
{
    bool sub_dtype = false;
    CheckMmadDtype<DstT, Src0T, Src1T>();

    MMADDataTypeM510 dataType = InferMmadDtypeM510<DstT, Src0T, Src1T>();

    bool isHif8 = std::is_same_v<Src0T, hifloat8_t> && std::is_same_v<Src1T, hifloat8_t>;

    struct BinaryPvParams<MMADDataTypeM510> pvParams;

    int32_t mRound = DivCeil(m, BLOCK_CUBE) * BLOCK_CUBE;
    int32_t kRoundBlkParam = k * sizeof(Src1T);
    int32_t kRound = ((kRoundBlkParam + DEFAULT_C0_SIZE - 1) / DEFAULT_C0_SIZE) * DEFAULT_C0_SIZE / sizeof(Src1T);
    int32_t nRound = DivCeil(n, BLOCK_CUBE) * BLOCK_CUBE;

    pvParams.dstLen = mRound * nRound * sizeof(DstT);
    pvParams.src0Len = mRound * kRound * sizeof(Src0T);
    constexpr int32_t HALF_INT8_SIZE = 2;
    if (dataType == MMADDataTypeM510::S8S4) {
        pvParams.src1Len = kRound * nRound * sizeof(int8_t) / HALF_INT8_SIZE;
    } else if (dataType == MMADDataTypeM510::S4) {
        pvParams.src0Len = mRound * kRound * sizeof(int8_t) / HALF_INT8_SIZE;
        pvParams.src1Len = kRound * nRound * sizeof(int8_t) / HALF_INT8_SIZE;
    } else {
        pvParams.src1Len = kRound * nRound * sizeof(Src1T);
    }
    pvParams.dstScope = PVMemScope::L0C;
    pvParams.src0Scope = PVMemScope::L0A;
    pvParams.src1Scope = PVMemScope::L0B;
    pvParams.dstType = dataType;
    pvParams.src0Type = dataType;
    pvParams.src1Type = dataType;
    pvParams.readMem0Addr = 0;
    pvParams.readMem1Addr = 0;
    pvParams.writeMemAddr = 0;
    MmadPvImpl(static_cast<void*>(dst), static_cast<void*>(fm), static_cast<void*>(filter), pvParams, m, k, n, fix_shift_val, unitFlag,
        sub_dtype, kDirectionAlign, cmatrixSource, cmatrixInitVal, g_biasConvFlag, isHif8);
}
#endif

/* **************************************************************************************************
 * register create_ca_cb_matrix instructions                                             *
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
#if defined (__NPU_ARCH__) && ((__NPU_ARCH__ == 3101) || (__NPU_ARCH__ == 5102))
    modelFactory.RunWithPipeId(encoding.instrValue, static_cast<uint32_t>(PvPipeType::CUBE));
#else
    modelFactory.Run(encoding.instrValue);
#endif
    modelFactory.GetOutput(readMemAddr, GetPvMemType(dstPos), dstx, dstLen);
}

/* **************************************************************************************************
 * register load data cce instructions                                             *
 * ************************************************************************************************* */

#if defined (__NPU_ARCH__) && __NPU_ARCH__ == 3102
#define REGISTER_LOAD_CBUF2CX_TRANSPOSE(TYPE, INSTR_NAME, DST_SCOPE, SRC_SCOPE, DST_POS, SRC_POS)             \
    void INSTR_NAME(DST_SCOPE TYPE *dst,                                                                      \
        SRC_SCOPE TYPE *src,                                                                                  \
        uint16_t indexID,                                                                                     \
        uint8_t repeat,                                                                                       \
        uint16_t srcStride,                                                                                   \
        uint16_t dstGap,                                                                                      \
        bool addrCalMode,                                                                                     \
        uint16_t dstFracGap,                                                                                  \
        uint16_t srcFracGap)                                                                                  \
    {                                                                                                         \
        ASCENDC_LOG(ASCENDC_LOG_DEBUG,                                                                        \
            "%s((%s %s*)dst, (%s %s*)src, indexId=%hu, repeat=%hhu, srcStride=%hu, dstGap=%hu, "              \
            "addr_cal_mode_t=%hhu, dstFracGap=%hu, srcFracGap=%hu);",                                         \
            __func__,                                                                                         \
            #DST_SCOPE,                                                                                       \
            #TYPE,                                                                                            \
            #SRC_SCOPE,                                                                                       \
            #TYPE,                                                                                            \
            indexID,                                                                                          \
            repeat,                                                                                           \
            srcStride,                                                                                        \
            dstGap,                                                                                           \
            static_cast<uint8_t>(addrCalMode),                                                                \
            dstFracGap,                                                                                       \
            srcFracGap);                                                                                      \
        Load2DTransposeM310Pv(dst,                                                                            \
            src,                                                                                              \
            Hardware::DST_POS,                                                                                \
            Hardware::SRC_POS,                                                                                \
            {indexID, repeat, srcStride, dstGap, dstFracGap, srcFracGap, static_cast<uint8_t>(addrCalMode)}); \
    }

#define REGISTER_LOAD_CBUF2CX_TRANSPOSE_ALL(INSTR_NAME, DST_SCOPE, SRC_SCOPE, DST_POS, SRC_POS)  \
    REGISTER_LOAD_CBUF2CX_TRANSPOSE(uint8_t, INSTR_NAME, DST_SCOPE, SRC_SCOPE, DST_POS, SRC_POS) \
    REGISTER_LOAD_CBUF2CX_TRANSPOSE(int8_t, INSTR_NAME, DST_SCOPE, SRC_SCOPE, DST_POS, SRC_POS)  \
    REGISTER_LOAD_CBUF2CX_TRANSPOSE(half, INSTR_NAME, DST_SCOPE, SRC_SCOPE, DST_POS, SRC_POS)

REGISTER_LOAD_CBUF2CX_TRANSPOSE_ALL(load_cbuf_to_cb_transpose, __cb__, __cbuf__, L0B, L1);

void load_cbuf_to_cb_transpose_s4(__cb__ void *dst, __cbuf__ void *src, uint16_t indexID, uint8_t repeat,
    uint16_t srcStride, uint16_t dstStride, bool addrmode, uint16_t dstFracStride, uint16_t srcFracStride)
{
    ASCENDC_LOG(ASCENDC_LOG_DEBUG,
        "%s(__cb__ void *dst, __cbuf__ void *src, indexId=%hu, repeat=%hhu, srcStride=%hu, dstGap=%hu, "
        "addr_cal_mode_t=%hhu, dstFracGap=%hu, srcFracGap=%hu);",
        __func__,
        indexID,
        repeat,
        srcStride,
        dstStride,
        static_cast<uint8_t>(addrmode),
        dstFracStride,
        srcFracStride);
    Load2DTransposeM310Pv<int4b_t>((int4b_t*)dst,
        (int4b_t*)src,
        Hardware::L0B,
        Hardware::L1,
        {indexID, repeat, srcStride, dstStride, dstFracStride, srcFracStride, static_cast<uint8_t>(addrmode)});
}
#elif defined (__NPU_ARCH__) && ((__NPU_ARCH__ == 3101) || (__NPU_ARCH__ == 5102))
#define REGISTER_LOAD_CBUF2CX_TRANSPOSE(TYPE, INSTR_NAME, DST_SCOPE, SRC_SCOPE, DST_POS, SRC_POS)             \
    void INSTR_NAME(DST_SCOPE TYPE *dst, SRC_SCOPE TYPE *src, uint16_t indexID, uint8_t repeat,               \
        uint16_t srcStride, uint16_t dstGap, bool addrCalMode, uint16_t dstFracGap, uint16_t srcFracGap)      \
    {                                                                                                         \
        ASCENDC_LOG(ASCENDC_LOG_DEBUG, "%s((%s %s*)dst, (%s %s*)src, indexId=%hu, repeat=%hhu,"               \
            "srcStride=%hu, dstGap=%hu, addr_cal_mode_t=%hhu, dstFracGap=%hu, srcFracGap=%hu);",              \
            __func__, #DST_SCOPE, #TYPE, #SRC_SCOPE, #TYPE, indexID, repeat, srcStride, dstGap,               \
            static_cast<uint8_t>(addrCalMode), dstFracGap, srcFracGap);                                       \
        Load2DTransposeC310Pv(dst, src, Hardware::DST_POS, Hardware::SRC_POS,                                 \
            {indexID, repeat, srcStride, dstGap, dstFracGap, srcFracGap, static_cast<uint8_t>(addrCalMode)}); \
    }
 
#define REGISTER_LOAD_CBUF2CX_TRANSPOSE_ALL(INSTR_NAME, DST_SCOPE, SRC_SCOPE, DST_POS, SRC_POS)     \
    REGISTER_LOAD_CBUF2CX_TRANSPOSE(uint8_t, INSTR_NAME, DST_SCOPE, SRC_SCOPE, DST_POS, SRC_POS)    \
    REGISTER_LOAD_CBUF2CX_TRANSPOSE(int8_t, INSTR_NAME, DST_SCOPE, SRC_SCOPE, DST_POS, SRC_POS)     \
    REGISTER_LOAD_CBUF2CX_TRANSPOSE(half, INSTR_NAME, DST_SCOPE, SRC_SCOPE, DST_POS, SRC_POS)       \
    REGISTER_LOAD_CBUF2CX_TRANSPOSE(bfloat16_t, INSTR_NAME, DST_SCOPE, SRC_SCOPE, DST_POS, SRC_POS) \
    REGISTER_LOAD_CBUF2CX_TRANSPOSE(int32_t, INSTR_NAME, DST_SCOPE, SRC_SCOPE, DST_POS, SRC_POS)    \
    REGISTER_LOAD_CBUF2CX_TRANSPOSE(uint32_t, INSTR_NAME, DST_SCOPE, SRC_SCOPE, DST_POS, SRC_POS)   \
    REGISTER_LOAD_CBUF2CX_TRANSPOSE(float, INSTR_NAME, DST_SCOPE, SRC_SCOPE, DST_POS, SRC_POS)
 
REGISTER_LOAD_CBUF2CX_TRANSPOSE_ALL(load_cbuf_to_cb_transpose, __cb__, __cbuf__, L0B, L1);

#else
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

#if defined (__NPU_ARCH__) && (__NPU_ARCH__ != 3103) && (__NPU_ARCH__ != 3113)
REGISTER_LOAD_CBUF2CX_TRANSPOSE_ALL(load_cbuf_to_ca_transpose, __ca__, __cbuf__, L0A, L1);
REGISTER_LOAD_CBUF2CX_TRANSPOSE_ALL(load_cbuf_to_cb_transpose, __cb__, __cbuf__, L0B, L1);
void load_cbuf_to_cb_transpose_s4(__cb__ void *dst, __cbuf__ void *src, uint16_t indexID, uint8_t repeat,
    uint16_t srcStride, uint16_t dstGap, bool addrCalMode, uint16_t dstFracGap)
{
    ASCENDC_LOG(ASCENDC_LOG_DEBUG,
        "%s(__cb__ void *dst, __cbuf__ void *src, indexId=%hu, repeat=%hhu, srcStride=%hu, dstGap=%hu, "
        "addrCalMode=%hhu, dstFracGap=%hu);",
        __func__,
        indexID,
        repeat,
        srcStride,
        dstGap,
        static_cast<uint8_t>(addrCalMode),
        dstFracGap);
        Load2DTransposePv<int4b_t>((int4b_t*)dst, (int4b_t*)src, Hardware::L0B, Hardware::L1,
            { indexID, repeat, srcStride, dstGap, dstFracGap, static_cast<uint8_t>(addrCalMode)});
}
#endif
#endif

#if defined (__NPU_ARCH__) && ((__NPU_ARCH__ == 3101) || (__NPU_ARCH__ == 5102))
template <typename T>
void LoadOutToDst2DV2Pv(T *dst, T *src, Hardware dstPos, Hardware srcPos, const LoadData2DParamsV2 &loadDataParams,
    uint8_t decompMode = 0)
{
    const PVMemScope srcScope = GetPvMemType(srcPos);
    const PVMemScope dstScope = GetPvMemType(dstPos);

    int32_t srcStride = ModelFactory::Instance().GetMte2SrcPara();
    uint32_t srcFracSize = BYTE_PER_FRACTAL;

#if (__NPU_ARCH__ == 5102)
    uint32_t srcFracSizeS2S8 = 128;
    uint32_t srcFracSizeS2S4 = 256;

    if (decompMode == static_cast<uint8_t>(DecompMode::S2S8)) { // s2s8
        srcFracSize = srcFracSizeS2S8;
    } else if (decompMode == static_cast<uint8_t>(DecompMode::S2S4) || decompMode == static_cast<uint8_t>(DecompMode::S4S8)) { // s2s4 or s4s8
        srcFracSize = srcFracSizeS2S4;
    }
#endif
    uint32_t srcLen = (loadDataParams.kStartPosition + loadDataParams.kStep) * std::abs(srcStride) * srcFracSize;
    uint32_t dstLen = (loadDataParams.mStep * loadDataParams.kStep) * BYTE_PER_FRACTAL;
    uint64_t writeMemAddr = 0;
    uint64_t readMemAddr = 0;

    uint32_t dstID = 0;
    if (dstScope == PVMemScope::L1) {
        dstID = HALF_FACTOR; // dst is L1
    } else {
        ASSERT(false && "dst scope only support l1.");
    }
    uint32_t pipeID = 0;
    if (srcScope == PVMemScope::OUT) {
        pipeID = static_cast<uint32_t>(PvPipeType::MTE2);
    } else {
        ASSERT(false && "src scope only support out.");
    }
#if (defined(__NPU_ARCH__) && (__NPU_ARCH__ == 5102))
    encoding::LoadOutToDst2DV2Encoding encoding(dstID, loadDataParams, decompMode);
#else
    (void)decompMode;
    encoding::LoadOutToDst2DV2Encoding encoding(dstID, loadDataParams);
#endif
    GPRRegPairList gprRegPairList{
        { static_cast<uint64_t>(encoding.xd), readMemAddr },
        { static_cast<uint64_t>(encoding.xn), writeMemAddr },
        { static_cast<uint64_t>(encoding.xm), encoding.xmValue },
        { static_cast<uint64_t>(encoding.xt), encoding.xtValue },
    };
#if (defined(__NPU_ARCH__) && (__NPU_ARCH__ == 5102))
    SPRRegPairList sprRegPairList{
        { "MTE2_SRC_PARA", static_cast<uint64_t>(srcStride) },
        { "MTE2_QTABLE0", ModelFactory::Instance().GetMte2QTable0() },
        { "MTE2_QTABLE1", ModelFactory::Instance().GetMte2QTable1() },
    };
#else
    SPRRegPairList sprRegPairList{
        { "MTE2_SRC_PARA", static_cast<uint64_t>(srcStride) },
    };
#endif

    ModelFactory &modelFactory = ModelFactory::Instance();
    modelFactory.SetSubCoreId(0);
    modelFactory.SetGPRRegisters(gprRegPairList);
    modelFactory.SetSPRRegisters(sprRegPairList);
    modelFactory.SetInput(writeMemAddr, srcScope, src, srcLen);
    modelFactory.SetInput(readMemAddr, dstScope, dst, dstLen);
    modelFactory.RunWithPipeId(encoding.instrValue, pipeID); // pipe_id is MTE1/MTE2
    modelFactory.GetOutput(readMemAddr, dstScope, dst, dstLen);
}

namespace {
uint32_t GetTransposeDstKstep(const uint32_t dataType, const uint16_t mStep)
{
    if (LOAD2DV2_PER_BLOCK_NUM_MAP.find(dataType) != LOAD2DV2_PER_BLOCK_NUM_MAP.end()) {
        return mStep * 16 / LOAD2DV2_PER_BLOCK_NUM_MAP.at(dataType); // mstep unit is 16
    }
    ASSERT(false && "Unsupported dataType for Load2DV2.");
    return 0;
}
}

template <typename T>
void LoadL1ToDst2DV2Pv(T *dst, T *src, Hardware dstPos, Hardware srcPos, const LoadData2DParamsV2 &loadDataParams)
{
    const PVMemScope srcScope = GetPvMemType(srcPos);
    const PVMemScope dstScope = GetPvMemType(dstPos);
    uint32_t dataType;
    if ((std::is_same_v<T, half>) || (std::is_same_v<T, uint16_t>) || (std::is_same_v<T, int16_t>) ||
        (std::is_same_v<T, bfloat16_t>)) {
        dataType = static_cast<uint8_t>(DataType::F16);
    } else if ((std::is_same_v<T, uint8_t>) || (std::is_same_v<T, int8_t>) || (std::is_same_v<T, fp8_e5m2_t>) ||
               (std::is_same_v<T, fp8_e4m3fn_t>) || (std::is_same_v<T, hifloat8_t>)) {
        dataType = static_cast<uint8_t>(DataType::B8);
    } else if ((std::is_same_v<T, uint32_t>) || (std::is_same_v<T, int32_t>) || (std::is_same_v<T, float>)) {
        dataType = static_cast<uint8_t>(DataType::B32);
    } else if ((std::is_same_v<T, fp4x2_e1m2_t>) || (std::is_same_v<T, fp4x2_e2m1_t>) || (std::is_same_v<T, int4b_t>)) {
        dataType = static_cast<uint8_t>(DataType::B4);
    } else {
        ASSERT(false && "Unsupported dataType for Load2DV2.");
    }

    uint32_t srcLen =
        (loadDataParams.kStartPosition + loadDataParams.kStep) * std::abs(loadDataParams.srcStride) * BYTE_PER_FRACTAL;
    uint32_t dstLen = 0;
    if (loadDataParams.ifTranspose) {
        uint32_t transposeDstKstep = GetTransposeDstKstep(dataType, loadDataParams.mStep);
#if (defined(__NPU_ARCH__) && (__NPU_ARCH__ == 5102))
        dstLen = (std::max(loadDataParams.dstStride, loadDataParams.mStep) * transposeDstKstep) * BYTE_PER_FRACTAL;
#else
        dstLen = (loadDataParams.dstStride * transposeDstKstep) * BYTE_PER_FRACTAL;
#endif
    } else {
#if (defined(__NPU_ARCH__) && (__NPU_ARCH__ == 5102))
        dstLen = (std::max(loadDataParams.dstStride, loadDataParams.mStep) * loadDataParams.kStep) * BYTE_PER_FRACTAL;
#else
        dstLen = (loadDataParams.dstStride * loadDataParams.kStep) * BYTE_PER_FRACTAL;
#endif
    }

    uint64_t writeMemAddr = 0;
    uint64_t readMemAddr = 0;

    uint32_t dstID = 0;
    if (dstScope == PVMemScope::L0A) {
        dstID = 0; // dst is L0A
    } else if (dstScope == PVMemScope::L0B) {
        dstID = 1; // dst is L0B
    } else {
        ASSERT(false && "dst scope only support l0a/l0b.");
    }

    encoding::LoadL1ToDst2DV2Encoding encoding(dstID, dataType, loadDataParams);
    GPRRegPairList gprRegPairList{
        { static_cast<uint64_t>(encoding.xd), readMemAddr },
        { static_cast<uint64_t>(encoding.xn), writeMemAddr },
        { static_cast<uint64_t>(encoding.xm), encoding.xmValue },
        { static_cast<uint64_t>(encoding.xt), encoding.xtValue },
    };
    ModelFactory &modelFactory = ModelFactory::Instance();
    modelFactory.SetSubCoreId(0);
    modelFactory.SetGPRRegisters(gprRegPairList);
    modelFactory.SetInput(writeMemAddr, srcScope, src, srcLen);
    modelFactory.SetInput(readMemAddr, dstScope, dst, dstLen);
    modelFactory.RunWithPipeId(encoding.instrValue, static_cast<uint32_t>(PvPipeType::MTE1));
    modelFactory.GetOutput(readMemAddr, dstScope, dst, dstLen);
}

template <typename T>
void LoadL1ToDstMx2DV2Pv(
    uint64_t dst, T *src, Hardware dstPos, Hardware srcPos, const LoadData2DMxParams &loadDataParams)
{
    const PVMemScope srcScope = GetPvMemType(srcPos);
    PVMemScope dstScope = PVMemScope::L0AMX;
    if (dstPos == Hardware::L0B) {
        dstScope = PVMemScope::L0BMX;
    }

    uint32_t srcLen =
        (loadDataParams.xStartPosition + loadDataParams.xStep) * loadDataParams.srcStride * ONE_BLK_SIZE;
    uint32_t dstLen = (loadDataParams.dstStride * loadDataParams.xStep) * ONE_BLK_SIZE;

    uint64_t writeMemAddr = 0;
    uint64_t readMemAddr = 0;

    uint32_t dstID = 0;
    if (dstScope == PVMemScope::L0AMX) {
        dstID = 0; // dst is L0AMX
    } else if (dstScope == PVMemScope::L0BMX) {
        dstID = 1; // dst is L0BMX
    } else {
        ASSERT(false && "dst scope only support l0a_mx/l0b_mx.");
    }

    encoding::LoadL1ToDstMx2DV2Encoding encoding(dstID, loadDataParams);
    GPRRegPairList gprRegPairList{
        { static_cast<uint64_t>(encoding.xd), readMemAddr },
        { static_cast<uint64_t>(encoding.xn), writeMemAddr },
        { static_cast<uint64_t>(encoding.xm), encoding.xmValue },
        { static_cast<uint64_t>(encoding.xt), encoding.xtValue },
    };
    ModelFactory &modelFactory = ModelFactory::Instance();
    modelFactory.SetSubCoreId(0);
    modelFactory.SetGPRRegisters(gprRegPairList);
    modelFactory.SetInput(writeMemAddr, srcScope, src, srcLen);
    modelFactory.SetInput(readMemAddr, dstScope, reinterpret_cast<void *>(dst), dstLen);
    modelFactory.RunWithPipeId(encoding.instrValue, static_cast<uint32_t>(PvPipeType::MTE1));
    modelFactory.GetOutput(readMemAddr, dstScope, reinterpret_cast<void *>(dst), dstLen);
}

template <typename DstT, typename Src0T, typename Src1T>
void MmadMxPv(DstT* dst, Src0T* fm, Src1T* filter, uint16_t m, uint16_t k, uint16_t n, uint8_t unitFlag,
    bool gemvDisable, bool cmatrixSource, bool cmatrixInitVal, uint64_t bias = 0)
{
    uint32_t dataType = 0;
    if (SupportType<Tuple<DstT, Src0T, Src1T>, Tuple<float, fp4x2_e1m2_t, fp4x2_e1m2_t>>()) {
        dataType = static_cast<uint32_t>(MmadMxDataType::E1M2E1M2);
    } else if (SupportType<Tuple<DstT, Src0T, Src1T>, Tuple<float, fp4x2_e1m2_t, fp4x2_e2m1_t>>()) {
        dataType = static_cast<uint32_t>(MmadMxDataType::E1M2E2M1);
    } else if (SupportType<Tuple<DstT, Src0T, Src1T>, Tuple<float, fp4x2_e2m1_t, fp4x2_e1m2_t>>()) {
        dataType = static_cast<uint32_t>(MmadMxDataType::E2M1E1M2);
    } else if (SupportType<Tuple<DstT, Src0T, Src1T>, Tuple<float, fp4x2_e2m1_t, fp4x2_e2m1_t>>()) {
        dataType = static_cast<uint32_t>(MmadMxDataType::E2M1E2M1);
    } else if (SupportType<Tuple<DstT, Src0T, Src1T>, Tuple<float, fp8_e4m3fn_t, fp8_e4m3fn_t>>()) {
        dataType = static_cast<uint32_t>(MmadMxDataType::E4M3E4M3);
    } else if (SupportType<Tuple<DstT, Src0T, Src1T>, Tuple<float, fp8_e4m3fn_t, fp8_e5m2_t>>()) {
        dataType = static_cast<uint32_t>(MmadMxDataType::E4M3E5M2);
    } else if (SupportType<Tuple<DstT, Src0T, Src1T>, Tuple<float, fp8_e5m2_t, fp8_e4m3fn_t>>()) {
        dataType = static_cast<uint32_t>(MmadMxDataType::E5M2E4M3);
    } else if (SupportType<Tuple<DstT, Src0T, Src1T>, Tuple<float, fp8_e5m2_t, fp8_e5m2_t>>()) {
        dataType = static_cast<uint32_t>(MmadMxDataType::E5M2E5M2);
    } else {
        ASSERT(false && "Unsupported dataType for MmadMX.");
    }

    uint32_t mRound = DivCeil(m, BLOCK_CUBE) * BLOCK_CUBE;
    uint32_t kRound = 0;
    if constexpr (SupportType<Src0T, fp4x2_e1m2_t, fp4x2_e2m1_t>()) {
        kRound = DivCeil(k, ConstantsInternal::ONE_BLK_FP4_NUM) * ConstantsInternal::ONE_BLK_FP4_NUM;
    } else {
        kRound = DivCeil(k, DEFAULT_C0_SIZE) * DEFAULT_C0_SIZE;
    }

    uint32_t nRound = DivCeil(n, BLOCK_CUBE) * BLOCK_CUBE;
    uint32_t dstLen = mRound * nRound * sizeof(DstT);
    uint32_t src0Len = 0;
    uint32_t src1Len = 0;
    if constexpr (SupportType<Src0T, fp4x2_e1m2_t, fp4x2_e2m1_t>()) {
        src0Len = mRound * kRound * sizeof(Src0T) / INT4_TWO;
        src1Len = kRound * nRound * sizeof(Src1T) / INT4_TWO;
    } else {
        src0Len = mRound * kRound * sizeof(Src0T);
        src1Len = kRound * nRound * sizeof(Src1T);
    }

    uint64_t writeMemAddr = 0;
    uint64_t readMem0Addr = 0;
    uint64_t readMem1Addr = 0;

    encoding::MmadMxEncoding encoding(dataType, m, k, n, unitFlag, gemvDisable,
        cmatrixSource, cmatrixInitVal);
    ModelFactory& modelFactory = ModelFactory::Instance();
    modelFactory.SetSubCoreId(0);
    GPRRegPairList gprRegPairList {
        { static_cast<uint64_t>(encoding.xd), writeMemAddr },
        { static_cast<uint64_t>(encoding.xn), readMem0Addr },
        { static_cast<uint64_t>(encoding.xm), readMem1Addr },
        { static_cast<uint64_t>(encoding.xt), encoding.xtValue },
    };

    PVMemScope biasScope = PVMemScope::BT;
    if (cmatrixSource == 0) {
        biasScope = PVMemScope::L0C;
    }
    uint64_t biasAddr = bias;
    if (cmatrixSource == 1U && biasAddr == 0U && modelFactory.biasTensor_ != nullptr) {
        biasAddr = reinterpret_cast<uint64_t>(modelFactory.biasTensor_);
    }
    if (cmatrixInitVal == 0 && biasAddr != 0) {
        modelFactory.SetInput(0, biasScope, reinterpret_cast<void *>(biasAddr), n * sizeof(dataType));
    }

    modelFactory.SetGPRRegisters(gprRegPairList);
    modelFactory.SetInput(writeMemAddr, PVMemScope::L0C, dst, dstLen);
    modelFactory.SetInput(readMem0Addr, PVMemScope::L0A, fm, src0Len);
    modelFactory.SetInput(readMem1Addr, PVMemScope::L0B, filter, src1Len);
    modelFactory.RunWithPipeId(encoding.instrValue, static_cast<uint32_t>(PvPipeType::CUBE));
    modelFactory.GetOutput(writeMemAddr, PVMemScope::L0C, dst, dstLen);
}

/* **************************************************************************************************
 * register load data2dv2 cce instructions                                             *
 * ************************************************************************************************* */
#define REGISTER_LOAD_CBUF2CX_2DV2(TYPE, INSTR_NAME, DST_SCOPE, SRC_SCOPE, DST_POS, SRC_POS)                         \
    void INSTR_NAME(DST_SCOPE TYPE* dst, SRC_SCOPE TYPE* src, uint16_t mStartPosition, uint16_t kStartPosition,      \
        uint8_t mStep, uint8_t kStep, int16_t srcStride, uint16_t dstStride, bool transpose)                         \
    {                                                                                                                \
        ASCENDC_LOG(ASCENDC_LOG_DEBUG,                                                                               \
            "%s((%s %s*)dst, (%s %s*)src, mStartPosition=%hu, kStartPosition=%hu, mStep=%hhu, kStep=%hhu, "          \
            "srcStride=%d, "                                                                                         \
            "dstStride=%hu, transpose=%hhu);",                                                                       \
            __func__, #DST_SCOPE, #TYPE, #SRC_SCOPE, #TYPE, mStartPosition, kStartPosition, mStep, kStep, srcStride, \
            dstStride, static_cast<uint8_t>(transpose));                                                             \
        LoadL1ToDst2DV2Pv(dst, src, Hardware::DST_POS, Hardware::SRC_POS,                                            \
            { mStartPosition, kStartPosition, mStep, kStep, srcStride, dstStride, transpose, 0 });                   \
    }
#define REGISTER_LOAD_GM2L1_2DV2(TYPE, INSTR_NAME, DST_SCOPE, SRC_SCOPE, DST_POS, SRC_POS)                           \
    void INSTR_NAME(DST_SCOPE TYPE* dst, SRC_SCOPE TYPE* src, uint32_t mStartPosition, uint32_t kStartPosition,      \
        uint16_t dstStride, uint16_t mStep, uint16_t kStep, uint8_t sid, uint8_t decompMode, uint8_t l2CacheCtl)     \
    {                                                                                                                \
        ASCENDC_LOG(ASCENDC_LOG_DEBUG,                                                                               \
            "%s((%s %s*)dst, (%s %s*)src, mStartPosition=%u, kStartPosition=%u, dstStride=%hu, mStep=%hu, "          \
            "kStep=%hu, sid=%hhu, decompMode=%hhu, l2CacheCtl=%hhu);",                                               \
            __func__, #DST_SCOPE, #TYPE, #SRC_SCOPE, #TYPE, mStartPosition, kStartPosition, dstStride, mStep, kStep, \
            sid, decompMode, l2CacheCtl);                                                                            \
        LoadOutToDst2DV2Pv(dst, src, Hardware::DST_POS, Hardware::SRC_POS,                                           \
            { mStartPosition, kStartPosition, mStep, kStep, 0, dstStride, 0, sid }, decompMode);                     \
    }

#define REGISTER_LOAD_CBUF2CX_MX_2DV2(INSTR_NAME, SRC_SCOPE, DST_POS, SRC_POS)                               \
    void INSTR_NAME(uint64_t dst, SRC_SCOPE void * src, uint16_t xStartPosition, uint16_t yStartPosition,    \
        uint8_t xStep, uint8_t yStep, uint16_t srcStride, uint16_t dstStride)                                \
    {                                                                                                        \
        ASCENDC_LOG(ASCENDC_LOG_DEBUG,                                                                       \
            "%s(dst=0x%lx, (%s void*)src, xStartPosition=%hu, yStartPosition=%hu, xStep=%hhu, yStep=%hhu, " \
            "srcStride=%hu, dstStride=%hu);",                                                                \
            __func__, dst, #SRC_SCOPE, xStartPosition, yStartPosition, xStep, yStep, srcStride, dstStride);  \
        LoadL1ToDstMx2DV2Pv(dst, src, Hardware::DST_POS, Hardware::SRC_POS,                                  \
            { xStartPosition, yStartPosition, xStep, yStep, srcStride, dstStride});                          \
    }

#define REGISTER_LOAD_CBUF2CX_ALL(INSTR_NAME, DST_SCOPE, SRC_SCOPE, DST_POS, SRC_POS)             \
    REGISTER_LOAD_CBUF2CX_2DV2(uint8_t, INSTR_NAME, DST_SCOPE, SRC_SCOPE, DST_POS, SRC_POS)       \
    REGISTER_LOAD_CBUF2CX_2DV2(int8_t, INSTR_NAME, DST_SCOPE, SRC_SCOPE, DST_POS, SRC_POS)        \
    REGISTER_LOAD_CBUF2CX_2DV2(uint16_t, INSTR_NAME, DST_SCOPE, SRC_SCOPE, DST_POS, SRC_POS)      \
    REGISTER_LOAD_CBUF2CX_2DV2(int16_t, INSTR_NAME, DST_SCOPE, SRC_SCOPE, DST_POS, SRC_POS)       \
    REGISTER_LOAD_CBUF2CX_2DV2(half, INSTR_NAME, DST_SCOPE, SRC_SCOPE, DST_POS, SRC_POS)          \
    REGISTER_LOAD_CBUF2CX_2DV2(uint32_t, INSTR_NAME, DST_SCOPE, SRC_SCOPE, DST_POS, SRC_POS)      \
    REGISTER_LOAD_CBUF2CX_2DV2(int32_t, INSTR_NAME, DST_SCOPE, SRC_SCOPE, DST_POS, SRC_POS)       \
    REGISTER_LOAD_CBUF2CX_2DV2(float, INSTR_NAME, DST_SCOPE, SRC_SCOPE, DST_POS, SRC_POS)         \
    REGISTER_LOAD_CBUF2CX_2DV2(bfloat16_t, INSTR_NAME, DST_SCOPE, SRC_SCOPE, DST_POS, SRC_POS)    \
    REGISTER_LOAD_CBUF2CX_2DV2(fp8_e5m2_t, INSTR_NAME, DST_SCOPE, SRC_SCOPE, DST_POS, SRC_POS) \
    REGISTER_LOAD_CBUF2CX_2DV2(fp8_e4m3fn_t, INSTR_NAME, DST_SCOPE, SRC_SCOPE, DST_POS, SRC_POS) \
    REGISTER_LOAD_CBUF2CX_2DV2(hifloat8_t, INSTR_NAME, DST_SCOPE, SRC_SCOPE, DST_POS, SRC_POS)

#define REGISTER_LOAD_CBUF2CX_S4_ALL(INSTR_NAME, DST_SCOPE, SRC_SCOPE, DST_POS, SRC_POS)          \
    REGISTER_LOAD_CBUF2CX_2DV2(fp4x2_e1m2_t, INSTR_NAME, DST_SCOPE, SRC_SCOPE, DST_POS, SRC_POS) \
    REGISTER_LOAD_CBUF2CX_2DV2(fp4x2_e2m1_t, INSTR_NAME, DST_SCOPE, SRC_SCOPE, DST_POS, SRC_POS)

#define REGISTER_LOAD_GM2L1_ALL(INSTR_NAME, DST_SCOPE, SRC_SCOPE, DST_POS, SRC_POS)             \
    REGISTER_LOAD_GM2L1_2DV2(bfloat16_t, INSTR_NAME, DST_SCOPE, SRC_SCOPE, DST_POS, SRC_POS)    \
    REGISTER_LOAD_GM2L1_2DV2(half, INSTR_NAME, DST_SCOPE, SRC_SCOPE, DST_POS, SRC_POS)          \
    REGISTER_LOAD_GM2L1_2DV2(float, INSTR_NAME, DST_SCOPE, SRC_SCOPE, DST_POS, SRC_POS)         \
    REGISTER_LOAD_GM2L1_2DV2(uint8_t, INSTR_NAME, DST_SCOPE, SRC_SCOPE, DST_POS, SRC_POS)       \
    REGISTER_LOAD_GM2L1_2DV2(int8_t, INSTR_NAME, DST_SCOPE, SRC_SCOPE, DST_POS, SRC_POS)        \
    REGISTER_LOAD_GM2L1_2DV2(fp8_e5m2_t, INSTR_NAME, DST_SCOPE, SRC_SCOPE, DST_POS, SRC_POS) \
    REGISTER_LOAD_GM2L1_2DV2(fp8_e4m3fn_t, INSTR_NAME, DST_SCOPE, SRC_SCOPE, DST_POS, SRC_POS) \
    REGISTER_LOAD_GM2L1_2DV2(hifloat8_t, INSTR_NAME, DST_SCOPE, SRC_SCOPE, DST_POS, SRC_POS)

REGISTER_LOAD_GM2L1_ALL(load_gm_to_cbuf_2dv2, __cbuf__, __gm__, L1, GM);
REGISTER_LOAD_CBUF2CX_S4_ALL(load_cbuf_to_ca_s4, __ca__, __cbuf__, L0A, L1);
REGISTER_LOAD_CBUF2CX_S4_ALL(load_cbuf_to_cb_s4, __cb__, __cbuf__, L0B, L1);
REGISTER_LOAD_CBUF2CX_MX_2DV2(load_cbuf_to_ca_mx, __cbuf__, L0A, L1);
REGISTER_LOAD_CBUF2CX_MX_2DV2(load_cbuf_to_cb_mx, __cbuf__, L0B, L1);
REGISTER_LOAD_CBUF2CX_ALL(load_cbuf_to_ca, __ca__, __cbuf__, L0A, L1);
REGISTER_LOAD_CBUF2CX_ALL(load_cbuf_to_cb, __cb__, __cbuf__, L0B, L1);

#elif defined (__NPU_ARCH__) && __NPU_ARCH__ == 3102
// load2dv2 param size
const int32_t MAX_U16_START_POS = 65535;
const int32_t MAX_STEP = 255;
const int32_t MAX_S16_SRC_STRIDE = 32767;
const int32_t MIN_S16_SRC_STRIDE = -32768;
const int32_t MAX_S32_SRC_STRIDE = 2147483647;
const int32_t MIN_S32_SRC_STRIDE = -2147483648;
const uint32_t MAX_U32_START_POS = 4294967295;

void CheckLoad2DV2ParamL1ToDst(const LoadData2DParamsV2& intriParams)
{
    (void)intriParams;
    // u16
    ASSERT(MAX_U16_START_POS >= intriParams.mStartPosition);
    ASSERT(MAX_U16_START_POS >= intriParams.kStartPosition);
    // u8
    ASSERT(MAX_STEP >= intriParams.mStep);
    ASSERT(MAX_STEP >= intriParams.kStep);
    // s16
    ASSERT(MAX_S16_SRC_STRIDE >= intriParams.srcStride);
    ASSERT(intriParams.srcStride >= MIN_S16_SRC_STRIDE);
    // u16
    ASSERT(MAX_16BITS_STRIDE >= intriParams.dstStride);
    ASSERT(intriParams.dstStride >= 0);
}

void CheckLoad2DV2ParamOutToDst(const LoadData2DParamsV2& intriParams)
{
    (void)intriParams;
    // u32
    ASSERT(MAX_U32_START_POS >= intriParams.mStartPosition);
    ASSERT(MAX_U32_START_POS >= intriParams.kStartPosition);
    // u8
    ASSERT(MAX_STEP >= intriParams.mStep);
    ASSERT(MAX_STEP >= intriParams.kStep);
    // s32
    ASSERT(MAX_S32_SRC_STRIDE >= intriParams.srcStride);
    ASSERT(intriParams.srcStride >= MIN_S32_SRC_STRIDE);
    // u8
    ASSERT(MAX_16BITS_STRIDE >= intriParams.dstStride);
    ASSERT(intriParams.dstStride >= 0);
    ASSERT(MAX_LOAD2D_SID >= intriParams.sid);
    ASSERT(intriParams.sid >= MIN_LOAD2D_SID);
}

template <typename T>
void LoadOutToDst2DV2Pv(T *dst, T *src, Hardware dstPos, Hardware srcPos, const LoadData2DParamsV2 &loadDataParams)
{
    const PVMemScope srcScope = GetPvMemType(srcPos);
    const PVMemScope dstScope = GetPvMemType(dstPos);
    uint32_t srcLen =
        (loadDataParams.kStartPosition + loadDataParams.kStep) * std::abs(loadDataParams.srcStride) * BYTE_PER_FRACTAL;
    uint32_t dstLen = (loadDataParams.mStep * loadDataParams.kStep) * BYTE_PER_FRACTAL;
    uint64_t writeMemAddr = 0;
    uint64_t readMemAddr = 0;
 
    uint32_t dstID = 0;
    if (dstScope == PVMemScope::L0A) {
        dstID = 0; // dst is L0A
    } else if (dstScope == PVMemScope::L0B) {
        dstID = 1; // dst is L0B
    } else if (dstScope == PVMemScope::L1) {
        dstID = HALF_FACTOR; // dst is L1
    } else {
        ASSERT(false && "dst scope only support l0a/l0b/l1.");
    }
    if (srcScope != PVMemScope::OUT) {
        ASSERT(false && "src scope only support out");
    }
    encoding::LoadOutToDst2DV2Encoding encoding(dstID, loadDataParams);
    GPRRegPairList gprRegPairList{
        { static_cast<uint64_t>(encoding.xd), readMemAddr },
        { static_cast<uint64_t>(encoding.xn), writeMemAddr },
        { static_cast<uint64_t>(encoding.xm), encoding.xmValue },
        { static_cast<uint64_t>(encoding.xt), encoding.xtValue },
    };

    ModelFactory &modelFactory = ModelFactory::Instance();
    modelFactory.SetSubCoreId(0);
    modelFactory.SetGPRRegisters(gprRegPairList);
    modelFactory.SetInput(writeMemAddr, srcScope, src, srcLen);
    modelFactory.SetInput(readMemAddr, dstScope, dst, dstLen);
    modelFactory.Run(encoding.instrValue);
    modelFactory.GetOutput(readMemAddr, dstScope, dst, dstLen);
}

const uint32_t MULTIPLES_FOUR = 4;
const uint32_t MULTIPLES_TWO = 2;

template <typename T>
void LoadL1ToDst2DV2Pv(T *dst, T *src, Hardware dstPos, Hardware srcPos, const LoadData2DParamsV2 &loadDataParams)
{
    const PVMemScope srcScope = GetPvMemType(srcPos);
    const PVMemScope dstScope = GetPvMemType(dstPos);
    uint32_t dataType;
    if constexpr (SupportType<T, half, uint16_t, int16_t, bfloat16_t>()) {
        dataType = static_cast<uint8_t>(DataType::F16);
    } else if (SupportType<T, uint8_t, int8_t>()) {
        dataType = static_cast<uint8_t>(DataType::B8);
    } else if (SupportType<T, int4b_t>()) {
        dataType = static_cast<uint8_t>(DataType::B4);
    } else {
        ASSERT(false && "Unsupported dataType for Load2D.");
    }
 
    uint32_t srcLen =
        (loadDataParams.kStartPosition + loadDataParams.kStep) * std::abs(loadDataParams.srcStride) * BYTE_PER_FRACTAL;
    uint32_t dstLen = (loadDataParams.mStep * loadDataParams.kStep) * BYTE_PER_FRACTAL;
    uint64_t writeMemAddr = 0;
    uint64_t readMemAddr = 0;
 
    uint32_t dstID = 0;
    if (dstScope == PVMemScope::L0A) {
        dstID = 0; // dst is L0A
    } else if (dstScope == PVMemScope::L0B) {
        dstID = 1; // dst is L0B
    } else {
        ASSERT(false && "dst scope only support l0a/l0b/l1.");
    }

    if (srcScope != PVMemScope::L1) {
        ASSERT(false && "src scope only support l1");
    }

    if (loadDataParams.ifTranspose && loadDataParams.mStep % MULTIPLES_TWO != 0 &&
        dataType == static_cast<uint8_t>(DataType::B8)) {
        ASSERT(false && "mstep should be multiples of 2 when data type is s8.");
    }

    encoding::LoadL1ToDst2DV2Encoding encoding(dstID, dataType, loadDataParams);
    GPRRegPairList gprRegPairList{
        { static_cast<uint64_t>(encoding.xd), readMemAddr },
        { static_cast<uint64_t>(encoding.xn), writeMemAddr },
        { static_cast<uint64_t>(encoding.xm), encoding.xmValue },
        { static_cast<uint64_t>(encoding.xt), encoding.xtValue },
    };
    ModelFactory &modelFactory = ModelFactory::Instance();
    modelFactory.SetSubCoreId(0);
    modelFactory.SetGPRRegisters(gprRegPairList);
    modelFactory.SetInput(writeMemAddr, srcScope, src, srcLen);
    modelFactory.SetInput(readMemAddr, dstScope, dst, dstLen);
    modelFactory.Run(encoding.instrValue);
    modelFactory.GetOutput(readMemAddr, dstScope, dst, dstLen);
}
 
/* **************************************************************************************************
 * register load data2dv2 cce instructions                                             *
 * ************************************************************************************************* */
#define REGISTER_LOAD_CBUF2CX_2DV2(TYPE, INSTR_NAME, DST_SCOPE, SRC_SCOPE, DST_POS, SRC_POS)                         \
    void INSTR_NAME(DST_SCOPE TYPE *dst, SRC_SCOPE TYPE *src, uint16_t mStartPosition, uint16_t kStartPosition,      \
        uint8_t mStep, uint8_t kStep, int16_t srcStride, uint16_t dstStride, bool transpose)                        \
    {                                                                                                                \
        ASCENDC_LOG(ASCENDC_LOG_DEBUG,                                                                               \
            "%s((%s %s*)dst, (%s %s*)src, mStartPosition=%hu, kStartPosition=%hu, mStep=%hhu, kStep=%hhu, "          \
            "srcStride=%d,dstStride=%hu, transpose=%hhu);",                                                         \
            __func__, #DST_SCOPE, #TYPE, #SRC_SCOPE, #TYPE, mStartPosition, kStartPosition, mStep, kStep, srcStride, \
            dstStride, static_cast<uint8_t>(transpose));                                                             \
        LoadL1ToDst2DV2Pv(dst, src, Hardware::DST_POS, Hardware::SRC_POS,                                            \
            { mStartPosition, kStartPosition, mStep, kStep, srcStride, dstStride, transpose, 0 });                   \
    }

#define REGISTER_LOAD_GM2CXX_2DV2(TYPE, INSTR_NAME, DST_SCOPE, SRC_SCOPE, DST_POS, SRC_POS)                          \
    void INSTR_NAME(DST_SCOPE TYPE *dst, SRC_SCOPE TYPE *src, uint32_t mStartPosition, uint32_t kStartPosition,      \
        int32_t srcStride, uint8_t dstStride, uint8_t mStep, uint8_t kStep, uint8_t sid)                             \
    {                                                                                                                \
        ASCENDC_LOG(ASCENDC_LOG_DEBUG,                                                                               \
            "%s((%s %s*)dst, (%s %s*)src, mStartPosition=%u, kStartPosition=%u, srcStride=%d, "                    \
            "dstStride=%hhu, mStep=%hhu, kStep=%hhu, sid=%hhu); ",                                                   \
            __func__, #DST_SCOPE, #TYPE, #SRC_SCOPE, #TYPE, mStartPosition, kStartPosition, srcStride, dstStride,    \
            mStep, kStep, sid);                                                                                      \
        LoadOutToDst2DV2Pv(dst, src, Hardware::DST_POS, Hardware::SRC_POS,                                           \
            { mStartPosition, kStartPosition, mStep, kStep, srcStride, dstStride, 0, sid });                         \
    }

#define REGISTER_LOAD_CBUF2CX_ALL(INSTR_NAME, DST_SCOPE, SRC_SCOPE, DST_POS, SRC_POS)             \
    REGISTER_LOAD_CBUF2CX_2DV2(uint8_t, INSTR_NAME, DST_SCOPE, SRC_SCOPE, DST_POS, SRC_POS)       \
    REGISTER_LOAD_CBUF2CX_2DV2(int8_t, INSTR_NAME, DST_SCOPE, SRC_SCOPE, DST_POS, SRC_POS)        \
    REGISTER_LOAD_CBUF2CX_2DV2(uint16_t, INSTR_NAME, DST_SCOPE, SRC_SCOPE, DST_POS, SRC_POS)      \
    REGISTER_LOAD_CBUF2CX_2DV2(int16_t, INSTR_NAME, DST_SCOPE, SRC_SCOPE, DST_POS, SRC_POS)       \
    REGISTER_LOAD_CBUF2CX_2DV2(half, INSTR_NAME, DST_SCOPE, SRC_SCOPE, DST_POS, SRC_POS)
 
#define REGISTER_LOAD_GM2CXX_ALL(INSTR_NAME, DST_SCOPE, SRC_SCOPE, DST_POS, SRC_POS)             \
    REGISTER_LOAD_GM2CXX_2DV2(uint8_t, INSTR_NAME, DST_SCOPE, SRC_SCOPE, DST_POS, SRC_POS)       \
    REGISTER_LOAD_GM2CXX_2DV2(int8_t, INSTR_NAME, DST_SCOPE, SRC_SCOPE, DST_POS, SRC_POS)        \
    REGISTER_LOAD_GM2CXX_2DV2(uint16_t, INSTR_NAME, DST_SCOPE, SRC_SCOPE, DST_POS, SRC_POS)      \
    REGISTER_LOAD_GM2CXX_2DV2(int16_t, INSTR_NAME, DST_SCOPE, SRC_SCOPE, DST_POS, SRC_POS)       \
    REGISTER_LOAD_GM2CXX_2DV2(uint32_t, INSTR_NAME, DST_SCOPE, SRC_SCOPE, DST_POS, SRC_POS)      \
    REGISTER_LOAD_GM2CXX_2DV2(int32_t, INSTR_NAME, DST_SCOPE, SRC_SCOPE, DST_POS, SRC_POS)       \
    REGISTER_LOAD_GM2CXX_2DV2(half, INSTR_NAME, DST_SCOPE, SRC_SCOPE, DST_POS, SRC_POS)          \
    REGISTER_LOAD_GM2CXX_2DV2(float, INSTR_NAME, DST_SCOPE, SRC_SCOPE, DST_POS, SRC_POS)

REGISTER_LOAD_CBUF2CX_ALL(load_cbuf_to_ca, __ca__, __cbuf__, L0A, L1);
REGISTER_LOAD_CBUF2CX_ALL(load_cbuf_to_cb, __cb__, __cbuf__, L0B, L1);
REGISTER_LOAD_GM2CXX_ALL(load_gm_to_ca_2dv2, __ca__, __gm__, L0A, GM);
REGISTER_LOAD_GM2CXX_ALL(load_gm_to_cb_2dv2, __cb__, __gm__, L0B, GM);
REGISTER_LOAD_GM2CXX_ALL(load_gm_to_cbuf_2dv2, __cbuf__, __gm__, L1, GM);

void load_cbuf_to_ca_s4(__ca__ void *dst, __cbuf__ void *src, uint16_t mStartPosition, uint16_t kStartPosition,
    uint8_t mStep, uint8_t kStep, int16_t srcStride, uint16_t dstStride, bool transpose)
{
    ASCENDC_LOG(ASCENDC_LOG_DEBUG,
        "%s(mStartPosition=%hu, kStartPosition=%hu, mStep=%hhu, kStep=%hhu, srcStride=%d,dstStride=%hu, "
        "transpose=%hhu);",
        __func__,
        mStartPosition,
        kStartPosition,
        mStep,
        kStep,
        srcStride,
        dstStride,
        static_cast<uint8_t>(transpose));
    LoadL1ToDst2DV2Pv<int4b_t>((int4b_t *)dst,
        (int4b_t *)src,
        Hardware::L0A,
        Hardware::L1,
        {mStartPosition, kStartPosition, mStep, kStep, srcStride, dstStride, transpose, 0});
}

void load_cbuf_to_cb_s4(__cb__ void *dst, __cbuf__ void *src, uint16_t mStartPosition, uint16_t kStartPosition,
    uint8_t mStep, uint8_t kStep, int16_t srcStride, uint16_t dstStride, bool transpose)
{
    ASCENDC_LOG(ASCENDC_LOG_DEBUG,
        "%s(mStartPosition=%hu, kStartPosition=%hu, mStep=%hhu, kStep=%hhu, srcStride=%d,dstStride=%hu, "
        "transpose=%hhu);",
        __func__,
        mStartPosition,
        kStartPosition,
        mStep,
        kStep,
        srcStride,
        dstStride,
        static_cast<uint8_t>(transpose));
    LoadL1ToDst2DV2Pv<int4b_t>((int4b_t *)dst,
        (int4b_t *)src,
        Hardware::L0B,
        Hardware::L1,
        {mStartPosition, kStartPosition, mStep, kStep, srcStride, dstStride, transpose, 0});
}

void load_gm_to_ca_2dv2_s4(__ca__ void *dst, __gm__ void *src, uint32_t mStartPosition, uint32_t kStartPosition,
    int32_t srcStride, uint8_t dstStride, uint8_t mStep, uint8_t kStep, uint8_t sid)
{
    ASCENDC_LOG(ASCENDC_LOG_DEBUG,
        "%s(mStartPosition=%u, kStartPosition=%u, srcStride=%d, dstStride=%hhu, mStep=%hhu, kStep=%hhu, sid=%hhu);",
        __func__,
        mStartPosition,
        kStartPosition,
        srcStride,
        dstStride,
        mStep,
        kStep,
        sid);
    LoadOutToDst2DV2Pv<int4b_t>((int4b_t*)dst,
        (int4b_t*)src,
        Hardware::L0A,
        Hardware::GM,
        {mStartPosition, kStartPosition, mStep, kStep, srcStride, dstStride, 0, sid});
}

void load_gm_to_cb_2dv2_s4(__cb__ void *dst, __gm__ void *src, uint32_t mStartPosition, uint32_t kStartPosition,
    int32_t srcStride, uint8_t dstStride, uint8_t mStep, uint8_t kStep, uint8_t sid)
{
    ASCENDC_LOG(ASCENDC_LOG_DEBUG,
        "%s(mStartPosition=%u, kStartPosition=%u, srcStride=%d, dstStride=%hhu, mStep=%hhu, kStep=%hhu, sid=%hhu);",
        __func__, mStartPosition, kStartPosition, srcStride, dstStride, mStep, kStep, sid);
    LoadOutToDst2DV2Pv<int4b_t>((int4b_t*)dst, (int4b_t*)src, Hardware::L0B, Hardware::GM,
        {mStartPosition, kStartPosition, mStep, kStep, srcStride, dstStride, 0, sid});
}

void load_gm_to_cbuf_2dv2_s4(__cbuf__ void *dst, __gm__ void *src, uint32_t mStartPosition, uint32_t kStartPosition,
    int32_t srcStride, uint8_t dstStride, uint8_t mStep, uint8_t kStep, uint8_t sid)
{
    ASCENDC_LOG(ASCENDC_LOG_DEBUG,
        "%s(mStartPosition=%u, kStartPosition=%u, srcStride=%d, dstStride=%hhu, mStep=%hhu, kStep=%hhu, sid=%hhu);",
        __func__,
        mStartPosition,
        kStartPosition,
        srcStride,
        dstStride,
        mStep,
        kStep,
        sid);
    LoadOutToDst2DV2Pv<int4b_t>((int4b_t*)dst,
        (int4b_t*)src,
        Hardware::L1,
        Hardware::GM,
        {mStartPosition, kStartPosition, mStep, kStep, srcStride, dstStride, 0, sid});
}

#else
/* **************************************** load2dv2 ****************************************** */
#define REGISTER_LOAD_CBUF2CX_WITH_DST_STRIDE(TYPE, INSTR_NAME, DST_SCOPE, SRC_SCOPE, DST_POS, SRC_POS)             \
    void INSTR_NAME(DST_SCOPE TYPE* dst, SRC_SCOPE TYPE* src, uint16_t baseIdx, uint8_t repeat, uint16_t srcStride, \
        uint16_t dstStride, bool transpose, addr_cal_mode_t addrCalMode)                                            \
    {                                                                                                               \
        ASCENDC_LOG(ASCENDC_LOG_DEBUG,                                                                              \
            "%s((%s %s*)dst, (%s %s*)src, baseIdx=%hu, repeat=%hhu, srcStride=%hu, dstStride=%hu, "                 \
            "transpose=%hhu, addr_cal_mode_t=%hhu);",                                                               \
            __func__, #DST_SCOPE, #TYPE, #SRC_SCOPE, #TYPE, baseIdx, repeat, srcStride, dstStride,                  \
            static_cast<uint8_t>(transpose), static_cast<uint8_t>(addrCalMode));                                    \
        Load2DPv(dst, src, Hardware::DST_POS, Hardware::SRC_POS,                                                    \
            { baseIdx, repeat, srcStride, 0, dstStride, transpose, static_cast<uint8_t>(addrCalMode) });            \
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


REGISTER_LOAD_CBUF2CX_ALL(load_cbuf_to_ca, __ca__, __cbuf__, L0A, L1);
REGISTER_LOAD_CBUF2CX_ALL(load_cbuf_to_cb, __cb__, __cbuf__, L0B, L1);

REGISTER_LOAD_GM2CXX_ALL(load_gm_to_ca, __ca__, __gm__, L0A, GM);
REGISTER_LOAD_GM2CXX_ALL(load_gm_to_cb, __cb__, __gm__, L0B, GM);
REGISTER_LOAD_GM2CXX_ALL(load_gm_to_cbuf, __cbuf__, __gm__, L1, GM);
#endif

/* **************************************************************************************************
 * register load3dv2 cce instructions                                             *
 * ************************************************************************************************* */
#define REGISTER_IMG2COLV2_CBUF2CA(TYPE)                                                                              \
    void img2colv2_cbuf_to_ca(__ca__ TYPE* dst, __cbuf__ TYPE* src, uint16_t kExtension, uint16_t mExtension,         \
        uint16_t kStartPt, uint16_t mStartPt, uint8_t strideW, uint8_t strideH, uint8_t Wk, uint8_t Hk,               \
        uint8_t dilationFilterW, uint8_t dilationFilterH, bool filterSizeW, bool filterSizeH, bool transpose,         \
        bool fMatrixCtrl, uint16_t sizeChannel)                                                                       \
    {                                                                                                                 \
        ASCENDC_LOG(ASCENDC_LOG_DEBUG,                                                                                \
            "%s((__ca__ %s*)dst, (__cbuf__ %s*)src, kExtension=%hu, mExtension=%hu, kStartPt=%hu, "                   \
            "mStartPt=%hu, strideW=%hhu, strideH=%hhu, Wk=%hhu, Hk=%hhu, dilationFilterW=%hhu, dilationFilterH=%hhu, " \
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

void img2colv2_cbuf_to_ca_s4(__ca__ void *dst, __cbuf__ void *src, uint16_t kExtension, uint16_t mExtension,
    uint16_t kStartPt, uint16_t mStartPt, uint8_t strideW, uint8_t strideH, uint8_t Wk, uint8_t Hk,
    uint8_t dilationFilterW, uint8_t dilationFilterH, bool filterSizeW, bool filterSizeH, bool transpose,
    bool fMatrixCtrl, uint16_t sizeChannel)
{
    ASCENDC_LOG(ASCENDC_LOG_DEBUG,
        "%s((__ca__ void*)dst, (__cbuf__ void*)src, kExtension=%hu, mExtension=%hu, kStartPt=%hu, "
        "mStartPt=%hu, strideW=%hhu, strideH=%hhu, Wk=%hhu, Hk=%hhu, dilationFilterW=%hhu, dilationFilterH=%hhu, "
        "filterSizeW=%hhu, filterSizeH=%hhu, transpose=%hhu, fMatrixCtrl=%hhu, sizeChannel=%hu);",
        __func__, kExtension, mExtension, kStartPt, mStartPt, strideW, strideH, Wk, Hk, dilationFilterW,
        dilationFilterH, filterSizeW, filterSizeH, static_cast<uint8_t>(transpose), fMatrixCtrl, sizeChannel);
    uint8_t padList[PAD_SIZE]{ 0, 0, 0, 0 };
    Load3DV2Pv<int4b_t>((int4b_t*)dst, (int4b_t*)src, Hardware::L0A, Hardware::L1,
        { padList,   1,       1,       sizeChannel, kExtension,  mExtension,      kStartPt,
        mStartPt,  strideW, strideH, Wk,          Hk,          dilationFilterW, dilationFilterH,
        transpose, 0,       0,       filterSizeW, filterSizeH, fMatrixCtrl });
}

#if defined (__NPU_ARCH__) && __NPU_ARCH__ == 3102
REGISTER_IMG2COLV2_CBUF2CA(uint8_t);
REGISTER_IMG2COLV2_CBUF2CA(int8_t);
REGISTER_IMG2COLV2_CBUF2CA(int16_t);
REGISTER_IMG2COLV2_CBUF2CA(uint16_t);
REGISTER_IMG2COLV2_CBUF2CA(half);
#else
REGISTER_IMG2COLV2_CBUF2CA(bfloat16_t);
REGISTER_IMG2COLV2_CBUF2CA(half);
REGISTER_IMG2COLV2_CBUF2CA(float);
REGISTER_IMG2COLV2_CBUF2CA(uint32_t);
REGISTER_IMG2COLV2_CBUF2CA(int32_t);
REGISTER_IMG2COLV2_CBUF2CA(uint8_t);
REGISTER_IMG2COLV2_CBUF2CA(int8_t);
#if defined (__NPU_ARCH__) && ((__NPU_ARCH__ == 3101) || (__NPU_ARCH__ == 5102))
REGISTER_IMG2COLV2_CBUF2CA(int16_t);
REGISTER_IMG2COLV2_CBUF2CA(uint16_t);
REGISTER_IMG2COLV2_CBUF2CA(fp8_e4m3fn_t);
REGISTER_IMG2COLV2_CBUF2CA(fp8_e5m2_t);
REGISTER_IMG2COLV2_CBUF2CA(hifloat8_t);
#endif
#endif

#define REGISTER_IMG2COLV2_CBUF2CB(TYPE)                                                                              \
    void img2colv2_cbuf_to_cb(__cb__ TYPE* dst, __cbuf__ TYPE* src, uint16_t kExtension, uint16_t mExtension,         \
        uint16_t kStartPt, uint16_t mStartPt, uint8_t strideW, uint8_t strideH, uint8_t Wk, uint8_t Hk,               \
        uint8_t dilationFilterW, uint8_t dilationFilterH, bool filterSizeW, bool filterSizeH, bool transpose,         \
        bool fMatrixCtrl, uint16_t sizeChannel)                                                                       \
    {                                                                                                                 \
        ASCENDC_LOG(ASCENDC_LOG_DEBUG,                                                                                \
            "%s((__cb__ %s*)dst, (__cbuf__ %s*)src, kExtension=%hu, mExtension=%hu, kStartPt=%hu, "                   \
            "mStartPt=%hu, strideW=%hhu, strideH=%hhu, Wk=%hhu, Hk=%hhu, dilationFilterW=%hhu, dilationFilterH=%hhu, " \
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

#if defined (__NPU_ARCH__) && __NPU_ARCH__ == 3102
REGISTER_IMG2COLV2_CBUF2CB(int16_t);
REGISTER_IMG2COLV2_CBUF2CB(uint16_t);
REGISTER_IMG2COLV2_CBUF2CB(half);
#else
REGISTER_IMG2COLV2_CBUF2CB(bfloat16_t);
REGISTER_IMG2COLV2_CBUF2CB(half);
REGISTER_IMG2COLV2_CBUF2CB(float);
REGISTER_IMG2COLV2_CBUF2CB(uint32_t);
REGISTER_IMG2COLV2_CBUF2CB(int32_t);
REGISTER_IMG2COLV2_CBUF2CB(int8_t);

#if defined (__NPU_ARCH__) && ((__NPU_ARCH__ == 3101) || (__NPU_ARCH__ == 5102))
REGISTER_IMG2COLV2_CBUF2CB(uint8_t);
REGISTER_IMG2COLV2_CBUF2CB(int16_t);
REGISTER_IMG2COLV2_CBUF2CB(uint16_t);
REGISTER_IMG2COLV2_CBUF2CB(fp8_e4m3fn_t);
REGISTER_IMG2COLV2_CBUF2CB(fp8_e5m2_t);
REGISTER_IMG2COLV2_CBUF2CB(hifloat8_t);
#endif
#endif

/* **************************************************************************************************
 * register mmad cce instructions                                             *
 * ************************************************************************************************* */
#define REGISTER_MAD(DST_TYPE, SRC0_TYPE, SRC1_TYPE)                                                           \
    void mad(__cc__ DST_TYPE* c, __ca__ SRC0_TYPE* a, __cb__ SRC1_TYPE* b, uint16_t m, uint16_t k, uint16_t n, \
        bool init_val_controlC)                                                                                \
    {                                                                                                          \
        ASCENDC_LOG(ASCENDC_LOG_DEBUG,                                                                         \
            "%s((__cc__ %s*)c, (__ca__ %s*)a, (__cb__ %s*)b=, m=%hu, "                                         \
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

/* **************************************************************************************************
 * register mmads4 cce instructions                                             *
 * ************************************************************************************************* */
void MmadS4Pv(int32_t *dst, void *fm, void *filter, uint16_t m, uint16_t k, uint16_t n, uint8_t unitFlag,
    bool gemvCtrl, bool cmatrixSource, bool cmatrixInitVal)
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
        unitFlag, gemvCtrl, cmatrixSource, cmatrixInitVal, false, false, 0);
}

// gemvCtrl in M310 while kDirectionAlign in M300
void mad_s4(__cc__ int32_t *c, __ca__ void *a, __cb__ void *b, uint16_t m, uint16_t k, uint16_t n, uint8_t unitFlag,
    bool gemvCtrl, bool cmatrixSource, bool cmatrixInitVal)
{
    ASCENDC_LOG(ASCENDC_LOG_DEBUG,
        "%s((__cc__ int32_t*)c, (__ca__ void*)a, (__cb__ void*)b, m=%hu, "
        "k=%hu, n=%hu, unitFlag=%hhu, gemvCtrl/kDirectionAlign=%hhu, cmatrixSource=%hhu, cmatrixInitVal=%hhu);",
        __func__, m, k, n, unitFlag, static_cast<uint8_t>(gemvCtrl), static_cast<uint8_t>(cmatrixSource),
        static_cast<uint8_t>(cmatrixInitVal));
    MmadS4Pv(c, a, b, m, k, n, unitFlag, gemvCtrl, cmatrixSource, cmatrixInitVal);
}

#if defined (__NPU_ARCH__) && ((__NPU_ARCH__ == 3101) || (__NPU_ARCH__ == 5102))

#if (defined(__NPU_ARCH__) && (__NPU_ARCH__ == 5102))
#define REGISTER_MAD_BIAS(DST_TYPE, SRC0_TYPE, SRC1_TYPE)                                                                   \
    void mad(__cc__ DST_TYPE* c, __ca__ SRC0_TYPE* a, __cb__ SRC1_TYPE* b, uint16_t m, uint16_t k, uint16_t n,              \
        uint8_t fix_shift_val, uint8_t unitFlag, bool gemvCtrl, bool cmatrixSource, bool cmatrixInitVal)                    \
    {                                                                                                                       \
        ASCENDC_LOG(ASCENDC_LOG_DEBUG,                                                                                      \
            "%s((__cc__ %s*)c, (__ca__ %s*)a, (__cb__ %s*)b, m=%hu, "                                                       \
            "k=%hu, n=%hu, fix_shift_val=%hhu, unitFlag=%hhu, "                                                             \
            "gemvCtrl=%hhu, cmatrixSource=%hhu, cmatrixInitVal=%hhu);",                                                     \
            __func__, #DST_TYPE, #SRC0_TYPE, #SRC1_TYPE, m, k, n, fix_shift_val, unitFlag,                                  \
            static_cast<uint8_t>(gemvCtrl), static_cast<uint8_t>(cmatrixSource), static_cast<uint8_t>(cmatrixInitVal));     \
        MmadPv(c, a, b, m, k, n, fix_shift_val, unitFlag, gemvCtrl, cmatrixSource, cmatrixInitVal);                         \
    }

REGISTER_MAD_BIAS(int32_t, int8_t, int8_t);   // m510 mad -> s8
REGISTER_MAD_BIAS(int32_t, int16_t, int8_t);   // m510 mad -> s16s8
REGISTER_MAD_BIAS(int32_t, int16_t, int16_t);   // m510 mad -> s16s16
#else
#define REGISTER_MAD_BIAS(DST_TYPE, SRC0_TYPE, SRC1_TYPE)                                                          \
    void mad(__cc__ DST_TYPE* c, __ca__ SRC0_TYPE* a, __cb__ SRC1_TYPE* b, uint16_t m, uint16_t k, uint16_t n,     \
        uint8_t unitFlag, bool gemvCtrl, bool cmatrixSource, bool cmatrixInitVal)                                  \
    {                                                                                                              \
        ASCENDC_LOG(ASCENDC_LOG_DEBUG,                                                                             \
            "%s((__cc__ %s*)c, (__ca__ %s*)a, (__cb__ %s*)b, m=%hu, "                                              \
            "k=%hu, n=%hu, unitFlag=%hhu, gemvCtrl=%hhu, cmatrixSource=%hhu, cmatrixInitVal=%hhu);",               \
            __func__, #DST_TYPE, #SRC0_TYPE, #SRC1_TYPE, m, k, n, unitFlag, static_cast<uint8_t>(gemvCtrl),        \
            static_cast<uint8_t>(cmatrixSource), static_cast<uint8_t>(cmatrixInitVal));                            \
        MmadPv(c, a, b, m, k, n, unitFlag, gemvCtrl, cmatrixSource, cmatrixInitVal);                               \
    }
REGISTER_MAD_BIAS(int32_t, int8_t, int8_t);
REGISTER_MAD_BIAS(float, half, half);
REGISTER_MAD_BIAS(float, float, float);
REGISTER_MAD_BIAS(float, bfloat16_t, bfloat16_t);
REGISTER_MAD_BIAS(float, fp8_e5m2_t, fp8_e5m2_t);
REGISTER_MAD_BIAS(float, fp8_e4m3fn_t, fp8_e4m3fn_t);
REGISTER_MAD_BIAS(float, fp8_e5m2_t, fp8_e4m3fn_t);
REGISTER_MAD_BIAS(float, fp8_e4m3fn_t, fp8_e5m2_t);
REGISTER_MAD_BIAS(float, hifloat8_t, hifloat8_t);
#endif

#if (defined(__NPU_ARCH__) && (__NPU_ARCH__ == 5102))
void mad_s4(__cc__ int32_t *c, __ca__ void *a, __cb__ void *b, uint16_t m, uint16_t k, uint16_t n, 
    uint8_t fix_shift_val, uint8_t unitFlag, bool gemvCtrl, bool cmatrixSource, bool cmatrixInitVal)
{
    ASCENDC_LOG(ASCENDC_LOG_DEBUG,
        "%s((__cc__ int32_t*)c, (__ca__ void*)a, (__cb__ void*)b, m=%hu, "
        "k=%hu, n=%hu, fix_shift_val=%hhu, unitFlag=%hhu, gemvCtrl=%hhu, cmatrixSource=%hhu, cmatrixInitVal=%hhu);",
        __func__, m, k, n, fix_shift_val, unitFlag, static_cast<uint8_t>(gemvCtrl),
        static_cast<uint8_t>(cmatrixSource), static_cast<uint8_t>(cmatrixInitVal));
    MmadPv(c, (__ca__ int4b_t*)a, (__cb__ int4b_t*)b, m, k, n, fix_shift_val, unitFlag, gemvCtrl, cmatrixSource, cmatrixInitVal);
}

// m510 mad_s8s4
void mad_s8s4(__cc__ int32_t* c, __ca__ int8_t* a, __cb__ void* b, uint16_t m, uint16_t k, uint16_t n, 
    uint8_t fix_shift_val, uint8_t unitFlag, bool gemvCtrl, bool cmatrixSource, bool cmatrixInitVal)
{
    ASCENDC_LOG(ASCENDC_LOG_DEBUG,
        "%s((__cc__ int32_t*)c, (__ca__ int8_t*)a, (__cb__ int4b_t*)b, m=%hu, k=%hu, n=%hu, "
        "fix_shift_val=%hhu, unitFlag=%hhu, gemvCtrl=%hhu, cmatrixSource=%hhu, cmatrixInitVal=%hhu);",
        __func__, m, k, n, fix_shift_val, unitFlag, static_cast<uint8_t>(gemvCtrl),
        static_cast<uint8_t>(cmatrixSource), static_cast<uint8_t>(cmatrixInitVal));
    MmadPv(c, a, (__cb__ int4b_t*)b, m, k, n, fix_shift_val, unitFlag, gemvCtrl,
        cmatrixSource, cmatrixInitVal);
}
#endif

#define REGISTER_MAD_BIAS_WITH_ADDR(DST_TYPE, SRC0_TYPE, SRC1_TYPE)                                               \
    void mad(__cc__ DST_TYPE *c, __ca__ SRC0_TYPE *a, __cb__ SRC1_TYPE *b, uint64_t bias, uint16_t m, uint16_t k, \
        uint16_t n, uint8_t unitFlag, bool gemvCtrl, bool cmatrixSource, bool cmatrixInitVal)                     \
    {                                                                                                             \
        ASCENDC_LOG(ASCENDC_LOG_DEBUG,                                                                            \
            "%s((__cc__ %s*)c, (__ca__ %s*)a, (__cb__ %s*)b, bias=%lu, m=%hu, "                                   \
            "k=%hu, n=%hu, unitFlag=%hhu, gemvCtrl=%hhu, cmatrixSource=%hhu, cmatrixInitVal=%hhu);",              \
            __func__, #DST_TYPE, #SRC0_TYPE, #SRC1_TYPE, bias, m, k, n, unitFlag,                                 \
            static_cast<uint8_t>(gemvCtrl), static_cast<uint8_t>(cmatrixSource),                                  \
            static_cast<uint8_t>(cmatrixInitVal));                                                                \
        MmadPv(c, a, b, m, k, n, unitFlag, gemvCtrl, cmatrixSource, cmatrixInitVal, bias);                        \
    }

REGISTER_MAD_BIAS_WITH_ADDR(int32_t, int8_t, int8_t);
REGISTER_MAD_BIAS_WITH_ADDR(float, half, half);
REGISTER_MAD_BIAS_WITH_ADDR(float, float, float);
REGISTER_MAD_BIAS_WITH_ADDR(float, bfloat16_t, bfloat16_t);
REGISTER_MAD_BIAS_WITH_ADDR(float, fp8_e5m2_t, fp8_e5m2_t);
REGISTER_MAD_BIAS_WITH_ADDR(float, fp8_e4m3fn_t, fp8_e4m3fn_t);
REGISTER_MAD_BIAS_WITH_ADDR(float, fp8_e5m2_t, fp8_e4m3fn_t);
REGISTER_MAD_BIAS_WITH_ADDR(float, fp8_e4m3fn_t, fp8_e5m2_t);
REGISTER_MAD_BIAS_WITH_ADDR(float, hifloat8_t, hifloat8_t);

#define REGISTER_MAD_MX_BIAS(DST_TYPE, SRC0_TYPE, SRC1_TYPE)                                                       \
    void mad_mx(__cc__ DST_TYPE* c, __ca__ SRC0_TYPE* a, __cb__ SRC1_TYPE* b, uint16_t m, uint16_t k, uint16_t n,  \
        uint8_t unitFlag, bool gemvCtrl, bool bTbufCtrl, bool zeroCmatrixCtrl)                                     \
    {                                                                                                              \
        ASCENDC_LOG(ASCENDC_LOG_DEBUG,                                                                             \
            "%s((__cc__ %s*)c, (__ca__ %s*)a, (__cb__ %s*)b, m=%hu, "                                              \
            "k=%hu, n=%hu, unitFlag=%hhu, gemvCtrl=%hhu, bTbufCtrl=%hhu, zeroCmatrixCtrl=%hhu);",                  \
            __func__, #DST_TYPE, #SRC0_TYPE, #SRC1_TYPE, m, k, n, unitFlag, static_cast<uint8_t>(gemvCtrl),        \
            static_cast<uint8_t>(bTbufCtrl), static_cast<uint8_t>(zeroCmatrixCtrl));                               \
        MmadMxPv(c, a, b, m, k, n, unitFlag, gemvCtrl, bTbufCtrl, zeroCmatrixCtrl);                                \
    }
REGISTER_MAD_MX_BIAS(float, fp4x2_e1m2_t, fp4x2_e1m2_t);
REGISTER_MAD_MX_BIAS(float, fp4x2_e1m2_t, fp4x2_e2m1_t);
REGISTER_MAD_MX_BIAS(float, fp4x2_e2m1_t, fp4x2_e1m2_t);
REGISTER_MAD_MX_BIAS(float, fp4x2_e2m1_t, fp4x2_e2m1_t);
REGISTER_MAD_MX_BIAS(float, fp8_e4m3fn_t, fp8_e4m3fn_t);
REGISTER_MAD_MX_BIAS(float, fp8_e4m3fn_t, fp8_e5m2_t);
REGISTER_MAD_MX_BIAS(float, fp8_e5m2_t, fp8_e4m3fn_t);
REGISTER_MAD_MX_BIAS(float, fp8_e5m2_t, fp8_e5m2_t);

#define REGISTER_MAD_MX_BIAS_WITH_ADDR(DST_TYPE, SRC0_TYPE, SRC1_TYPE)                                                            \
    void mad_mx(__cc__ DST_TYPE* c, __ca__ SRC0_TYPE* a, __cb__ SRC1_TYPE* b, uint64_t bias, uint16_t m, uint16_t k, uint16_t n,  \
        uint8_t unitFlag, bool gemvCtrl, bool bTbufCtrl, bool zeroCmatrixCtrl)                                                    \
    {                                                                                                                             \
        ASCENDC_LOG(ASCENDC_LOG_DEBUG,                                                                                            \
            "%s((__cc__ %s*)c, (__ca__ %s*)a, (__cb__ %s*)b, bias=%lu, m=%hu, "                                                  \
            "k=%hu, n=%hu, unitFlag=%hhu, gemvCtrl=%hhu, bTbufCtrl=%hhu, zeroCmatrixCtrl=%hhu);",                                 \
            __func__, #DST_TYPE, #SRC0_TYPE, #SRC1_TYPE, bias, m, k, n, unitFlag, static_cast<uint8_t>(gemvCtrl),                 \
            static_cast<uint8_t>(bTbufCtrl), static_cast<uint8_t>(zeroCmatrixCtrl));                                              \
        MmadMxPv(c, a, b, m, k, n, unitFlag, gemvCtrl, bTbufCtrl, zeroCmatrixCtrl, bias);                                         \
    }
REGISTER_MAD_MX_BIAS_WITH_ADDR(float, fp4x2_e1m2_t, fp4x2_e1m2_t);
REGISTER_MAD_MX_BIAS_WITH_ADDR(float, fp4x2_e1m2_t, fp4x2_e2m1_t);
REGISTER_MAD_MX_BIAS_WITH_ADDR(float, fp4x2_e2m1_t, fp4x2_e1m2_t);
REGISTER_MAD_MX_BIAS_WITH_ADDR(float, fp4x2_e2m1_t, fp4x2_e2m1_t);
REGISTER_MAD_MX_BIAS_WITH_ADDR(float, fp8_e4m3fn_t, fp8_e4m3fn_t);
REGISTER_MAD_MX_BIAS_WITH_ADDR(float, fp8_e4m3fn_t, fp8_e5m2_t);
REGISTER_MAD_MX_BIAS_WITH_ADDR(float, fp8_e5m2_t, fp8_e4m3fn_t);
REGISTER_MAD_MX_BIAS_WITH_ADDR(float, fp8_e5m2_t, fp8_e5m2_t);

# elif defined (__NPU_ARCH__) && __NPU_ARCH__ == 3102
#define REGISTER_MAD_BIAS(DST_TYPE, SRC0_TYPE, SRC1_TYPE)                                                          \
    void mad(__cc__ DST_TYPE* c, __ca__ SRC0_TYPE* a, __cb__ SRC1_TYPE* b, uint16_t m, uint16_t k, uint16_t n,     \
        uint8_t unitFlag, bool gemvCtrl, bool cmatrixSource, bool cmatrixInitVal)                                  \
    {                                                                                                              \
        ASCENDC_LOG(ASCENDC_LOG_DEBUG,                                                                             \
            "%s((__cc__ %s*)c, (__ca__ %s*)a, (__cb__ %s*)b, m=%hu, "                                              \
            "k=%hu, n=%hu, unitFlag=%hhu, gemvCtrl=%hhu, cmatrixSource=%hhu, cmatrixInitVal=%hhu);",               \
            __func__, #DST_TYPE, #SRC0_TYPE, #SRC1_TYPE, m, k, n, unitFlag, static_cast<uint8_t>(gemvCtrl),        \
            static_cast<uint8_t>(cmatrixSource), static_cast<uint8_t>(cmatrixInitVal));                            \
        MmadPv(c, a, b, m, k, n, unitFlag, gemvCtrl, cmatrixSource, cmatrixInitVal);                               \
    }
REGISTER_MAD_BIAS(int32_t, int8_t, int8_t);
REGISTER_MAD_BIAS(float, half, half);
#else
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
REGISTER_MAD_BIAS(float, bfloat16_t, bfloat16_t)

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
#endif

/* **************************************************************************************************
 * register create ca cb cbuf matrix cce instructions                                             *
 * ************************************************************************************************* */
#define REGISTER_CREATE_MATRIX(L0_SCOPE, L0_POS, L0_TYPE, SCALAR_TYPE)                                       \
    void create_##L0_SCOPE##_matrix(__##L0_SCOPE##__ L0_TYPE *dst, int64_t repeat, SCALAR_TYPE value)           \
    {                                                                                                           \
        ASCENDC_LOG(ASCENDC_LOG_DEBUG, "%s((__%s__ %s*)dst, repeat=%ld, value=%s);", __func__, #L0_SCOPE, #L0_TYPE, \
            repeat, ScalarToString(value).c_str());                                                             \
        CreateCaCbL1MatrixPv(Hardware::L0_POS, dst, repeat, value);                                               \
    }

#define REGISTER_CREATE_CA_CB_CBUF_MATRIX(L0_TYPE, SCALAR_TYPE)   \
    REGISTER_CREATE_MATRIX(ca, L0A, L0_TYPE, SCALAR_TYPE) \
    REGISTER_CREATE_MATRIX(cb, L0B, L0_TYPE, SCALAR_TYPE) \
    REGISTER_CREATE_MATRIX(cbuf, L1, L0_TYPE, SCALAR_TYPE)

#define REGISTER_CREATE_MATRIX_SCALARTYPE(TYPE, L0_SCOPE, L0_POS, L0_TYPE, SCALAR_TYPE)                               \
    void create_##L0_SCOPE##_matrix_##TYPE(__##L0_SCOPE##__ L0_TYPE *dst, int64_t repeat, SCALAR_TYPE value)          \
    {                                                                                                                 \
        ASCENDC_LOG(ASCENDC_LOG_DEBUG, "%s((__%s__ %s*)dst, repeat=%ld, value=%s);", __func__, #L0_SCOPE, #L0_TYPE, \
            repeat, ScalarToString(value).c_str());                                                                   \
        CreateCaCbL1MatrixPv(Hardware::L0_POS, dst, repeat, value);                                                   \
    }

REGISTER_CREATE_CA_CB_CBUF_MATRIX(half, half);
REGISTER_CREATE_CA_CB_CBUF_MATRIX(int16_t, half);
REGISTER_CREATE_CA_CB_CBUF_MATRIX(uint16_t, half);
REGISTER_CREATE_CA_CB_CBUF_MATRIX(int32_t, uint32_t);
REGISTER_CREATE_CA_CB_CBUF_MATRIX(uint32_t, uint32_t);
REGISTER_CREATE_CA_CB_CBUF_MATRIX(float, uint32_t);
REGISTER_CREATE_MATRIX_SCALARTYPE(bf16, ca, L0A, bfloat16_t, bfloat16_t);
REGISTER_CREATE_MATRIX_SCALARTYPE(bf16, cb, L0B, bfloat16_t, bfloat16_t);
REGISTER_CREATE_MATRIX_SCALARTYPE(bf16, cbuf, L1, bfloat16_t, bfloat16_t);

#if defined (__NPU_ARCH__) && ((__NPU_ARCH__ == 3101) || (__NPU_ARCH__ == 5102))

#if (defined(__NPU_ARCH__) && (__NPU_ARCH__ == 5102))
void load_cbuf_to_ca_s4(__ca__ void *dst, __cbuf__ void *src, uint16_t mStartPosition, uint16_t kStartPosition,
    uint8_t mStep, uint8_t kStep, int16_t srcStride, uint16_t dstStride, bool transpose)
{
    ASCENDC_LOG(ASCENDC_LOG_DEBUG,
        "%s(mStartPosition=%hu, kStartPosition=%hu, mStep=%hhu, kStep=%hhu, srcStride=%d,dstStride=%hu, "
        "transpose=%hhu);",
        __func__,
        mStartPosition,
        kStartPosition,
        mStep,
        kStep,
        srcStride,
        dstStride,
        static_cast<uint8_t>(transpose));
    LoadL1ToDst2DV2Pv<int4b_t>((int4b_t *)dst,
        (int4b_t *)src,
        Hardware::L0A,
        Hardware::L1,
        {mStartPosition, kStartPosition, mStep, kStep, srcStride, dstStride, transpose, 0});
}

void load_cbuf_to_cb_s4(__cb__ void *dst, __cbuf__ void *src, uint16_t mStartPosition, uint16_t kStartPosition,
    uint8_t mStep, uint8_t kStep, int16_t srcStride, uint16_t dstStride, bool transpose)
{
    ASCENDC_LOG(ASCENDC_LOG_DEBUG,
        "%s(mStartPosition=%hu, kStartPosition=%hu, mStep=%hhu, kStep=%hhu, srcStride=%d,dstStride=%hu, "
        "transpose=%hhu);",
        __func__,
        mStartPosition,
        kStartPosition,
        mStep,
        kStep,
        srcStride,
        dstStride,
        static_cast<uint8_t>(transpose));
    LoadL1ToDst2DV2Pv<int4b_t>((int4b_t *)dst,
        (int4b_t *)src,
        Hardware::L0B,
        Hardware::L1,
        {mStartPosition, kStartPosition, mStep, kStep, srcStride, dstStride, transpose, 0});
}

void load_gm_to_cbuf_2dv2_s4(__cbuf__ void * dst, __gm__ void * src, uint32_t mStartPosition, uint32_t kStartPosition,
    uint16_t dstStride, uint16_t mStep, uint16_t kStep, uint8_t sid, uint8_t decompMode, uint8_t l2CacheCtl)
{
    ASCENDC_LOG(ASCENDC_LOG_DEBUG,
        "%s((__cbuf__ void *)dst, (__gm__ void *)src, mStartPosition=%u, kStartPosition=%u, dstStride=%hu, mStep=%hu, "
        "kStep=%hu, sid=%hhu, decompMode=%hhu, l2CacheCtl=%hhu);",
        __func__, mStartPosition, kStartPosition, dstStride, mStep, kStep,
        sid, decompMode, l2CacheCtl);
    LoadOutToDst2DV2Pv(dst, src, Hardware::L1, Hardware::GM,
        { mStartPosition, kStartPosition, mStep, kStep, 0, dstStride, 0, sid });
}
#endif

void set_mte2_src_para(uint64_t config)
{
    AscendC::ModelFactory::Instance().SetMte2SrcPara(config);
    ASCENDC_LOG(ASCENDC_LOG_DEBUG, "set_mte2_src_para(%lu);", config);
}

#if (defined(__NPU_ARCH__) && (__NPU_ARCH__ == 5102))
void set_mte2_qtable0(uint64_t config)
{
    AscendC::ModelFactory::Instance().SetMte2QTable0(config);
    ASCENDC_LOG(ASCENDC_LOG_DEBUG, "set_mte2_qtable0(%lu);", config);
}

void set_mte2_qtable1(uint64_t config)
{
    AscendC::ModelFactory::Instance().SetMte2QTable1(config);
    ASCENDC_LOG(ASCENDC_LOG_DEBUG, "set_mte2_qtable1(%lu);", config);
}
#endif

#endif

void test_encoding()
{
#if defined (__NPU_ARCH__) && __NPU_ARCH__!= 3003 && __NPU_ARCH__!= 3103 && __NPU_ARCH__!= 3113
#if defined (__NPU_ARCH__) && ((__NPU_ARCH__ == 3101) || (__NPU_ARCH__ == 5102))
    encoding::DataCopyCubeEncoding encoding0(0, 0, 0, 0, 0, 0, 0, 0, 0, false);
    encoding::DataCopyCubeEncoding encoding8(0, 0, 0, 0, 0, 0, 0, 0, 0, true);
    encoding::DataCopyAlignEncoding encoding1(0, 0, 0, 0, 0, 0, 0, 0);
    encoding::VecVstsEncoding encoding2(0, 0, 0, Literal::NORM_B8, 0, Literal::POST_UPDATE);
    encoding::VecVciEncoding encoding3("u8", 0, 0);
    encoding::VBS32Encoding encoding4(0, 0);
    MrgSort4Info info;
    encoding::MrgSortEncoding encoding5(0, 1, {0, 0, 0, 0}, info);
    encoding::VtransposeEncoding encoding6;
    AscendC::ModelFactory::Instance().SetScatterDstTensor(0, 0);
    AscendC::ModelFactory::Instance().SetDataExp0(0);
    AscendC::ModelFactory::Instance().SetDataExp1(0);
    AscendC::ModelFactory::Instance().SetDataExp2(0);
    AscendC::ModelFactory::Instance().SetDataExp3(0);
#if defined(__NPU_ARCH__) && (__NPU_ARCH__ == 5102)
    LoadData2DParamsV2 loadDataParams(0, 0, 0, 0, 0, 0, false, 0);
    const uint8_t decompMode = 0U;
    encoding::LoadOutToDst2DV2Encoding encoding7(0, loadDataParams, decompMode);
#else
    LoadData2DParamsV2 loadDataParams(0, 0, 0, 0, 0, 0, false, 0);
    encoding::LoadOutToDst2DV2Encoding encoding7(0, loadDataParams);
#endif
#elif defined (__NPU_ARCH__) && __NPU_ARCH__ == 3102
    encoding::VecPregEncoding encoding0("pand", 0, 0, 0, 0);
    encoding::VecMovEncoding encoding1(0, 0);
    encoding::VecPstsEncoding encoding2("", "", 0, 0, 0, 0, 0);
    encoding::VecVstsEncoding encoding4(0, 0, 0, Literal::NORM_B8, 0, Literal::POST_UPDATE);
    encoding::VecVstsEncoding encoding5(0, 0, 0, 0, 0, 0);
    encoding::VecVldsEncoding encoding6(0, 0, 0, 0, 0);
#else
    encoding::VecPregEncoding encoding0("pand", 0, 0, 0, 0);
    encoding::VecMovEncoding encoding1(0, 0);
    encoding::VecPldsEncoding encoding2("", "", 0, 0, 0, Literal::NORM, 0);
    encoding::VecVldsEncoding encoding3(0, 0, 0, Literal::NORM, Literal::POST_UPDATE);
    encoding::VecVstsEncoding encoding4(0, 0, 0, Literal::NORM_B8, 0, Literal::POST_UPDATE);
    encoding::VecVstsEncoding encoding5(0, 0, 0, 0, 0, 0);
    encoding::VecPldsEncoding encoding6("", "", 0, 0, 0, 0, 0);
    encoding::VecVldsEncoding encoding7(0, 0, 0, 0, 0);
#endif
#endif
}

void set_l3d_rpt(uint64_t config)
{
    AscendC::ModelFactory::Instance().SetL3dRpt(config);
    ASCENDC_LOG(ASCENDC_LOG_DEBUG, "set_l3d_rpt(%lu);", config);
}

/* **************************************************************************************************
 * register load_image_to_cbuf cce instructions                                             *
 * ************************************************************************************************* */
#if defined (__NPU_ARCH__) && (__NPU_ARCH__ == 3002)
constexpr int32_t AIPP_CSC_ENABLE_OFFSET = 63;
constexpr int32_t AIPP_INPUT_FORMAT_OFFSET = 19;
constexpr int32_t AIPP_CHANNEL_PAD_MODE_OFFSET = 40;
constexpr int32_t AIPP_AREA_PAD_MODE_OFFSET = 27;
constexpr int32_t AIPP_SINGLE_LINE_MODE_OFFSET = 24;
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
    modelFactory.SetSubCoreId(0); // subcore should be 0 to access L1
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
    uint64_t cscEnable = (src1Info >> AIPP_CSC_ENABLE_OFFSET);
    uint64_t src1WriteMemAddr = pvParams.writeMemAddr + pvParams.srcLen;

    modelFactory.SetInput(pvParams.writeMemAddr, PVMemScope::OUT, src0, pvParams.srcLen);
    // The size of src1Len varies according to the input data format.
    // For the YUV420 format, the UV is 1/2 of srcLen.
    if (inputFormat == 0b00000) {
        modelFactory.SetInput(src1WriteMemAddr, PVMemScope::OUT, src1, pvParams.srcLen / 2);
    }
    modelFactory.SetInput(pvParams.readMemAddr, PVMemScope::L1, dst, pvParams.dstLen);

    SPRRegPairList sprRegPairList = {
        {"AIPP_SPR_0", pvParams.writeMemAddr},
        {"AIPP_SPR_1", (src1WriteMemAddr | (cscEnable << AIPP_CSC_ENABLE_OFFSET))},
    };
    modelFactory.SetSPRRegisters(sprRegPairList);
    modelFactory.Run(encoding.instrValue);
    modelFactory.GetOutput(pvParams.readMemAddr, PVMemScope::L1, dst, pvParams.dstLen);
}

uint8_t GetCSizeByFormat(uint8_t inputFormat)
{
    // only YUV420SP, XRGB888, RGB888, and YUV400 are supported.
    if (inputFormat == 0b00000 || inputFormat == 0b00100) {
        return THREE_CHANNELS;
    } else if (inputFormat == 0b00001) {
        return FOUR_CHANNELS;
    } else if (inputFormat == 0b01001) {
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

    LoadImageDataType dataType = LoadImageDataType::S8;
    if constexpr (SupportType<T, half>()) {
        dataType = LoadImageDataType::F16;
    } else if constexpr (SupportType<T, int8_t>()) {
        dataType = LoadImageDataType::S8;
    } else {
        ASCENDC_ASSERT(false, { KERNEL_LOG(KERNEL_ERROR, "Unsupported dataType for LoadImageToLocal."); });
    }

    struct UnaryPvParams<LoadImageDataType> pvParams;
    uint64_t aippInfo = 0;
    uint8_t inputFormat = 0;    // YUV420. The image data type is uint8_t, AIPP_SPR_9[19:23]
    uint8_t singleLineMode = 0; // single line mode, only 1 line will be processed, AIPP_SPR_9[24]
    uint8_t channelPadMode = 0; // no_padding, AIPP_SPR_9[40]
    uint8_t areaPadMode = 0;    // constant padding, AIPP_SPR_9[27:28]

    // 1.Initial value of cSize based on the input image format
    AscendC::ModelFactory::Instance().GetSPRRegister("AIPP_SPR_9", &aippInfo);
    inputFormat = (aippInfo >> AIPP_INPUT_FORMAT_OFFSET) & 0x1F;
    channelPadMode = (aippInfo >> AIPP_CHANNEL_PAD_MODE_OFFSET) & 0x1;
    areaPadMode = (aippInfo >> AIPP_AREA_PAD_MODE_OFFSET) & 0x3;
    singleLineMode = (aippInfo >> AIPP_SINGLE_LINE_MODE_OFFSET) & 0x1;
    uint8_t cSize = GetCSizeByFormat(inputFormat);

    /*
        Data type corresponding to the input image format.
        Currently, the U8 type is supported.
        1)YUV420SP:srcLen = H*W*sizeof(srcType)
        2)XRGB8888:srcLen = H*W*4*sizeof(srcType)
        3)RGB888:srcLen = H*W*3*sizeof(srcType)
        4)YUV400:srcLen = H*W*sizeof(srcType)
    */
    if (inputFormat == 0b00000) {
        pvParams.srcLen = (loadDataParams.srcHorizSize + 1) *
            (loadDataParams.vertStartPos + (loadDataParams.vertSize + 1)) * sizeof(uint8_t);
    } else if ((inputFormat == 0b00001) || (inputFormat == 0b00100) || (inputFormat == 0b01001)) {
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

    if (singleLineMode == 1) {
        pvParams.dstLen = ((loadDataParams.horizSize + 1) + loadDataParams.leftPadSize + loadDataParams.rightPadSize) *
            cSize * sizeof(T);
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
            "botPadSize=%hhu, lPadSize=%hu, rPadSize=%hu, sid=%hhu);",                                              \
            __func__, #DST_TYPE, horSize, verSize, horStartP, verStartP, sHorRes, topPadSize, botPadSize, lPadSize, \
            rPadSize, sid);                                                                                         \
        LoadImageToLocalPv(dst, Hardware::L1,                                                                       \
            { horSize, verSize, horStartP, verStartP, sHorRes, topPadSize, botPadSize, lPadSize, rPadSize });       \
    }
REGISTER_LOAD_IMAGE_TO_CBUF(half);
REGISTER_LOAD_IMAGE_TO_CBUF(int16_t);
REGISTER_LOAD_IMAGE_TO_CBUF(int8_t);
REGISTER_LOAD_IMAGE_TO_CBUF(uint8_t);
#endif // ((__NPU_ARCH__ == 3002) || (__NPU_ARCH__ == 3102) || (__NPU_ARCH__ == 3101))
} // namespace AscendC
