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
 * \file kernel_operator_vec_gather_mask_debug.cpp
 * \brief
 */
#include "encoding/instr_encoding.h"
#include "model/model_factory.h"
#include "ascendc_log.h"

namespace AscendC {
#if defined (__NPU_ARCH__) && ((__NPU_ARCH__ == 2201) || (__NPU_ARCH__ == 3002) ||                       \
     (__NPU_ARCH__ == 3102) || (__NPU_ARCH__ == 3101) || (__NPU_ARCH__ == 5102))

template <typename T>
void VecReduce2ComputeCCE(std::string dtype, T* dst, T* src0, T* src1, uint16_t repeatTimes, uint8_t src0BlockStride,
    uint8_t src1Pattern, uint16_t src0RepeatStride, uint8_t src1RepeatStride)
{
    ModelFactory& modelFactory = ModelFactory::Instance();
    modelFactory.SetSubCoreId(1);

    uint64_t src0Len = 0;
    uint64_t src1Len = 0;

    // dont need to calculate dst length, directly get dst length from RSVD_CNT after instruction pv runned
    bool isNormalMode = modelFactory.GetMaskMode() == 0;
    bool isPatternMode = src1Pattern != 0;

    // reducev2 element processed is fixed (128/B16)(64/B32) on normal mode, or vector mask for counter mode.
    int elementProcessPerRep = isNormalMode ? ONE_REPEAT_BYTE_SIZE / sizeof(T) : modelFactory.GetMaskLow();

    if (!isPatternMode) {
        // Compare masks stored at [Xm] in one single iteration must be continuous in UB, and ignored if it's pattern
        // mode.
        src1Len = ONE_BLK_SIZE * (repeatTimes - 1) * src1RepeatStride + elementProcessPerRep;
    }
    src0Len = ONE_BLK_SIZE * ((repeatTimes - 1) * src0RepeatStride + (elementProcessPerRep - 1) * src0BlockStride) +
        elementProcessPerRep * sizeof(T);

    uint64_t writeMemAddr0 = 0;
    uint64_t writeMemAddr1 = AlignUp(src0Len, ONE_BLK_SIZE);
    uint64_t readMemAddr = writeMemAddr1 + AlignUp(src1Len, ONE_BLK_SIZE);

    encoding::Vreducev2Encoding encoding(dtype, src0BlockStride, src1Pattern, repeatTimes, src0RepeatStride,
        src1RepeatStride);

    GPRRegPairList gprRegPairList {
        { static_cast<uint64_t>(encoding.xd), readMemAddr },
        { static_cast<uint64_t>(encoding.xn), writeMemAddr0 },
        { static_cast<uint64_t>(encoding.xm), writeMemAddr1 },
        { static_cast<uint64_t>(encoding.xt), encoding.xtValue },
    };
    SPRRegPairList sprRegPairList {
        { "MASK0", modelFactory.GetMaskLow() },
        { "MASK1", modelFactory.GetMaskHigh() },
    };

    modelFactory.SetGPRRegisters(gprRegPairList);
    modelFactory.SetSPRRegisters(sprRegPairList);
    modelFactory.SetInput(writeMemAddr0, PVMemScope::UB, src0, src0Len * sizeof(T));
    if (src1Len > 0) {
        modelFactory.SetInput(writeMemAddr1, PVMemScope::UB, src1, src1Len * sizeof(T));
    }
    modelFactory.Run(encoding.instrValue);

    // The destination vector must be continuous in UB, so get dst length from RSVD_CNT after pv runned
    uint64_t rsvdCnt = 0;
    AscendC::ModelFactory::Instance().GetSPRRegister("RSVD_CNT", &rsvdCnt);
    modelFactory.GetOutput(readMemAddr, PVMemScope::UB, dst, rsvdCnt * sizeof(T));
}

#define VECREDUCEV2CCE(TYPE)                                                                                      \
    void vreducev2(TYPE* dst, TYPE* src0, TYPE* src1, uint16_t repeatTimes, uint8_t src0BlockStride,              \
        uint8_t src1Pattern, uint16_t src0RepeatStride, uint8_t src1RepeatStride)                                 \
    {                                                                                                             \
        ASCENDC_LOG(ASCENDC_LOG_DEBUG,                                                                            \
            "%s((__ubuf__ %s*)dst, (__ubuf__ %s*)src0, (__ubuf__ %s*)src1, repeat=%hu, "                          \
            "src0Blockstride=%hhu, src1Patten=%hhu, src0RepeatStride=%hu, "                                       \
            "src1RepeatStride=%hhu);",                                                                            \
            __func__, #TYPE, #TYPE, #TYPE, repeatTimes, src0BlockStride, src1Pattern, src0RepeatStride,           \
            src1RepeatStride);                                                                                    \
        VecReduce2ComputeCCE(#TYPE, dst, src0, src1, repeatTimes, src0BlockStride, src1Pattern, src0RepeatStride, \
            src1RepeatStride);                                                                                    \
    }

