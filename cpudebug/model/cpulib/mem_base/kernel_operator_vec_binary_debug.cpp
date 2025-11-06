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
#include "kernel_utils.h"
#include "encoding/instr_encoding.h"
#include "model/model_factory.h"
#include "ascendc_log.h"

namespace AscendC {
template <typename T>
void BinaryCompute(const std::string& intrName, const std::string& dataType, T* dst, T* src0, T* src1, uint8_t repeat,
    uint16_t dstBlockStride, uint16_t src0BlockStride, uint16_t src1BlockStride, uint8_t dstRepeatStride,
    uint8_t src0RepeatStride, uint8_t src1RepeatStride)
{
    ModelFactory& modelFactory = ModelFactory::Instance();
    modelFactory.SetSubCoreId(1);

    int c0Count = ONE_BLK_SIZE / sizeof(T);
    uint64_t dstLen = modelFactory.GetVectorExtent(repeat, dstBlockStride, dstRepeatStride, c0Count);
    uint64_t src0Len = modelFactory.GetVectorExtent(repeat, src0BlockStride, src0RepeatStride, c0Count);
    uint64_t src1Len = modelFactory.GetVectorExtent(repeat, src1BlockStride, src1RepeatStride, c0Count);

    uint64_t readMemAddr = 0;
    uint64_t writeMemAddr0 = readMemAddr + dstLen * sizeof(T);
    writeMemAddr0 = (dst == src0) ? readMemAddr : writeMemAddr0;
    uint64_t writeMemAddr1 = writeMemAddr0 + src0Len * sizeof(T);
    writeMemAddr1 = (dst == src1) ? readMemAddr : writeMemAddr1;

    encoding::VecBinaryEncoding encoding(intrName, dataType, repeat, dstBlockStride, src0BlockStride, src1BlockStride,
        dstRepeatStride, src0RepeatStride, src1RepeatStride);
    GPRRegPairList gprRegPairList {
        { static_cast<uint64_t>(encoding.xd), readMemAddr },
        { static_cast<uint64_t>(encoding.xn), writeMemAddr0 },
        { static_cast<uint64_t>(encoding.xm), writeMemAddr1 },
        { static_cast<uint64_t>(encoding.xt), encoding.xtValue },
    };

    SPRRegPairList sprRegPairList { { "MASK0", modelFactory.GetMaskLow() }, { "MASK1", modelFactory.GetMaskHigh() } };
    modelFactory.SetGPRRegisters(gprRegPairList);
    modelFactory.SetSPRRegisters(sprRegPairList);
    modelFactory.SetInput(writeMemAddr0, PVMemScope::UB, src0, src0Len * sizeof(T));
    modelFactory.SetInput(writeMemAddr1, PVMemScope::UB, src1, src1Len * sizeof(T));
    modelFactory.SetInput(readMemAddr, PVMemScope::UB, dst, dstLen * sizeof(T));
    modelFactory.Run(encoding.instrValue);
    modelFactory.GetOutput(readMemAddr, PVMemScope::UB, dst, dstLen * sizeof(T));
}

#define REGISTER_VEC_BINARY(INTRI, TYPE)                                                                              \
    void INTRI(TYPE* dst, TYPE* src0, TYPE* src1, uint8_t repeat, uint8_t dstBlockStride, uint8_t src0BlockStride,    \
        uint8_t src1BlockStride, uint8_t dstRepeatStride, uint8_t src0RepeatStride, uint8_t src1RepeatStride)         \
    {                                                                                                                 \
        ASCENDC_LOG(ASCENDC_LOG_DEBUG,                                                                                \
            "%s((__ubuf__ %s*)dst, (__ubuf__ %s*)src0, (__ubuf__ %s*)src1, repeat=%hhu, "                             \
            "dstBlockStride=%hhu, src0BlockStride=%hhu, src1BlockStride=%hhu, dstRepeatStride=%hhu, "                 \
            "src0RepeatStride=%hhu, src1RepeatStride=%hhu);",                                                         \
            __func__, #TYPE, #TYPE, #TYPE, repeat, dstBlockStride, src0BlockStride, src1BlockStride, dstRepeatStride, \
            src0RepeatStride, src1RepeatStride);                                                                      \
        BinaryCompute(#INTRI, #TYPE, dst, src0, src1, repeat, dstBlockStride, src0BlockStride, src1BlockStride,       \
            dstRepeatStride, src0RepeatStride, src1RepeatStride);                                                     \
    }

template <typename T>
void BinaryComputeV200(const std::string& intrName, const std::string& dataType, T* dst, T* src0, T* src1,
    uint8_t repeat, uint16_t dstBlockStride, uint16_t src0BlockStride, uint16_t src1BlockStride,
    uint8_t dstRepeatStride, uint8_t src0RepeatStride, uint8_t src1RepeatStride,
    bool repeatStrideMode, bool strideSizeMode)
{
    ModelFactory& modelFactory = ModelFactory::Instance();
    modelFactory.SetSubCoreId(1);
 
    int c0Count = ONE_BLK_SIZE / sizeof(T);
    uint64_t dstLen = modelFactory.GetVectorExtent(repeat, dstBlockStride, dstRepeatStride, c0Count);
    uint64_t src0Len = modelFactory.GetVectorExtent(repeat, src0BlockStride, src0RepeatStride, c0Count);
    uint64_t src1Len = modelFactory.GetVectorExtent(repeat, src1BlockStride, src1RepeatStride, c0Count);
 
    uint64_t readMemAddr = 0;
    uint64_t writeMemAddr0 = readMemAddr + dstLen * sizeof(T);
    writeMemAddr0 = (dst == src0) ? readMemAddr : writeMemAddr0;
    uint64_t writeMemAddr1 = writeMemAddr0 + src0Len * sizeof(T);
    writeMemAddr1 = (dst == src1) ? readMemAddr : writeMemAddr1;
 
    encoding::VecBinaryEncoding encoding(intrName, dataType, repeat, dstBlockStride, src0BlockStride, src1BlockStride,
        dstRepeatStride, src0RepeatStride, src1RepeatStride, repeatStrideMode, strideSizeMode);
    GPRRegPairList gprRegPairList {
        { static_cast<uint64_t>(encoding.xd), readMemAddr },
        { static_cast<uint64_t>(encoding.xn), writeMemAddr0 },
        { static_cast<uint64_t>(encoding.xm), writeMemAddr1 },
        { static_cast<uint64_t>(encoding.xt), encoding.xtValue },
    };
 
    SPRRegPairList sprRegPairList { { "MASK0", modelFactory.GetMaskLow() }, { "MASK1", modelFactory.GetMaskHigh() } };
    modelFactory.SetGPRRegisters(gprRegPairList);
    modelFactory.SetSPRRegisters(sprRegPairList);
    modelFactory.SetInput(writeMemAddr0, PVMemScope::UB, src0, src0Len * sizeof(T));
    modelFactory.SetInput(writeMemAddr1, PVMemScope::UB, src1, src1Len * sizeof(T));
    modelFactory.SetInput(readMemAddr, PVMemScope::UB, dst, dstLen * sizeof(T));
    modelFactory.Run(encoding.instrValue);
    modelFactory.GetOutput(readMemAddr, PVMemScope::UB, dst, dstLen * sizeof(T));
}
 
#define REGISTER_VEC_BINARY_v200(INTRI, TYPE)                                                                         \
    void INTRI(TYPE* dst, TYPE* src0, TYPE* src1, uint8_t repeat, uint8_t dstBlockStride, uint8_t src0BlockStride,    \
        uint8_t src1BlockStride, uint8_t dstRepeatStride, uint8_t src0RepeatStride, uint8_t src1RepeatStride,         \
        bool repeatStrideMode, bool strideSizeMode)                                                                   \
    {                                                                                                                 \
        ASCENDC_LOG(ASCENDC_LOG_DEBUG,                                                                                \
            "%s((__ubuf__ %s*)dst, (__ubuf__ %s*)src0, (__ubuf__ %s*)src1, repeat=%hhu, "                             \
            "dstBlockStride=%hhu, src0BlockStride=%hhu, src1BlockStride=%hhu, dstRepeatStride=%hhu, "                 \
            "src0RepeatStride=%hhu, src1RepeatStride=%hhu);",                                                         \
            __func__, #TYPE, #TYPE, #TYPE, repeat, dstBlockStride, src0BlockStride, src1BlockStride, dstRepeatStride, \
            src0RepeatStride, src1RepeatStride);                                                                      \
        BinaryComputeV200(#INTRI, #TYPE, dst, src0, src1, repeat, dstBlockStride, src0BlockStride, src1BlockStride,  \
            dstRepeatStride, src0RepeatStride, src1RepeatStride, repeatStrideMode, strideSizeMode);                   \
    }

REGISTER_VEC_BINARY(vadd, float);
REGISTER_VEC_BINARY(vadd, half);
REGISTER_VEC_BINARY(vadd, int32_t);

REGISTER_VEC_BINARY(vsub, float);
REGISTER_VEC_BINARY(vsub, half);
REGISTER_VEC_BINARY(vsub, int32_t);

REGISTER_VEC_BINARY(vmul, float);
REGISTER_VEC_BINARY(vmul, half);
REGISTER_VEC_BINARY(vmul, int32_t);

REGISTER_VEC_BINARY(vdiv, float);
REGISTER_VEC_BINARY(vdiv, half);

REGISTER_VEC_BINARY(vmax, float);
REGISTER_VEC_BINARY(vmax, half);
REGISTER_VEC_BINARY(vmax, int32_t);

REGISTER_VEC_BINARY(vmin, float);
REGISTER_VEC_BINARY(vmin, half);
REGISTER_VEC_BINARY(vmin, int32_t);

REGISTER_VEC_BINARY(vand, int16_t);
REGISTER_VEC_BINARY(vor, int16_t);
REGISTER_VEC_BINARY(vand, uint16_t);
REGISTER_VEC_BINARY(vor, uint16_t);

#if defined (__NPU_ARCH__) && ((__NPU_ARCH__ == 2002) || (__NPU_ARCH__ == 2201) ||                       \
     (__NPU_ARCH__ == 3002) || (__NPU_ARCH__ == 3102) ||                       \
     (__NPU_ARCH__ == 3101) || (__NPU_ARCH__ == 5102))
