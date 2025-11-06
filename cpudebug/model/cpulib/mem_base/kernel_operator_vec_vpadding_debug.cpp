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
 * \file kernel_operator_vec_vpadding_debug.cpp
 * \brief
 */
#if defined (__NPU_ARCH__) && __NPU_ARCH__ == 2002
#include "kernel_utils.h"
#include "encoding/instr_encoding.h"
#include "model/model_factory.h"
#include "ascendc_log.h"

namespace AscendC {
template <typename T>
void VecVpaddingCompute(const std::string &intrName, const std::string &dataType, T *dst, T *src, uint8_t repeat,
    uint16_t dstBlockStride, uint16_t srcBlockStride, uint8_t dstRepeatStride, uint8_t srcRepeatStride,
    uint64_t dataTypeSize, bool repeatStrideMode, bool strideSizeMode, uint8_t padMode, bool padSide)
{
    ModelFactory& modelFactory = ModelFactory::Instance();
    modelFactory.SetSubCoreId(1);

    uint64_t dstLen = 0;
    uint64_t srcLen = 0;
    if ((repeatStrideMode == 0) && (strideSizeMode == 0)) {
        int32_t c0Count = AscendCUtils::GetC0Count(dataTypeSize);
        dstLen = modelFactory.GetVectorExtent(repeat, dstBlockStride, dstRepeatStride, c0Count);
        srcLen = modelFactory.GetVectorExtent(repeat, srcBlockStride, srcRepeatStride, c0Count, DEFAULT_BLK_NUM, true);
    }

    uint64_t readMemAddr = 0;
    uint64_t writeMemAddr = dstLen * dataTypeSize;
    encoding::VecVpaddingEncoding encoding(intrName, dataType, repeat, dstBlockStride, srcBlockStride, dstRepeatStride,
        srcRepeatStride, padMode, padSide, repeatStrideMode, strideSizeMode);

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

#define REGISTER_VEC_VPADDING(INTRI, TYPE)                                                                            \
    void INTRI(TYPE *dst, TYPE *src, uint8_t repeat, uint16_t dstBlockStride, uint16_t srcBlockStride,                \
        uint8_t dstRepeatStride, uint8_t srcRepeatStride, bool repeatStrideMode, bool strideSizeMode,                 \
        uint8_t padMode, bool padSide)                                                                                \
    {                                                                                                                 \
        ASCENDC_LOG(ASCENDC_LOG_DEBUG,                                                                                \
            "%s((__ubuf__ %s*)dst, (__ubuf__ %s*)src, repeat=%hhu, dstBlockStride=%hu, srcBlockStride=%hu, "          \
            "dstRepeatStride=%hhu, srcRepeatStride=%hhu, repeatStrideMode=%hhu, strideSizeMode=%hhu, padMode=%hhu, "  \
            "padSide=%hhu);",                                                                                         \
            __func__, #TYPE, #TYPE, repeat, dstBlockStride, srcBlockStride, dstRepeatStride, srcRepeatStride,         \
            static_cast<uint8_t>(repeatStrideMode), static_cast<uint8_t>(strideSizeMode), padMode,                    \
            static_cast<uint8_t>(padSide));                                                                           \
        VecVpaddingCompute(#INTRI, #TYPE, dst, src, repeat, dstBlockStride, srcBlockStride, dstRepeatStride,          \
            srcRepeatStride, sizeof(TYPE), repeatStrideMode, strideSizeMode, padMode, padSide);                       \
    }

REGISTER_VEC_VPADDING(vpadding, uint32_t);
REGISTER_VEC_VPADDING(vpadding, uint16_t);
} // namespace AscendC
#endif
