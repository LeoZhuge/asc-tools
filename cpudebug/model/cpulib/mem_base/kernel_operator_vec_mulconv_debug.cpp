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
 * \file kernel_operator_vec_mulconv_debug.cpp
 * \brief
 */
#include "encoding/instr_encoding.h"
#include "model/model_factory.h"
#include "ascendc_log.h"

namespace AscendC {
#if defined (__NPU_ARCH__) && (__NPU_ARCH__ == 2002 || __NPU_ARCH__ == 2201)
template <typename T, typename U>
void MulconvCompute(const std::string &intrName, const std::string &outputDataType, T *dst, U *src0, U *src1,
    uint8_t repeat, uint8_t dstBlockStride, uint8_t src0BlockStride, uint8_t src1BlockStride, uint8_t dstRepeatStride,
    uint8_t src0RepeatStride, uint8_t src1RepeatStride, bool repeatStrideMode, bool strideSizeMode)
{
    ModelFactory &modelFactory = ModelFactory::Instance();
    modelFactory.SetSubCoreId(1);
    int c0CountDst = AscendCUtils::GetC0Count(sizeof(T));
    int c0CountSrc = AscendCUtils::GetC0Count(sizeof(U));
    uint64_t dstLen = modelFactory.GetVectorExtent(repeat, dstBlockStride, dstRepeatStride, c0CountDst);
    uint64_t src0Len = modelFactory.GetVectorExtent(repeat, src0BlockStride, src0RepeatStride, c0CountSrc);
    uint64_t src1Len = modelFactory.GetVectorExtent(repeat, src1BlockStride, src1RepeatStride, c0CountSrc);
    uint64_t readMemAddr = 0;
    uint64_t writeMemAddr0 = readMemAddr + dstLen * sizeof(T);
    uint64_t writeMemAddr1 = writeMemAddr0 + src0Len * sizeof(U);
#if defined (__NPU_ARCH__) && __NPU_ARCH__ == 2002
    encoding::MulconvEncoding encoding(intrName, outputDataType, repeat, dstBlockStride, src0BlockStride,
        src1BlockStride, dstRepeatStride, src0RepeatStride, src1RepeatStride, repeatStrideMode, strideSizeMode);
#elif defined (__NPU_ARCH__) && __NPU_ARCH__ == 2201
    (void)repeatStrideMode;
    (void)strideSizeMode;
    encoding::MulconvEncoding encoding(intrName, outputDataType, repeat, dstBlockStride, src0BlockStride,
        src1BlockStride, dstRepeatStride, src0RepeatStride, src1RepeatStride);
#endif
    GPRRegPairList gprRegPairList{
        { static_cast<uint64_t>(encoding.xd), readMemAddr },
        { static_cast<uint64_t>(encoding.xn), writeMemAddr0 },
        { static_cast<uint64_t>(encoding.xm), writeMemAddr1 },
        { static_cast<uint64_t>(encoding.xt), encoding.xtValue },
    };
    SPRRegPairList sprRegPairList{ { "MASK0", modelFactory.GetMaskLow() }, { "MASK1", modelFactory.GetMaskHigh() } };
    modelFactory.SetGPRRegisters(gprRegPairList);
    modelFactory.SetSPRRegisters(sprRegPairList);

    modelFactory.SetInput(writeMemAddr0, PVMemScope::UB, src0, src0Len * sizeof(U));
    modelFactory.SetInput(writeMemAddr1, PVMemScope::UB, src1, src1Len * sizeof(U));
    modelFactory.SetInput(readMemAddr, PVMemScope::UB, dst, dstLen * sizeof(T));
    modelFactory.Run(encoding.instrValue);
    modelFactory.GetOutput(readMemAddr, PVMemScope::UB, dst, dstLen * sizeof(T));
}
#endif

#if defined (__NPU_ARCH__) && __NPU_ARCH__ == 2002
#define REGISTER_VEC_MULCONV(INSTR, OUTPUT_DATATYPE, INPUT_DATATYPE)                                               \
    void INSTR(OUTPUT_DATATYPE *dst, INPUT_DATATYPE *src0, INPUT_DATATYPE *src1, uint8_t repeat,                   \
        uint8_t dstBlockStride, uint8_t src0BlockStride, uint8_t src1BlockStride, uint8_t dstRepeatStride,         \
        uint8_t src0RepeatStride, uint8_t src1RepeatStride, bool repeatStrideMode, bool strideSizeMode)             \
    {                                                                                                              \
        ASCENDC_LOG(ASCENDC_LOG_DEBUG,                                                                             \
            "%s((__ubuf__ %s*)dst, (__ubuf__ %s*)src0, (__ubuf__ half*)src1, repeat=%hu, "                         \
            "dstBlockStride=%hu, src0BlockStride=%hu, src1BlockStride=%hu, dstRepeatStride=%hu, "                  \
            "src0RepeatStride=%hu, src1RepeatStride=%hu)",                                                         \
            __func__, #OUTPUT_DATATYPE, #INPUT_DATATYPE, repeat, dstBlockStride, src0BlockStride, src1BlockStride, \
            dstRepeatStride, src0RepeatStride, src1RepeatStride);                                                  \
        MulconvCompute(#INSTR, #OUTPUT_DATATYPE, dst, src0, src1, repeat, dstBlockStride, src0BlockStride,         \
            src1BlockStride, dstRepeatStride, src0RepeatStride, src1RepeatStride, repeatStrideMode, strideSizeMode); \
    }

REGISTER_VEC_MULCONV(vmulconv_f162s8, int8_t, half)
REGISTER_VEC_MULCONV(vmulconv_f162u8, uint8_t, half)
#endif

#if defined (__NPU_ARCH__) && __NPU_ARCH__ == 2201
#define REGISTER_VEC_MULCONV(INSTR, OUTPUT_DATATYPE, INPUT_DATATYPE)                                               \
    void INSTR(OUTPUT_DATATYPE *dst, INPUT_DATATYPE *src0, INPUT_DATATYPE *src1, uint8_t repeat,                   \
        uint8_t dstBlockStride, uint8_t src0BlockStride, uint8_t src1BlockStride, uint8_t dstRepeatStride,         \
        uint8_t src0RepeatStride, uint8_t src1RepeatStride)                                                        \
    {                                                                                                              \
        ASCENDC_LOG(ASCENDC_LOG_DEBUG,                                                                             \
            "%s((__ubuf__ %s*)dst, (__ubuf__ %s*)src0, (__ubuf__ half*)src1, repeat=%hu, "                         \
            "dstBlockStride=%hu, src0BlockStride=%hu, src1BlockStride=%hu, dstRepeatStride=%hu, "                  \
            "src0RepeatStride=%hu, src1RepeatStride=%hu)",                                                         \
            __func__, #OUTPUT_DATATYPE, #INPUT_DATATYPE, repeat, dstBlockStride, src0BlockStride, src1BlockStride, \
            dstRepeatStride, src0RepeatStride, src1RepeatStride);                                                  \
        MulconvCompute(#INSTR, #OUTPUT_DATATYPE, dst, src0, src1, repeat, dstBlockStride, src0BlockStride,         \
            src1BlockStride, dstRepeatStride, src0RepeatStride, src1RepeatStride, 0, 0);                           \
    }

REGISTER_VEC_MULCONV(vmulconv_f162s8, int8_t, half)
REGISTER_VEC_MULCONV(vmulconv_f162u8, uint8_t, half)
#endif
} // namespace AscendC