REGISTER_VEC_BINARY(vadd, int16_t);
REGISTER_VEC_BINARY(vsub, int16_t);
REGISTER_VEC_BINARY(vmul, int16_t);
REGISTER_VEC_BINARY(vmax, int16_t);
REGISTER_VEC_BINARY(vmin, int16_t);
REGISTER_VEC_BINARY(vmadd, half);
REGISTER_VEC_BINARY(vmadd, float);
#endif

#if defined (__NPU_ARCH__) && ((__NPU_ARCH__ == 2201) || (__NPU_ARCH__ == 3002) ||                       \
     (__NPU_ARCH__ == 3102) || (__NPU_ARCH__ == 3101) || (__NPU_ARCH__ == 5102))
REGISTER_VEC_BINARY(vaddrelu, int16_t);
REGISTER_VEC_BINARY(vaddrelu, half);
REGISTER_VEC_BINARY(vaddrelu, float);
REGISTER_VEC_BINARY(vsubrelu, int16_t);
REGISTER_VEC_BINARY(vsubrelu, half);
REGISTER_VEC_BINARY(vsubrelu, float);
#endif

#if defined (__NPU_ARCH__) && __NPU_ARCH__ == 2002
REGISTER_VEC_BINARY_v200(vaddrelu, int16_t);
REGISTER_VEC_BINARY_v200(vaddrelu, half);
REGISTER_VEC_BINARY_v200(vaddrelu, float);
REGISTER_VEC_BINARY_v200(vsubrelu, int16_t);
REGISTER_VEC_BINARY_v200(vsubrelu, half);
REGISTER_VEC_BINARY_v200(vsubrelu, float);
#endif

