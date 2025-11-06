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
 * \file kernel_operator_vec_binary_scalar_debug.cpp
 * \brief
 */
#include "kernel_utils.h"
#include "encoding/instr_encoding.h"
#include "model/model_factory.h"
#include "ascendc_log.h"

namespace AscendC {
template <typename T>
void VecBinaryScalarComputeCCE(std::string intrName, std::string dataType, void* dst, void* src, T scalarValue,
    uint8_t repeat, uint16_t dstBlockStride, uint16_t srcBlockStride, uint16_t dstRepeatStride,
    uint16_t srcRepeatStride, bool repeatStrideMode = 0, bool strideSizeMode = 0, bool round = 0)
{
    ModelFactory& modelFactory = ModelFactory::Instance();
    modelFactory.SetSubCoreId(1);

    uint64_t dstLen = 0;
    uint64_t srcLen = 0;
    if ((repeatStrideMode == 0) && (strideSizeMode == 0)) {
        int32_t c0Count = AscendCUtils::GetC0Count(sizeof(T));
        dstLen = modelFactory.GetVectorExtent(repeat, dstBlockStride, dstRepeatStride, c0Count);
        srcLen = modelFactory.GetVectorExtent(repeat, srcBlockStride, srcRepeatStride, c0Count);
    }

    uint64_t writeMemAddr = dstLen * sizeof(T);
    uint64_t readMemAddr = 0;
    writeMemAddr = (dst == src) ? readMemAddr : writeMemAddr;
    encoding::VecBinaryScalarEncoding encoding(intrName, dataType, repeat, dstBlockStride, srcBlockStride,
        dstRepeatStride, srcRepeatStride, repeatStrideMode, strideSizeMode, round);
    GPRRegPairList gprRegPairList {
        { static_cast<uint64_t>(encoding.xd), readMemAddr },
        { static_cast<uint64_t>(encoding.xn), writeMemAddr },
        { static_cast<uint64_t>(encoding.xm), GetScalarBitcode(scalarValue) },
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

#define REGISTER_VEC_SCALAR_BINARY_SIMPLE(INTRI, TYPE, SCALAR_TYPE, STRIDE_TYPE)                            \
    void INTRI(TYPE* dst, TYPE* src, SCALAR_TYPE scalar, uint8_t repeat, uint16_t dstBlockStride,           \
        uint16_t srcBlockStride, STRIDE_TYPE dstRepeatStride, STRIDE_TYPE srcRepeatStride)                  \
    {                                                                                                       \
        ASCENDC_LOG(ASCENDC_LOG_DEBUG,                                                                      \
            "%s((__ubuf__ %s*)dst, (__ubuf__ %s*)src, scalar=%s, repeat=%hu, dstBlockStride=%hu, "          \
            "srcBlockStride=%hu, dstRepeatStride=%hhu, srcRepeatStride=%hhu);",                             \
            __func__, #TYPE, #TYPE, ScalarToString(scalar).c_str(), repeat, dstBlockStride, srcBlockStride, \
            dstRepeatStride, srcRepeatStride);                                                              \
        VecBinaryScalarComputeCCE(#INTRI, #TYPE, dst, src, scalar, repeat, dstBlockStride, srcBlockStride,  \
            dstRepeatStride, srcRepeatStride);                                                              \
    }

#define REGISTER_VEC_SCALAR_BINARY(INTRI, TYPE, SCALAR_TYPE)                                                \
    void INTRI(TYPE* dst, TYPE* src, SCALAR_TYPE scalar, uint8_t repeat, uint16_t dstBlockStride,           \
        uint16_t srcBlockStride, uint8_t dstRepeatStride, uint8_t srcRepeatStride, bool repeatStrideMode,   \
        bool strideSizeMode)                                                                                \
    {                                                                                                       \
        ASCENDC_LOG(ASCENDC_LOG_DEBUG,                                                                      \
            "%s((__ubuf__ %s*)dst, (__ubuf__ %s*)src, scalar=%s, repeat=%hu, dstBlockStride=%hu, "          \
            "srcBlockStride=%hu, dstRepeatStride=%hhu, srcRepeatStride=%hhu, repeatStrideMode=%hhu, "       \
            "strideSizeMode=%hhu);",                                                                        \
            __func__, #TYPE, #TYPE, ScalarToString(scalar).c_str(), repeat, dstBlockStride, srcBlockStride, \
            dstRepeatStride, srcRepeatStride, static_cast<uint8_t>(repeatStrideMode),                       \
            static_cast<uint8_t>(strideSizeMode));                                                          \
        VecBinaryScalarComputeCCE(#INTRI, #TYPE, dst, src, scalar, repeat, dstBlockStride, srcBlockStride,  \
            dstRepeatStride, srcRepeatStride, repeatStrideMode, strideSizeMode);                            \
    }

#define REGISTER_SHIFT_RIGHT(INTRI, TYPE, SCALAR_TYPE)                                                      \
    void INTRI(TYPE* dst, TYPE* src, SCALAR_TYPE scalar, uint8_t repeat, uint16_t dstBlockStride,           \
        uint16_t srcBlockStride, uint16_t dstRepeatStride, uint16_t srcRepeatStride, bool round)            \
    {                                                                                                       \
        ASCENDC_LOG(ASCENDC_LOG_DEBUG,                                                                      \
            "%s((__ubuf__ %s*)dst, (__ubuf__ %s*)src, scalar=%s, repeat=%hu, dstBlockStride=%hu, "          \
            "srcBlockStride=%hu, dstRepeatStride=%hhu, srcRepeatStride=%hhu, round=%hhu);",                 \
            __func__, #TYPE, #TYPE, ScalarToString(scalar).c_str(), repeat, dstBlockStride, srcBlockStride, \
            dstRepeatStride, srcRepeatStride, static_cast<uint8_t>(round));                                 \
        VecBinaryScalarComputeCCE(#INTRI, #TYPE, dst, src, scalar, repeat, dstBlockStride, srcBlockStride,  \
            dstRepeatStride, srcRepeatStride, 0, 0, round);                                                 \
    }

#if defined (__NPU_ARCH__) && ((__NPU_ARCH__ == 1001) || (__NPU_ARCH__ == 2002))
REGISTER_VEC_SCALAR_BINARY_SIMPLE(vadds, half, half, uint8_t);
REGISTER_VEC_SCALAR_BINARY_SIMPLE(vadds, float, float, uint8_t);

REGISTER_VEC_SCALAR_BINARY_SIMPLE(vmuls, half, half, uint8_t);
REGISTER_VEC_SCALAR_BINARY_SIMPLE(vmuls, float, float, uint8_t);
#endif

#if defined (__NPU_ARCH__) && __NPU_ARCH__ == 2002
REGISTER_VEC_SCALAR_BINARY_SIMPLE(vadds, int16_t, int16_t, uint8_t);
REGISTER_VEC_SCALAR_BINARY_SIMPLE(vadds, int32_t, int32_t, uint8_t);

REGISTER_VEC_SCALAR_BINARY_SIMPLE(vmuls, int16_t, int16_t, uint8_t);
REGISTER_VEC_SCALAR_BINARY_SIMPLE(vmuls, int32_t, int32_t, uint8_t);

REGISTER_VEC_SCALAR_BINARY(vmaxs, half, half);
REGISTER_VEC_SCALAR_BINARY(vmaxs, float, float);
REGISTER_VEC_SCALAR_BINARY(vmaxs, int16_t, int16_t);
REGISTER_VEC_SCALAR_BINARY(vmaxs, int32_t, int32_t);

REGISTER_VEC_SCALAR_BINARY(vmins, half, half);
REGISTER_VEC_SCALAR_BINARY(vmins, float, float);
REGISTER_VEC_SCALAR_BINARY(vmins, int16_t, int16_t);
REGISTER_VEC_SCALAR_BINARY(vmins, int32_t, int32_t);

REGISTER_VEC_SCALAR_BINARY(vlrelu, half, half);
REGISTER_VEC_SCALAR_BINARY(vlrelu, float, float);
#endif

#if defined (__NPU_ARCH__) && ((__NPU_ARCH__ == 2201) || (__NPU_ARCH__ == 3002) ||                       \
     (__NPU_ARCH__ == 3102) || (__NPU_ARCH__ == 3101) || (__NPU_ARCH__ == 5102))
REGISTER_VEC_SCALAR_BINARY_SIMPLE(vadds, half, half, uint16_t);
REGISTER_VEC_SCALAR_BINARY_SIMPLE(vadds, float, float, uint16_t);
REGISTER_VEC_SCALAR_BINARY_SIMPLE(vadds, int16_t, int16_t, uint16_t);
REGISTER_VEC_SCALAR_BINARY_SIMPLE(vadds, int32_t, int32_t, uint16_t);

REGISTER_VEC_SCALAR_BINARY_SIMPLE(vmuls, half, half, uint16_t);
REGISTER_VEC_SCALAR_BINARY_SIMPLE(vmuls, float, float, uint16_t);
REGISTER_VEC_SCALAR_BINARY_SIMPLE(vmuls, int16_t, int16_t, uint16_t);
REGISTER_VEC_SCALAR_BINARY_SIMPLE(vmuls, int32_t, int32_t, uint16_t);

REGISTER_VEC_SCALAR_BINARY(vmaxs, half, half);
REGISTER_VEC_SCALAR_BINARY(vmaxs, float, float);
REGISTER_VEC_SCALAR_BINARY(vmaxs, int16_t, int16_t);
REGISTER_VEC_SCALAR_BINARY(vmaxs, int32_t, int32_t);

REGISTER_VEC_SCALAR_BINARY(vmins, half, half);
REGISTER_VEC_SCALAR_BINARY(vmins, float, float);
REGISTER_VEC_SCALAR_BINARY(vmins, int16_t, int16_t);
REGISTER_VEC_SCALAR_BINARY(vmins, int32_t, int32_t);

REGISTER_VEC_SCALAR_BINARY_SIMPLE(vshl, uint16_t, uint32_t, uint16_t);
REGISTER_VEC_SCALAR_BINARY_SIMPLE(vshl, uint32_t, uint32_t, uint16_t);
REGISTER_VEC_SCALAR_BINARY_SIMPLE(vshl, int16_t, uint32_t, uint16_t);
REGISTER_VEC_SCALAR_BINARY_SIMPLE(vshl, int32_t, uint32_t, uint16_t);

REGISTER_SHIFT_RIGHT(vshr, uint16_t, uint32_t);
REGISTER_SHIFT_RIGHT(vshr, uint32_t, uint32_t);
REGISTER_SHIFT_RIGHT(vshr, int16_t, int32_t);
REGISTER_SHIFT_RIGHT(vshr, int32_t, int32_t);

REGISTER_VEC_SCALAR_BINARY_SIMPLE(vlrelu, half, half, uint16_t);
REGISTER_VEC_SCALAR_BINARY_SIMPLE(vlrelu, float, float, uint16_t);
#endif
} // namespace AscendC
