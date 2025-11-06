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
 * \file kernel_operator_vec_binary_debug.cpp
 * \brief
 */
#if defined (__NPU_ARCH__) && __NPU_ARCH__ == 2002
#include "kernel_utils.h"
#include "encoding/instr_encoding.h"
#include "model/model_factory.h"
#include "ascendc_log.h"

namespace AscendC {
template <typename T>
void VecCreateVecIndexCompute(const std::string &intrName, const std::string &dataType, T *dst, T src, uint8_t repeat,
    uint16_t dstBlockStride, uint8_t dstRepeatStride, bool repeatStrideMode, bool strideSizeMode)
{
    ModelFactory &modelFactory = ModelFactory::Instance();
    modelFactory.SetSubCoreId(1);

    int c0Count = ONE_BLK_SIZE / sizeof(T);
    uint64_t dstLen = modelFactory.GetVectorExtent(repeat, dstBlockStride, dstRepeatStride, c0Count);
    uint64_t readMemAddr = 0;

    encoding::VecCreateVecIndexEncoding encoding(intrName, dataType, repeat, dstBlockStride, dstRepeatStride,
        repeatStrideMode, strideSizeMode);
    GPRRegPairList gprRegPairList{
        { static_cast<uint64_t>(encoding.xd), readMemAddr },
        { static_cast<uint64_t>(encoding.xn), GetScalarBitcode(src) },
        { static_cast<uint64_t>(encoding.xt), encoding.xtValue },
    };

    SPRRegPairList sprRegPairList{ { "MASK0", modelFactory.GetMaskLow() }, { "MASK1", modelFactory.GetMaskHigh() } };
    modelFactory.SetGPRRegisters(gprRegPairList);
    modelFactory.SetSPRRegisters(sprRegPairList);
    modelFactory.SetInput(readMemAddr, PVMemScope::UB, dst, dstLen * sizeof(T));
    modelFactory.Run(encoding.instrValue);
    modelFactory.GetOutput(readMemAddr, PVMemScope::UB, dst, dstLen * sizeof(T));
}

#define REGISTER_VEC_CREATEVECINDEX(INTRI, TYPE)                                                                     \
    void INTRI(TYPE *dst, TYPE src, uint8_t repeat, uint16_t dstBlockStride, uint8_t dstRepeatStride,                \
        bool repeatStrideMode, bool strideSizeMode)                                                                  \
    {                                                                                                                \
        ASCENDC_LOG(ASCENDC_LOG_DEBUG,                                                                               \
            "%s((__ubuf__ %s*)dst, (__ubuf__ %s)src, repeat=%hhu, dstBlockStride=%hu, dstRepeatStride=%hhu, "        \
            "repeatStrideMode=%hhu, strideSizeMode=%hhu);",                                                          \
            __func__, #TYPE, #TYPE, repeat, dstBlockStride, dstRepeatStride, static_cast<uint8_t>(repeatStrideMode), \
            static_cast<uint8_t>(strideSizeMode));                                                                   \
        VecCreateVecIndexCompute(#INTRI, #TYPE, dst, src, repeat, dstBlockStride, dstRepeatStride, repeatStrideMode, \
            strideSizeMode);                                                                                         \
    }

REGISTER_VEC_CREATEVECINDEX(vci, float);
REGISTER_VEC_CREATEVECINDEX(vci, half);
} // namespace AscendC
#endif