#if defined (__NPU_ARCH__) && (__NPU_ARCH__ == 2201 || __NPU_ARCH__ == 2002)
template <typename T, typename U>
void MulAddDstCompute(const std::string& intriName, const std::string& dstType, const std::string& srcType,
    T* dst, U* src0, U* src1, uint8_t repeat,
    uint8_t dstBlockStride, uint8_t src0BlockStride, uint8_t src1BlockStride,
    uint8_t dstRepeatStride, uint8_t src0RepeatStride, uint8_t src1RepeatStride)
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
    uint64_t src0Len = modelFactory.GetVectorExtent(repeat, src0BlockStride, src0RepeatStride, c0CountSrc, srcBlockNum);
    uint64_t src1Len = modelFactory.GetVectorExtent(repeat, src1BlockStride, src1RepeatStride, c0CountSrc, srcBlockNum);

    uint64_t readMemAddr = 0;
    uint64_t writeMemAddr0 = readMemAddr + dstLen * sizeof(T);
    writeMemAddr0 = (reinterpret_cast<uint64_t>(dst) == reinterpret_cast<uint64_t>(src0)) ?
        readMemAddr : writeMemAddr0;
    uint64_t writeMemAddr1 = writeMemAddr0 + src0Len * sizeof(U);
    writeMemAddr1 = (reinterpret_cast<uint64_t>(dst) == reinterpret_cast<uint64_t>(src1)) ?
        readMemAddr : writeMemAddr1;

    encoding::VecMulAddDstEncoding encoding(intriName, dstType, srcType, repeat,
        dstBlockStride, src0BlockStride, src1BlockStride, dstRepeatStride, src0RepeatStride, src1RepeatStride);
    GPRRegPairList gprRegPairList {
        { static_cast<uint64_t>(encoding.xd), readMemAddr },
        { static_cast<uint64_t>(encoding.xn), writeMemAddr0 },
        { static_cast<uint64_t>(encoding.xm), writeMemAddr1 },
        { static_cast<uint64_t>(encoding.xt), encoding.xtValue },
    };

    SPRRegPairList sprRegPairList { { "MASK0", modelFactory.GetMaskLow() }, { "MASK1", modelFactory.GetMaskHigh() } };
    modelFactory.SetGPRRegisters(gprRegPairList);
    modelFactory.SetSPRRegisters(sprRegPairList);
    modelFactory.SetInput(writeMemAddr0, PVMemScope::UB, src0, src0Len * sizeof(U));
    modelFactory.SetInput(writeMemAddr1, PVMemScope::UB, src1, src1Len * sizeof(U));
    modelFactory.SetInput(readMemAddr, PVMemScope::UB, dst, dstLen * sizeof(T));
    modelFactory.Run(encoding.instrValue);
    modelFactory.GetOutput(readMemAddr, PVMemScope::UB, dst, dstLen * sizeof(T));
}

