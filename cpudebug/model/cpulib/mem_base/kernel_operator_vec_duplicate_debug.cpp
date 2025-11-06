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
 * \file kernel_operator_vec_duplicate_debug.cpp
 * \brief
 */
#include "kernel_utils.h"
#include "encoding/instr_encoding.h"
#include "model/model_factory.h"
#include "ascendc_log.h"

namespace AscendC {
template <typename T>
void DupCompute(const std::string& dstType, T* dst, T& scalarValue, uint8_t repeat, uint16_t dstBlockStride,
    uint8_t dstRepeatStride)
{
    ModelFactory& modelFactory = ModelFactory::Instance();
    modelFactory.SetSubCoreId(1);

    int32_t c0Count = ONE_BLK_SIZE / sizeof(T);
    uint64_t dstLen = modelFactory.GetVectorExtent(repeat, dstBlockStride, dstRepeatStride, c0Count);

    union ScalarBitcode {
        constexpr ScalarBitcode() {}
        T input;
        uint64_t output;
    } data;
    data.input = scalarValue;

    uint64_t readMemAddr = 0;

    const std::map<std::string, std::string> dataTypeBitMap {
        { "half", "b16" },  { "int16_t", "b16" }, { "uint16_t", "b16" },
        { "float", "b32" }, { "int32_t", "b32" }, { "uint32_t", "b32" },
        { "bfloat16_t", "bf16" },
    };

    std::string duplicateType = dataTypeBitMap.at(dstType);
    encoding::DuplicateEncoding encoding(duplicateType, repeat, dstBlockStride, dstRepeatStride);
    GPRRegPairList gprRegPairList {
        { static_cast<uint64_t>(encoding.xd), readMemAddr },
        { static_cast<uint64_t>(encoding.xn), data.output },
        { static_cast<uint64_t>(encoding.xt), encoding.xtValue },
    };
    SPRRegPairList sprRegPairList { { "MASK0", modelFactory.GetMaskLow() }, { "MASK1", modelFactory.GetMaskHigh() } };
    modelFactory.SetGPRRegisters(gprRegPairList);
    modelFactory.SetSPRRegisters(sprRegPairList);
    modelFactory.SetInput(readMemAddr, PVMemScope::UB, dst, dstLen * sizeof(T));
    modelFactory.Run(encoding.instrValue);
    modelFactory.GetOutput(readMemAddr, PVMemScope::UB, dst, dstLen * sizeof(T));
}

#define REGISTER_VEC_DUPLICATE(INTRI, TYPE)                                                               \
    void INTRI(TYPE* dst, TYPE scalar, uint8_t repeat, uint16_t dstBlockStride, uint16_t srcBlockStride,  \
        uint8_t dstRepeatStride, uint8_t srcRepeatStride)                                                 \
    {                                                                                                     \
        ASCENDC_LOG(ASCENDC_LOG_DEBUG,                                                                    \
            "%s((__ubuf__ %s*)dst, scalar=%s, repeat=%hhu, dstBlockStride=%hu, srcBlockStride=%hu, "      \
            "dstRepeatStride=%hhu, srcRepeatStride=%hhu);",                                               \
            __func__, #TYPE, ScalarToString(scalar).c_str(), repeat, dstBlockStride, srcBlockStride,      \
            dstRepeatStride, srcRepeatStride);                                                            \
        DupCompute(#TYPE, dst, scalar, repeat, dstBlockStride, dstRepeatStride);                          \
    }

REGISTER_VEC_DUPLICATE(vector_dup, half);
REGISTER_VEC_DUPLICATE(vector_dup, int16_t);
REGISTER_VEC_DUPLICATE(vector_dup, uint16_t);
REGISTER_VEC_DUPLICATE(vector_dup, float);
REGISTER_VEC_DUPLICATE(vector_dup, int32_t);
REGISTER_VEC_DUPLICATE(vector_dup, uint32_t);
#if defined (__NPU_ARCH__) && __NPU_ARCH__ == 2201
REGISTER_VEC_DUPLICATE(vector_dup, bfloat16_t);
#endif
} // namespace AscendC
