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
 * \file kernel_operator_vec_unary_debug.cpp
 * \brief
 */
#include "kernel_utils.h"
#include "encoding/instr_encoding.h"
#include "model/model_factory.h"
#include "ascendc_log.h"

namespace AscendC {
void VecUnaryComputeCCE(std::string intrName, std::string dataType, void* dst, void* src, uint8_t repeat,
    uint16_t dstBlockStride, uint16_t srcBlockStride, uint8_t dstRepeatStride, uint8_t srcRepeatStride,
    uint64_t dataTypeSize, bool repeatStrideMode = 0, bool strideSizeMode = 0)
{
    ModelFactory& modelFactory = ModelFactory::Instance();
    modelFactory.SetSubCoreId(1);

    uint64_t dstLen = 0;
    uint64_t srcLen = 0;
    if ((repeatStrideMode == 0) && (strideSizeMode == 0)) {
        int32_t c0Count = AscendCUtils::GetC0Count(dataTypeSize);
        dstLen = modelFactory.GetVectorExtent(repeat, dstBlockStride, dstRepeatStride, c0Count);
        srcLen = modelFactory.GetVectorExtent(repeat, srcBlockStride, srcRepeatStride, c0Count);
    }

    uint64_t readMemAddr = 0;
    uint64_t writeMemAddr = dstLen * dataTypeSize;
    encoding::VecUnaryEncoding encoding(intrName, dataType, repeat, dstBlockStride, srcBlockStride, dstRepeatStride,
        srcRepeatStride, repeatStrideMode, strideSizeMode);

    GPRRegPairList gprRegPairList {
        { static_cast<uint64_t>(encoding.xd), readMemAddr },
        { static_cast<uint64_t>(encoding.xn), writeMemAddr },
        { static_cast<uint64_t>(encoding.xt), encoding.xtValue },
    };

    SPRRegPairList sprRegPairList { { "MASK0", modelFactory.GetMaskLow() }, { "MASK1", modelFactory.GetMaskHigh() } };

    modelFactory.SetGPRRegisters(gprRegPairList);
    modelFactory.SetSPRRegisters(sprRegPairList);
    modelFactory.SetInput(writeMemAddr, PVMemScope::UB, src, srcLen * dataTypeSize);
    modelFactory.SetInput(readMemAddr, PVMemScope::UB, dst, dstLen * dataTypeSize);
    modelFactory.Run(encoding.instrValue);
    modelFactory.GetOutput(readMemAddr, PVMemScope::UB, dst, dstLen * dataTypeSize);
}

#define REGISTER_VEC_UNARY(INTRI, TYPE1, TYPE2)                 \
    REGISTER_VEC_UNARY_WITHOUT_STRIDE_UNIT(INTRI, TYPE1, TYPE2) \
    REGISTER_VEC_UNARY_WITH_STRIDE_UNIT(INTRI, TYPE1, TYPE2)
#define REGISTER_VEC_UNARY_WITHOUT_STRIDE_UNIT(INTRI, TYPE1, TYPE2)                                              \
    void INTRI(TYPE1* dst, TYPE1* src, uint8_t repeat, uint16_t dstBlockStride, uint16_t srcBlockStride,         \
        TYPE2 dstRepeatStride, TYPE2 srcRepeatStride)                                                            \
    {                                                                                                            \
        ASCENDC_LOG(ASCENDC_LOG_DEBUG,                                                                           \
            "%s((__ubuf__ %s*)dst, (__ubuf__ %s*)src, repeat=%hhu, dstBlockStride=%hu, srcBlockStride=%hu, "     \
            "dstRepeatStride=%hhu, srcRepeatStride=%hhu);",                                                      \
            __func__, #TYPE1, #TYPE1, repeat, dstBlockStride, srcBlockStride, dstRepeatStride, srcRepeatStride); \
        VecUnaryComputeCCE(#INTRI, #TYPE1, dst, src, repeat, dstBlockStride, srcBlockStride, dstRepeatStride,    \
            srcRepeatStride, sizeof(TYPE1));                                                                     \
    }

#define REGISTER_VEC_UNARY_WITH_STRIDE_UNIT(INTRI, TYPE1, TYPE2)                                                \
    void INTRI(TYPE1* dst, TYPE1* src, uint8_t repeat, uint16_t dstBlockStride, uint16_t srcBlockStride,        \
        TYPE2 dstRepeatStride, TYPE2 srcRepeatStride, bool repeatStrideMode, bool strideSizeMode)               \
    {                                                                                                           \
        ASCENDC_LOG(ASCENDC_LOG_DEBUG,                                                                          \
            "%s((__ubuf__ %s*)dst, (__ubuf__ %s*)src, repeat=%hhu, dstBlockStride=%hu, srcBlockStride=%hu, "    \
            "dstRepeatStride=%hhu, srcRepeatStride=%hhu, repeatStrideMode=%hhu, strideSizeMode=%hhu);",         \
            __func__, #TYPE1, #TYPE1, repeat, dstBlockStride, srcBlockStride, dstRepeatStride, srcRepeatStride, \
            static_cast<uint8_t>(repeatStrideMode), static_cast<uint8_t>(strideSizeMode));                      \
        VecUnaryComputeCCE(#INTRI, #TYPE1, dst, src, repeat, dstBlockStride, srcBlockStride, dstRepeatStride,   \
            srcRepeatStride, sizeof(TYPE1), repeatStrideMode, strideSizeMode);                                  \
    }

REGISTER_VEC_UNARY(vrelu, half, uint8_t);
REGISTER_VEC_UNARY(vrelu, float, uint8_t);
REGISTER_VEC_UNARY(vrelu, int32_t, uint8_t);

REGISTER_VEC_UNARY(vrec, half, uint8_t);
REGISTER_VEC_UNARY(vrec, float, uint8_t);

REGISTER_VEC_UNARY(vexp, half, uint8_t);
REGISTER_VEC_UNARY(vexp, float, uint8_t);

REGISTER_VEC_UNARY(vln, half, uint8_t);
REGISTER_VEC_UNARY(vln, float, uint8_t);

REGISTER_VEC_UNARY(vabs, half, uint8_t);
REGISTER_VEC_UNARY(vabs, float, uint8_t);
REGISTER_VEC_UNARY(vabs, int16_t, uint8_t);

REGISTER_VEC_UNARY(vsqrt, half, uint8_t);
REGISTER_VEC_UNARY(vsqrt, float, uint8_t);

REGISTER_VEC_UNARY(vrsqrt, half, uint8_t);
REGISTER_VEC_UNARY(vrsqrt, float, uint8_t);

REGISTER_VEC_UNARY(vnot, int16_t, uint8_t);
REGISTER_VEC_UNARY(vnot, uint16_t, uint8_t);

REGISTER_VEC_UNARY(vabs, int16_t, uint16_t);
} // namespace AscendC