#define REGISTER_MUL_ADD_DST(INTRI, DST_TYPE, SRC_TYPE)                                                               \
    void INTRI(DST_TYPE* dst, SRC_TYPE* src0, SRC_TYPE* src1, uint8_t repeat,                                         \
        uint8_t dstBlockStride, uint8_t src0BlockStride, uint8_t src1BlockStride,                                     \
        uint8_t dstRepeatStride, uint8_t src0RepeatStride, uint8_t src1RepeatStride)                                  \
    {                                                                                                                 \
        ASCENDC_LOG(ASCENDC_LOG_DEBUG,                                                                                \
            "%s((__ubuf__ %s*)dst, (__ubuf__ %s*)src0, (__ubuf__ %s*)src1, repeat=%hhu, "                             \
            "dstBlockStride=%hhu, src0BlockStride=%hhu, src1BlockStride=%hhu, dstRepeatStride=%hhu, "                 \
            "src0RepeatStride=%hhu, src1RepeatStride=%hhu);",                                                         \
            __func__, #DST_TYPE, #SRC_TYPE, #SRC_TYPE, repeat, dstBlockStride, src0BlockStride, src1BlockStride,      \
            dstRepeatStride, src0RepeatStride, src1RepeatStride);                                                     \
        MulAddDstCompute(#INTRI, #DST_TYPE, #SRC_TYPE, dst, src0, src1, repeat,                                       \
            dstBlockStride, src0BlockStride, src1BlockStride, dstRepeatStride, src0RepeatStride, src1RepeatStride);   \
    }

REGISTER_MUL_ADD_DST(vmla, float, half);
REGISTER_MUL_ADD_DST(vmla, float, float);
REGISTER_MUL_ADD_DST(vmla, half, half);
REGISTER_MUL_ADD_DST(vmaddrelu, half, half);
REGISTER_MUL_ADD_DST(vmaddrelu, float, float);
#endif

