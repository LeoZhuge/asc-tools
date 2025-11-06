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
 * \file kernel_operator_vec_ternary_scalar_debug.cpp
 * \brief
 */
#include "kernel_utils.h"
#include "encoding/instr_encoding.h"
#include "model/model_factory.h"
#include "ascendc_log.h"

namespace AscendC {
template <typename T, typename U>
void AxpyCompute(const std::string& dstType, const std::string& srcType, T* dst, U* src, U& scalarValue, uint8_t repeat,
    uint16_t dstBlockStride, uint16_t srcBlockStride, uint8_t dstRepeatStride, uint8_t srcRepeatStride)
{
    ModelFactory& modelFactory = ModelFactory::Instance();
    modelFactory.SetSubCoreId(1);

    // dst src type could be different, calculate c0count and blocknum respectively
    uint16_t dstByteSize = sizeof(T);
    uint16_t srcByteSize = sizeof(U);
    uint16_t c0CountDst = ONE_BLK_SIZE / dstByteSize;
    uint16_t c0CountSrc = ONE_BLK_SIZE / srcByteSize;
    uint16_t dstBlockNum = DEFAULT_BLK_NUM;
    uint16_t srcBlockNum = DEFAULT_BLK_NUM;
    if (dstByteSize > srcByteSize) {
        srcBlockNum /= (dstByteSize / srcByteSize);
    } else if (dstByteSize < srcByteSize) {
        dstBlockNum /= (srcByteSize / dstByteSize);
    }
    uint64_t dstLen = modelFactory.GetVectorExtent(repeat, dstBlockStride, dstRepeatStride, c0CountDst, dstBlockNum);
    uint64_t srcLen = modelFactory.GetVectorExtent(repeat, srcBlockStride, srcRepeatStride, c0CountSrc, srcBlockNum);

    uint64_t readMemAddr = 0;
    uint64_t writeMemAddr = readMemAddr + dstLen * sizeof(T);
    std::string dataType;
    if ((dstType == "half") && (srcType == "half")) {
        dataType = "f16";
    } else if ((dstType == "float") && (srcType == "float")) {
        dataType = "f32";
    } else if ((dstType == "float") && (srcType == "half")) {
        dataType = "fmix";
    }

    encoding::AxpyEncoding encoding(dataType, repeat, dstBlockStride, srcBlockStride, dstRepeatStride, srcRepeatStride);
    GPRRegPairList gprRegPairList {
        { static_cast<uint64_t>(encoding.xd), readMemAddr },
        { static_cast<uint64_t>(encoding.xn), writeMemAddr },
        { static_cast<uint64_t>(encoding.xm), GetScalarBitcode(scalarValue) },
        { static_cast<uint64_t>(encoding.xt), encoding.xtValue },
    };

    SPRRegPairList sprRegPairList { { "MASK0", modelFactory.GetMaskLow() }, { "MASK1", modelFactory.GetMaskHigh() } };
    modelFactory.SetGPRRegisters(gprRegPairList);
    modelFactory.SetSPRRegisters(sprRegPairList);
    modelFactory.SetInput(writeMemAddr, PVMemScope::UB, src, srcLen * sizeof(U));
    modelFactory.SetInput(readMemAddr, PVMemScope::UB, dst, dstLen * sizeof(T));
    modelFactory.Run(encoding.instrValue);
    modelFactory.GetOutput(readMemAddr, PVMemScope::UB, dst, dstLen * sizeof(T));
}

#define REGISTER_VEC_SCALAR_TERNARY(INTRI, TYPE1, TYPE2)                                                               \
    void INTRI(TYPE1* dst, TYPE2* src, TYPE2 scalar, uint8_t repeat, uint16_t dstBlockStride, uint16_t srcBlockStride, \
        uint8_t dstRepeatStride, uint8_t srcRepeatStride)                                                              \
    {                                                                                                                  \
        ASCENDC_LOG(ASCENDC_LOG_DEBUG,                                                                                 \
            "%s((__ubuf__ %s*)dst, (__ubuf__ %s*)src, scalar=%s, repeat=%hu, dstBlockStride=%hu, "                     \
            "srcBlockStride=%hu, dstRepeatStride=%hhu, srcRepeatStride=%hhu);",                                        \
            __func__, #TYPE1, #TYPE2, ScalarToString(scalar).c_str(), repeat, dstBlockStride, srcBlockStride,          \
            dstRepeatStride, srcRepeatStride);                                                                         \
        AxpyCompute(#TYPE1, #TYPE2, dst, src, scalar, repeat, dstBlockStride, srcBlockStride, dstRepeatStride,         \
            srcRepeatStride);                                                                                          \
    }
REGISTER_VEC_SCALAR_TERNARY(vaxpy, float, float);
REGISTER_VEC_SCALAR_TERNARY(vaxpy, half, half);
REGISTER_VEC_SCALAR_TERNARY(vaxpy, float, half);
} // namespace AscendC