VECREDUCEV2CCE(uint16_t);
VECREDUCEV2CCE(uint32_t);
#elif defined (__NPU_ARCH__) && __NPU_ARCH__ == 2002
template <typename T>
void VecReduceComputeCCE(std::string dtype, T* dst, T* src0, T* src1, uint16_t repeatTimes, uint8_t src0BlockStride,
    uint8_t src1Pattern, uint16_t src0RepeatStride, uint8_t src1RepeatStride)
{
    ModelFactory& modelFactory = ModelFactory::Instance();
    modelFactory.SetSubCoreId(1);

    uint64_t src0Len = 0;
    uint64_t src1Len = 0;
    int32_t c0Count = AscendCUtils::GetC0Count(sizeof(T));

    src0Len = modelFactory.GetVectorExtent(repeatTimes, src0BlockStride, src0RepeatStride, c0Count);
    src1Len = modelFactory.GetVectorExtent(repeatTimes, DEFAULT_BLK_STRIDE, src1RepeatStride,
        c0Count); // Compare masks stored at [Xm] in one single iteration must be continuous in UB

    uint64_t writeMemAddr0 = 0;
    uint64_t writeMemAddr1 = DivCeil(src0Len, c0Count) * c0Count * sizeof(T);
    uint64_t readMemAddr = writeMemAddr1 + DivCeil(src1Len, c0Count) * c0Count * sizeof(T);

    encoding::VreduceEncoding encoding(dtype, repeatTimes, src0BlockStride, src1Pattern, src0RepeatStride,
        src1RepeatStride);
    GPRRegPairList gprRegPairList {
        { static_cast<uint64_t>(encoding.xd), readMemAddr },
        { static_cast<uint64_t>(encoding.xn), writeMemAddr0 },
        { static_cast<uint64_t>(encoding.xm), writeMemAddr1 },
        { static_cast<uint64_t>(encoding.xt), encoding.xtValue },
    };
    SPRRegPairList sprRegPairList {
        { "MASK0", modelFactory.GetMaskLow() },
        { "MASK1", modelFactory.GetMaskHigh() },
    };

    modelFactory.SetGPRRegisters(gprRegPairList);
    modelFactory.SetSPRRegisters(sprRegPairList);
    modelFactory.SetInput(writeMemAddr0, PVMemScope::UB, src0, src0Len * sizeof(T));
    modelFactory.SetInput(writeMemAddr1, PVMemScope::UB, src1, src1Len * sizeof(T));
    modelFactory.Run(encoding.instrValue);

    // The destination vector must be continuous in UB, so get dst length from RSVD_CNT after pv runned
    uint64_t rsvdCnt = 0;
    AscendC::ModelFactory::Instance().GetSPRRegister("RSVD_CNT", &rsvdCnt);
    modelFactory.GetOutput(readMemAddr, PVMemScope::UB, dst, rsvdCnt * sizeof(T));
}

#define VECREDUCECCE(TYPE)                                                                                       \
    void vreduce(TYPE* dst, TYPE* src0, TYPE* src1, uint8_t repeatTimes, uint8_t dstBlockStride,                 \
        uint8_t src0BlockStride, uint8_t src1Pattern, uint8_t dstRepeatStride, uint8_t src0RepeatStride,         \
        uint8_t src1RepeatStride)                                                                                \
    {                                                                                                            \
        ASCENDC_LOG(ASCENDC_LOG_DEBUG,                                                                           \
            "%s((__ubuf__ %s*)dst, (__ubuf__ %s*)src0, (__ubuf__ %s*)src1, repeat=%hu, "                         \
            "src0Blockstride=%hhu, src1Patten=%hhu, src0RepeatStride=%hu, "                                      \
            "src1RepeatStride=%hhu);",                                                                           \
            __func__, #TYPE, #TYPE, #TYPE, repeatTimes, src0BlockStride, src1Pattern, src0RepeatStride,          \
            src1RepeatStride);                                                                                   \
        (void)dstBlockStride;                                                                                    \
        (void)dstRepeatStride;                                                                                   \
        VecReduceComputeCCE(#TYPE, dst, src0, src1, repeatTimes, src0BlockStride, src1Pattern, src0RepeatStride, \
            src1RepeatStride);                                                                                   \
    }

VECREDUCECCE(uint16_t);
VECREDUCECCE(uint32_t);
#endif
} // namespace AscendC