#if defined (__NPU_ARCH__) && __NPU_ARCH__ == 2002
void vbi(half* dst, uint16_t* src0, half* src1, uint8_t hRepeat, bool repeatMode, uint16_t dstBlockStride,
    uint16_t vROffset, uint8_t vRepeat)
{
    ModelFactory& modelFactory = ModelFactory::Instance();
    modelFactory.SetSubCoreId(1);

    uint64_t dstByteLen = (vRepeat - 1) * vROffset * sizeof(half) +
        (DEFAULT_BLK_NUM - 1) * dstBlockStride * ONE_BLK_SIZE + ONE_BLK_SIZE;
    uint64_t src0ByteLen = hRepeat * vRepeat * ONE_BLK_SIZE;
    uint64_t src1ByteLen = 0;
    if (repeatMode) {
        src1ByteLen = sizeof(half) * DEFAULT_BLK_NUM * hRepeat * vRepeat;
    } else {
        src1ByteLen = sizeof(half) * hRepeat * vRepeat;
    }

    uint64_t src0CpuAddr = 0;
    uint64_t readMemAddr = AlignUp(modelFactory.vbiSrc0Size_ * sizeof(half), ONE_BLK_SIZE);
    uint64_t writeMemAddr0 = AlignUp(readMemAddr + dstByteLen, ONE_BLK_SIZE);
    uint64_t writeMemAddr1 = AlignUp(writeMemAddr0 + src0ByteLen, ONE_BLK_SIZE);

    encoding::VbiEncoding encoding(hRepeat, repeatMode, dstBlockStride, vROffset, vRepeat);
    GPRRegPairList gprRegPairList {
        { static_cast<uint64_t>(encoding.xd), readMemAddr },
        { static_cast<uint64_t>(encoding.xn), writeMemAddr0 },
        { static_cast<uint64_t>(encoding.xm), writeMemAddr1 },
        { static_cast<uint64_t>(encoding.xt), encoding.xtValue },
    };

    SPRRegPairList sprRegPairList { { "MASK0", modelFactory.GetMaskLow() }, { "MASK1", modelFactory.GetMaskHigh() } };
    modelFactory.SetGPRRegisters(gprRegPairList);
    modelFactory.SetSPRRegisters(sprRegPairList);
    modelFactory.SetInput(src0CpuAddr, PVMemScope::UB,
        reinterpret_cast<half*>(modelFactory.vbiSrc0Ptr_),
        modelFactory.vbiSrc0Size_ * sizeof(half));
    modelFactory.SetInput(writeMemAddr0, PVMemScope::UB, src0, src0ByteLen);
    modelFactory.SetInput(writeMemAddr1, PVMemScope::UB, src1, src1ByteLen);
    modelFactory.SetInput(readMemAddr, PVMemScope::UB, dst, dstByteLen);
    modelFactory.Run(encoding.instrValue);
    modelFactory.GetOutput(readMemAddr, PVMemScope::UB, dst, dstByteLen);
}

void vadddeqrelu(__ubuf__ half *dst, __ubuf__ int32_t *src0, __ubuf__ int32_t *src1, uint8_t repeat,
    uint8_t dstBlockStride, uint8_t src0BlockStride, uint8_t src1BlockStride, uint8_t dstRepeatStride,
    uint8_t src0RepeatStride, uint8_t src1RepeatStride, bool repeatStrideMode, bool strideSizeMode)
{
    ModelFactory &modelFactory = ModelFactory::Instance();
    modelFactory.SetSubCoreId(1);

    int32_t srcBlkCount = ONE_BLK_SIZE / sizeof(int32_t);
    int32_t dstBlkCount = ONE_BLK_SIZE / sizeof(half);
    uint64_t dstLen = modelFactory.GetVectorExtent(repeat, dstBlockStride, dstRepeatStride, dstBlkCount);
    uint64_t src0Len = modelFactory.GetVectorExtent(repeat, src0BlockStride, src0RepeatStride, srcBlkCount);
    uint64_t src1Len = modelFactory.GetVectorExtent(repeat, src1BlockStride, src1RepeatStride, srcBlkCount);

    uint64_t readMemAddr = 0;
    uint64_t writeMemAddr0 = readMemAddr + dstLen * sizeof(half);
    uint64_t writeMemAddr1 = writeMemAddr0 + src0Len * sizeof(int32_t);

    encoding::VecBinaryEncoding encoding("vadddeqrelu", "int32_t", repeat, dstBlockStride, src0BlockStride,
        src1BlockStride, dstRepeatStride, src0RepeatStride, src1RepeatStride, repeatStrideMode, strideSizeMode);
    GPRRegPairList gprRegPairList{
        { static_cast<uint64_t>(encoding.xd), readMemAddr },
        { static_cast<uint64_t>(encoding.xn), writeMemAddr0 },
        { static_cast<uint64_t>(encoding.xm), writeMemAddr1 },
        { static_cast<uint64_t>(encoding.xt), encoding.xtValue },
    };

    SPRRegPairList sprRegPairList{
        { "MASK0", modelFactory.GetMaskLow() },
        { "MASK1", modelFactory.GetMaskHigh() },
        { "DEQSCALE", modelFactory.GetSprDeqScale() },
    };
    modelFactory.SetGPRRegisters(gprRegPairList);
    modelFactory.SetSPRRegisters(sprRegPairList);
    modelFactory.SetInput(writeMemAddr0, PVMemScope::UB, src0, src0Len * sizeof(int32_t));
    modelFactory.SetInput(writeMemAddr1, PVMemScope::UB, src1, src1Len * sizeof(int32_t));
    modelFactory.SetInput(readMemAddr, PVMemScope::UB, dst, dstLen * sizeof(half));
    modelFactory.Run(encoding.instrValue);
    modelFactory.GetOutput(readMemAddr, PVMemScope::UB, dst, dstLen * sizeof(half));
}

#endif
} // namespace AscendC
