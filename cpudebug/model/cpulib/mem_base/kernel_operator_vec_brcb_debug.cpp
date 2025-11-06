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
 * \file kernel_operator_vec_brcb_debug.cpp
 * \brief
 */
#include "kernel_utils.h"
#include "encoding/instr_encoding.h"
#include "model/model_factory.h"
#include "ascendc_log.h"

namespace AscendC {
#if defined (__NPU_ARCH__) && ((__NPU_ARCH__ == 2201) || (__NPU_ARCH__ == 3002) ||                       \
     (__NPU_ARCH__ == 3102) || (__NPU_ARCH__ == 3101) || (__NPU_ARCH__ == 5102))
template <typename T>
void BrcbCompute(const std::string& intrName, const std::string& dataType, T* dst, T* src0,
    uint8_t repeat, uint8_t dstBlockStride, uint16_t dstRepeatStride)
{
    ModelFactory& modelFactory = ModelFactory::Instance();
    modelFactory.SetSubCoreId(1);
    int maskMode = modelFactory.GetMaskMode();
    modelFactory.SetNormMaskMode();
    dstBlockStride = (dstBlockStride == 0) ? 1 : dstBlockStride;
    int c0Count = ONE_BLK_SIZE / sizeof(T);
    uint64_t src0Len = static_cast<uint64_t>(repeat) * 8;
    uint64_t dstLen = modelFactory.GetVectorExtent(repeat, dstBlockStride, dstRepeatStride, c0Count);

    uint64_t readMemAddr = 0;
    uint64_t writeMemAddr0 = readMemAddr + dstLen * sizeof(T);
    uint8_t dstRepeatStridePart0 = (dstRepeatStride & 0xff);
    uint8_t dstRepeatStridePart1 = ((dstRepeatStride >> 8) & 0xf);

    encoding::VecBrcbEncoding encoding(intrName, dataType, repeat,
        dstBlockStride, dstRepeatStridePart0, dstRepeatStridePart1);
    GPRRegPairList gprRegPairList {
        { static_cast<uint64_t>(encoding.xd), readMemAddr },
        { static_cast<uint64_t>(encoding.xn), writeMemAddr0 },
        { static_cast<uint64_t>(encoding.xt), encoding.xtValue },
    };

    modelFactory.SetGPRRegisters(gprRegPairList);
    modelFactory.SetInput(writeMemAddr0, PVMemScope::UB, src0, src0Len * sizeof(T));
    modelFactory.SetInput(readMemAddr, PVMemScope::UB, dst, dstLen * sizeof(T));
    modelFactory.Run(encoding.instrValue);
    modelFactory.GetOutput(readMemAddr, PVMemScope::UB, dst, dstLen * sizeof(T));
    if (maskMode == 1) {
        modelFactory.SetCounterMaskMode();
    }
}


#define REGISTER_VEC_GATHERB(INSTR, TYPE)                                                                      \
    void INSTR(TYPE* dst, TYPE* src0, const uint16_t dstBlockStride,                                           \
        const uint16_t dstRepeatStride, const uint8_t repeat)                                                  \
    {                                                                                                          \
        ASCENDC_LOG(ASCENDC_LOG_DEBUG,                                                                               \
            "%s((__ubuf__ %s*)dst, (__ubuf__ %s*)src0, repeat=%hhu, "                                          \
            "dstBlockStride=%hu, dstRepeatStride=%hu)",                                                      \
            __func__, #TYPE, #TYPE, repeat, dstBlockStride, dstRepeatStride);                                  \
        BrcbCompute(#INSTR, #TYPE, dst, src0, repeat, dstBlockStride, dstRepeatStride);                        \
    }

REGISTER_VEC_GATHERB(vbrcb, uint16_t)
REGISTER_VEC_GATHERB(vbrcb, uint32_t)
#endif
} // namespace AscendC
