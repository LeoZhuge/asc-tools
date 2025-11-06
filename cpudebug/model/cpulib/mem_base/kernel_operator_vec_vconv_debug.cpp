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
 * \file kernel_operator_vec_vconv_debug.cpp
 * \brief
 */
#include "kernel_utils.h"
#include "encoding/instr_encoding.h"
#include "model/model_factory.h"
#include "ascendc_log.h"

namespace AscendC {
const std::set<std::string> SPECIAL_VCONV_SET {
    "deqs162b8",
    "vdeqs162b8",
    "deqs162b8h",
    "deqs162b8l",
    "vdeqs162b8h",
    "vdeqs162b8l",
};
const std::string INT4 = "s4";

/* ***********************************************************************************************************
 * *************************************************Cast******************************************************
 * ********************************************************************************************************** */

void CalByteLen(uint8_t repeat, uint16_t dstBlockStride, uint16_t srcBlockStride, uint8_t dstRepeatStride,
    uint8_t srcRepeatStride, uint32_t dstByteSize, uint32_t srcByteSize, bool repeatStrideMode,
    bool strideSizeMode, uint64_t& dstByteLen, uint64_t& srcByteLen)
{
    ModelFactory& modelFactory = ModelFactory::Instance();
    if (!(repeatStrideMode || strideSizeMode)) {
        // dst src type could be different, calculate c0count and blocknum respectively
        uint16_t dstBlockNum = DEFAULT_BLK_NUM;
        uint16_t srcBlockNum = DEFAULT_BLK_NUM;
        if (dstByteSize > srcByteSize) {
            srcBlockNum /= (dstByteSize / srcByteSize);
        } else if (dstByteSize < srcByteSize) {
            dstBlockNum /= (srcByteSize / dstByteSize);
        }
        dstByteLen = modelFactory.GetVectorExtent(repeat, dstBlockStride, dstRepeatStride,
            AscendCUtils::GetC0Count(dstByteSize), dstBlockNum) *
            dstByteSize;
        srcByteLen = modelFactory.GetVectorExtent(repeat, srcBlockStride, srcRepeatStride,
            AscendCUtils::GetC0Count(srcByteSize), srcBlockNum) *
            srcByteSize;
    }
}

void VconvComputeCCE(std::string convTypeStr, void *dst, void *src, uint8_t repeat,
    uint16_t dstBlockStride, uint16_t srcBlockStride, uint8_t dstRepeatStride, uint8_t srcRepeatStride,
    uint32_t dstByteSize, uint32_t srcByteSize, bool repeatStrideMode = false, bool strideSizeMode = false,
    bool halfBlock = false)
{
    ModelFactory& modelFactory = ModelFactory::Instance();
    modelFactory.SetSubCoreId(1);
    constexpr uint32_t deqAlignOffset = 5;
    constexpr uint32_t defaultDeqScaleLen = 128;
    constexpr uint32_t doubleFactor = 2;
    uint64_t dstByteLen = 0;
    uint64_t srcByteLen = 0;
    CalByteLen(repeat, dstBlockStride, srcBlockStride, dstRepeatStride, srcRepeatStride, dstByteSize, srcByteSize,
        repeatStrideMode, strideSizeMode, dstByteLen, srcByteLen);

    if (SPECIAL_VCONV_SET.find(convTypeStr) != SPECIAL_VCONV_SET.cend()) {
        dstByteLen *= doubleFactor;
    }

    uint64_t readMemAddr = 0;
    uint64_t writeMemAddr = dstByteLen;
    writeMemAddr = AlignUp(writeMemAddr, ONE_BLK_SIZE);
    uint64_t vdeqMemAddr = writeMemAddr + srcByteLen;
    vdeqMemAddr = AlignUp(vdeqMemAddr, ONE_BLK_SIZE);
    encoding::VconvEncoding encoding(convTypeStr, repeat, dstBlockStride, srcBlockStride, dstRepeatStride,
        srcRepeatStride, static_cast<uint8_t>(repeatStrideMode), static_cast<uint8_t>(strideSizeMode),
        static_cast<uint8_t>(halfBlock));
    GPRRegPairList gprRegPairList {
        { static_cast<uint64_t>(encoding.xd), readMemAddr },
        { static_cast<uint64_t>(encoding.xn), writeMemAddr },
        { static_cast<uint64_t>(encoding.xt), encoding.xtValue },
    };
    uint64_t deqScale = 0;
    if (g_isVdeq) {
        deqScale = vdeqMemAddr >> deqAlignOffset;
    } else {
        deqScale = modelFactory.GetSprDeqScale();
    }
    SPRRegPairList sprRegPairList {
        { "MASK0", modelFactory.GetMaskLow() },
        { "MASK1", modelFactory.GetMaskHigh() },
        { "DEQSCALE", deqScale },
    };

    modelFactory.SetGPRRegisters(gprRegPairList);
    modelFactory.SetSPRRegisters(sprRegPairList);
    modelFactory.SetInput(writeMemAddr, PVMemScope::UB, src, srcByteLen);
    modelFactory.SetInput(readMemAddr, PVMemScope::UB, dst, dstByteLen);
    if (g_isVdeq) {
        modelFactory.SetInput(vdeqMemAddr, PVMemScope::UB,
            reinterpret_cast<void*>(modelFactory.GetSprDeqScale()), defaultDeqScaleLen);
    }
    modelFactory.Run(encoding.instrValue);
    modelFactory.GetOutput(readMemAddr, PVMemScope::UB, dst, dstByteLen);
}

void VconvS4ComputeCCE(std::string convTypeStr, void* dst, void* src, uint8_t repeat, uint16_t dstBlockStride,
    uint16_t srcBlockStride, uint8_t dstRepeatStride, uint8_t srcRepeatStride, uint32_t dstByteSize,
    uint32_t srcByteSize, bool repeatStrideMode = false, bool strideSizeMode = false)
{
    ModelFactory& modelFactory = ModelFactory::Instance();
    modelFactory.SetSubCoreId(1);

    uint64_t dstByteLen = 0;
    uint64_t srcByteLen = 0;
    uint32_t int4Size = 2;
    uint32_t dstPos = 4;
    if (!(repeatStrideMode || strideSizeMode)) {
        // dst src type could be different, calculate c0count and blocknum respectively
        uint16_t dstBlockNum = DEFAULT_BLK_NUM;
        uint16_t srcBlockNum = DEFAULT_BLK_NUM;
        if (convTypeStr.substr(0, int4Size) == INT4) {
            srcBlockNum = DEFAULT_BLK_NUM / (dstByteSize * INT4_TWO);
            dstByteLen = modelFactory.GetVectorExtent(repeat, dstBlockStride, dstRepeatStride,
                AscendCUtils::GetC0Count(dstByteSize), dstBlockNum) * dstByteSize;
            srcByteLen = modelFactory.GetVectorExtent(repeat, srcBlockStride, srcRepeatStride,
                AscendCUtils::GetC0Size() * INT4_TWO, srcBlockNum) / INT4_TWO;
        } else if (convTypeStr.substr(dstPos, int4Size) == INT4) {
            dstBlockNum = DEFAULT_BLK_NUM / (srcByteSize * INT4_TWO);
            dstByteLen = modelFactory.GetVectorExtent(repeat, dstBlockStride, dstRepeatStride,
                AscendCUtils::GetC0Size() * INT4_TWO, dstBlockNum) / INT4_TWO;
            srcByteLen = modelFactory.GetVectorExtent(repeat, srcBlockStride, srcRepeatStride,
                AscendCUtils::GetC0Count(srcByteSize), srcBlockNum) * srcByteSize;
        }
    }

    uint64_t readMemAddr = 0;
    uint64_t writeMemAddr = dstByteLen;
    encoding::VconvEncoding encoding(convTypeStr, repeat, dstBlockStride, srcBlockStride, dstRepeatStride,
        srcRepeatStride, static_cast<uint8_t>(repeatStrideMode), static_cast<uint8_t>(strideSizeMode),
        static_cast<uint8_t>(false));
    GPRRegPairList gprRegPairList {
        { static_cast<uint64_t>(encoding.xd), readMemAddr },
        { static_cast<uint64_t>(encoding.xn), writeMemAddr },
        { static_cast<uint64_t>(encoding.xt), encoding.xtValue },
    };
    SPRRegPairList sprRegPairList{
        {"MASK0", modelFactory.GetMaskLow()},
        {"MASK1", modelFactory.GetMaskHigh()},
    };

    modelFactory.SetGPRRegisters(gprRegPairList);
    modelFactory.SetSPRRegisters(sprRegPairList);
    modelFactory.SetInput(writeMemAddr, PVMemScope::UB, src, srcByteLen);
    modelFactory.SetInput(readMemAddr, PVMemScope::UB, dst, dstByteLen);
    modelFactory.Run(encoding.instrValue);
    modelFactory.GetOutput(readMemAddr, PVMemScope::UB, dst, dstByteLen);
}

#if defined (__NPU_ARCH__) && __NPU_ARCH__ == 2002
void VcbdComputeCCE(std::string vcbdTypeStr, void* dst, void* src, uint8_t repeat, uint16_t dstBlockStride,
    uint16_t srcBlockStride, uint8_t dstRepeatStride, uint8_t srcRepeatStride, uint32_t dstByteSize,
    uint32_t srcByteSize, bool repeatStrideMode = false, bool strideSizeMode = false)
{
    ModelFactory& modelFactory = ModelFactory::Instance();
    modelFactory.SetSubCoreId(1);

    uint64_t dstByteLen = 0;
    uint64_t srcByteLen = 0;
    CalByteLen(repeat, dstBlockStride, srcBlockStride, dstRepeatStride, srcRepeatStride, dstByteSize, srcByteSize,
        repeatStrideMode, strideSizeMode, dstByteLen, srcByteLen);
    uint64_t readMemAddr = 0;
    uint64_t writeMemAddr = dstByteLen;
    encoding::VcbdEncoding encoding(vcbdTypeStr, repeat, dstBlockStride, srcBlockStride, dstRepeatStride,
        srcRepeatStride, static_cast<uint8_t>(repeatStrideMode), static_cast<uint8_t>(strideSizeMode));
    GPRRegPairList gprRegPairList {
        { static_cast<uint64_t>(encoding.xd), readMemAddr },
        { static_cast<uint64_t>(encoding.xn), writeMemAddr },
        { static_cast<uint64_t>(encoding.xt), encoding.xtValue },
    };
    SPRRegPairList sprRegPairList {
        { "MASK0", modelFactory.GetMaskLow() },
        { "MASK1", modelFactory.GetMaskHigh() },
    };

    modelFactory.SetGPRRegisters(gprRegPairList);
    modelFactory.SetSPRRegisters(sprRegPairList);
    modelFactory.SetInput(writeMemAddr, PVMemScope::UB, src, srcByteLen);
    modelFactory.SetInput(readMemAddr, PVMemScope::UB, dst, dstByteLen);
    modelFactory.Run(encoding.instrValue);
    modelFactory.GetOutput(readMemAddr, PVMemScope::UB, dst, dstByteLen);
}
#endif

#define REGISTER_VCONV_WITHOUT_STRIDE_UNIT(CONVSTR, DST_TYPE, SRC_TYPE)                                                \
    void vconv_##CONVSTR(DST_TYPE* dst, SRC_TYPE* src, uint8_t repeat, uint16_t dstBlockStride,                        \
        uint16_t srcBlockStride, uint8_t dstRepeatStride, uint8_t srcRepeatStride)                                     \
    {                                                                                                                  \
        ASCENDC_LOG(ASCENDC_LOG_DEBUG,                                                                                 \
            "%s((__ubuf__ %s*)dst, (__ubuf__ %s*)src, repeat=%hhu, dstBlockStride=%hu, srcBlockStride=%hu, "           \
            "dstRepeatStride=%hhu, srcRepeatStride=%hhu)",                                                             \
            __func__, #DST_TYPE, #SRC_TYPE, repeat, dstBlockStride, srcBlockStride, dstRepeatStride, srcRepeatStride); \
        VconvComputeCCE(#CONVSTR, dst, src, repeat, dstBlockStride, srcBlockStride, dstRepeatStride, srcRepeatStride,  \
            sizeof(DST_TYPE), sizeof(SRC_TYPE));                                                                       \
    }

#define REGISTER_VCONV_WITH_STRIDE_UNIT(CONVSTR, DST_TYPE, SRC_TYPE)                                                  \
    void vconv_##CONVSTR(DST_TYPE* dst, SRC_TYPE* src, uint8_t repeat, uint16_t dstBlockStride,                       \
        uint16_t srcBlockStride, uint8_t dstRepeatStride, uint8_t srcRepeatStride, bool repeatStrideMode,             \
        bool strideSizeMode)                                                                                          \
    {                                                                                                                 \
        ASCENDC_LOG(ASCENDC_LOG_DEBUG,                                                                                \
            "%s((__ubuf__ %s*)dst, (__ubuf__ %s*)src, repeat=%hhu, dstBlockStride=%hu, srcBlockStride=%hu, "          \
            "dstRepeatStride=%hhu, srcRepeatStride=%hhu, repeatStrideMode=%hhu, strideSizeMode=%hhu)",                \
            __func__, #DST_TYPE, #SRC_TYPE, repeat, dstBlockStride, srcBlockStride, dstRepeatStride, srcRepeatStride, \
            static_cast<uint8_t>(repeatStrideMode), static_cast<uint8_t>(strideSizeMode));                            \
        VconvComputeCCE(#CONVSTR, dst, src, repeat, dstBlockStride, srcBlockStride, dstRepeatStride, srcRepeatStride, \
            sizeof(DST_TYPE), sizeof(SRC_TYPE), repeatStrideMode, strideSizeMode);                                    \
    }

#define REGISTER_VCONV_WITH_STRIDE_UNIT_AND_HALF_BLOCK(CONVSTR, DST_TYPE, SRC_TYPE)                                    \
    void vconv_##CONVSTR(DST_TYPE* dst, SRC_TYPE* src, uint8_t repeat, uint16_t dstBlockStride,                        \
        uint16_t srcBlockStride, uint8_t dstRepeatStride, uint8_t srcRepeatStride, bool repeatStrideMode,              \
        bool strideSizeMode, bool halfBlock)                                                                           \
    {                                                                                                                  \
        ASCENDC_LOG(ASCENDC_LOG_DEBUG,                                                                                 \
            "%s((__ubuf__ %s*)dst, (__ubuf__ %s*)src, repeat=%hhu, dstBlockStride=%hu, srcBlockStride=%hu, "           \
            "dstRepeatStride=%hhu, srcRepeatStride=%hhu, repeatStrideMode=%hhu, strideSizeMode=%hhu, halfBlock=%hhu)", \
            __func__, #DST_TYPE, #SRC_TYPE, repeat, dstBlockStride, srcBlockStride, dstRepeatStride, srcRepeatStride,  \
            static_cast<uint8_t>(repeatStrideMode), static_cast<uint8_t>(strideSizeMode),                              \
            static_cast<uint8_t>(halfBlock));                                                                          \
        VconvComputeCCE(#CONVSTR, dst, src, repeat, dstBlockStride, srcBlockStride, dstRepeatStride, srcRepeatStride,  \
            sizeof(DST_TYPE), sizeof(SRC_TYPE), repeatStrideMode, strideSizeMode, halfBlock);                          \
    }

#define REGISTER_VCONV_UINT16_WITHOUT_STRIDE_UNIT(CONVSTR, DST_TYPE, SRC_TYPE)                                         \
    void vconv_##CONVSTR(DST_TYPE* dst, SRC_TYPE* src, uint8_t repeat, uint16_t dstBlockStride,                        \
        uint16_t srcBlockStride, uint16_t dstRepeatStride, uint16_t srcRepeatStride)                                   \
    {                                                                                                                  \
        ASCENDC_LOG(ASCENDC_LOG_DEBUG,                                                                                 \
            "%s((__ubuf__ %s*)dst, (__ubuf__ %s*)src, repeat=%hhu, dstBlockStride=%hu, srcBlockStride=%hu, "           \
            "dstRepeatStride=%hu, srcRepeatStride=%hu)",                                                               \
            __func__, #DST_TYPE, #SRC_TYPE, repeat, dstBlockStride, srcBlockStride, dstRepeatStride, srcRepeatStride); \
        VconvComputeCCE(#CONVSTR, dst, src, repeat, dstBlockStride, srcBlockStride, dstRepeatStride, srcRepeatStride,  \
            sizeof(DST_TYPE), sizeof(SRC_TYPE));                                                                       \
    }

#define REGISTER_VCONV_F162S4_WITHOUT_STRIDE_UNIT(CONVSTR)                                                             \
    void vconv_##CONVSTR(void* dst, half* src, uint8_t repeat, uint16_t dstBlockStride,                                \
        uint16_t srcBlockStride, uint16_t dstRepeatStride, uint16_t srcRepeatStride)                                   \
    {                                                                                                                  \
        ASCENDC_LOG(ASCENDC_LOG_DEBUG,                                                                                 \
            "%s((__ubuf__ void*)dst, (__ubuf__ half*)src, repeat=%hhu, dstBlockStride=%hu, srcBlockStride=%hu, "       \
            "dstRepeatStride=%hu, srcRepeatStride=%hu)",                                                               \
            __func__, repeat, dstBlockStride, srcBlockStride, dstRepeatStride, srcRepeatStride);                       \
        VconvS4ComputeCCE(#CONVSTR, dst, src, repeat, dstBlockStride, srcBlockStride, dstRepeatStride,                 \
            srcRepeatStride, INT4_TWO, sizeof(half));                                                                  \
    }

#define REGISTER_VCONV_S42F16_WITHOUT_STRIDE_UNIT(CONVSTR)                                                             \
    void vconv_##CONVSTR(half* dst, void* src, uint8_t repeat, uint16_t dstBlockStride,                                \
        uint16_t srcBlockStride, uint8_t dstRepeatStride, uint8_t srcRepeatStride)                                     \
    {                                                                                                                  \
        ASCENDC_LOG(ASCENDC_LOG_DEBUG,                                                                                 \
            "%s((__ubuf__ half*)dst, (__ubuf__ void*)src, repeat=%hhu, dstBlockStride=%hu, srcBlockStride=%hu, "       \
            "dstRepeatStride=%hhu, srcRepeatStride=%hhu)",                                                             \
            __func__, repeat, dstBlockStride, srcBlockStride, dstRepeatStride, srcRepeatStride);                       \
        VconvS4ComputeCCE(#CONVSTR, dst, src, repeat, dstBlockStride, srcBlockStride, dstRepeatStride,                 \
            srcRepeatStride, sizeof(half), INT4_TWO);                                                                  \
    }

#define REGISTER_VCONV_F162S4_WITHOUT_STRIDE_UNIT_M200(CONVSTR)                                                        \
    void vconv_##CONVSTR(void* dst, half* src, uint8_t repeat, uint16_t dstBlockStride,                                \
        uint16_t srcBlockStride, uint8_t dstRepeatStride, uint8_t srcRepeatStride, bool repeatStrideMode,              \
        bool strideSizeMode)                                                                                           \
    {                                                                                                                  \
        ASCENDC_LOG(ASCENDC_LOG_DEBUG,                                                                                 \
            "%s((__ubuf__ void*)dst, (__ubuf__ half*)src, repeat=%hhu, dstBlockStride=%hu, srcBlockStride=%hu, "       \
            "dstRepeatStride=%hhu, srcRepeatStride=%hhu)",                                                             \
            __func__, repeat, dstBlockStride, srcBlockStride, dstRepeatStride, srcRepeatStride);                       \
        VconvS4ComputeCCE(#CONVSTR, dst, src, repeat, dstBlockStride, srcBlockStride, dstRepeatStride,                 \
            srcRepeatStride, INT4_TWO, sizeof(half), repeatStrideMode, strideSizeMode);                                \
    }

#define REGISTER_VCBD_WITH_STRIDE_UNIT(CONVSTR, DST_TYPE, SRC_TYPE)                                                   \
    void vcbd_##CONVSTR(DST_TYPE* dst, SRC_TYPE* src, uint8_t repeat, uint16_t dstBlockStride,                        \
        uint16_t srcBlockStride, uint8_t dstRepeatStride, uint8_t srcRepeatStride, bool repeatStrideMode,             \
        bool strideSizeMode)                                                                                          \
    {                                                                                                                 \
        ASCENDC_LOG(ASCENDC_LOG_DEBUG,                                                                                \
            "%s((__ubuf__ %s*)dst, (__ubuf__ %s*)src, repeat=%hhu, dstBlockStride=%hu, srcBlockStride=%hu, "          \
            "dstRepeatStride=%hhu, srcRepeatStride=%hhu, repeatStrideMode=%hhu, strideSizeMode=%hhu)",                \
            __func__, #DST_TYPE, #SRC_TYPE, repeat, dstBlockStride, srcBlockStride, dstRepeatStride, srcRepeatStride, \
            static_cast<uint8_t>(repeatStrideMode), static_cast<uint8_t>(strideSizeMode));                            \
        VcbdComputeCCE(#CONVSTR, dst, src, repeat, dstBlockStride, srcBlockStride, dstRepeatStride, srcRepeatStride,  \
            sizeof(DST_TYPE), sizeof(SRC_TYPE), repeatStrideMode, strideSizeMode);                                    \
    }

// v100/v200/v220 common
#if defined (__NPU_ARCH__) && (__NPU_ARCH__ == 1001 || __NPU_ARCH__ == 2002 || __NPU_ARCH__ == 2201)
REGISTER_VCONV_WITHOUT_STRIDE_UNIT(deq, half, int32_t);
REGISTER_VCONV_WITHOUT_STRIDE_UNIT(f162f32, float, half);
REGISTER_VCONV_WITHOUT_STRIDE_UNIT(f162s32a, int32_t, half);
REGISTER_VCONV_WITHOUT_STRIDE_UNIT(f162s32c, int32_t, half);
REGISTER_VCONV_WITHOUT_STRIDE_UNIT(f162s32f, int32_t, half);
REGISTER_VCONV_WITHOUT_STRIDE_UNIT(f162s32r, int32_t, half);
REGISTER_VCONV_WITHOUT_STRIDE_UNIT(f162s32z, int32_t, half);
REGISTER_VCONV_WITHOUT_STRIDE_UNIT(f162s8, int8_t, half);
REGISTER_VCONV_WITHOUT_STRIDE_UNIT(f162s8a, int8_t, half);
REGISTER_VCONV_WITHOUT_STRIDE_UNIT(f162s8c, int8_t, half);
REGISTER_VCONV_WITHOUT_STRIDE_UNIT(f162s8f, int8_t, half);
REGISTER_VCONV_WITHOUT_STRIDE_UNIT(f162s8z, int8_t, half);
REGISTER_VCONV_WITHOUT_STRIDE_UNIT(f162u8, uint8_t, half);
REGISTER_VCONV_WITHOUT_STRIDE_UNIT(f162u8a, uint8_t, half);
REGISTER_VCONV_WITHOUT_STRIDE_UNIT(f162u8c, uint8_t, half);
REGISTER_VCONV_WITHOUT_STRIDE_UNIT(f162u8f, uint8_t, half);
REGISTER_VCONV_WITHOUT_STRIDE_UNIT(f162u8z, uint8_t, half);
REGISTER_VCONV_WITHOUT_STRIDE_UNIT(f322f16, half, float);
REGISTER_VCONV_WITHOUT_STRIDE_UNIT(f322f16o, half, float);
REGISTER_VCONV_WITHOUT_STRIDE_UNIT(f322s16r, int16_t, float);
REGISTER_VCONV_WITHOUT_STRIDE_UNIT(f322s16z, int16_t, float);
REGISTER_VCONV_WITHOUT_STRIDE_UNIT(f322s32a, int32_t, float);
REGISTER_VCONV_WITHOUT_STRIDE_UNIT(f322s32c, int32_t, float);
REGISTER_VCONV_WITHOUT_STRIDE_UNIT(f322s32f, int32_t, float);
REGISTER_VCONV_WITHOUT_STRIDE_UNIT(f322s32r, int32_t, float);
REGISTER_VCONV_WITHOUT_STRIDE_UNIT(f322s32z, int32_t, float);
REGISTER_VCONV_WITHOUT_STRIDE_UNIT(s162f32, float, int16_t);
REGISTER_VCONV_WITHOUT_STRIDE_UNIT(s322f32, float, int32_t);
REGISTER_VCONV_WITHOUT_STRIDE_UNIT(s82f16, half, int8_t);
REGISTER_VCONV_WITHOUT_STRIDE_UNIT(u82f16, half, uint8_t);
#endif

#if defined (__NPU_ARCH__) && __NPU_ARCH__ == 1001
REGISTER_VCONV_WITHOUT_STRIDE_UNIT(f162s16r, int16_t, half);
REGISTER_VCONV_WITHOUT_STRIDE_UNIT(s162f16, half, int16_t);
#endif

#if defined (__NPU_ARCH__) && __NPU_ARCH__ == 2002
REGISTER_VCONV_WITH_STRIDE_UNIT(deq, half, int32_t);
REGISTER_VCONV_WITH_STRIDE_UNIT(f162f32, float, half);
REGISTER_VCONV_WITH_STRIDE_UNIT(f162s16r, int16_t, half);
REGISTER_VCONV_WITH_STRIDE_UNIT(f162s32a, int32_t, half);
REGISTER_VCONV_WITH_STRIDE_UNIT(f162s32c, int32_t, half);
REGISTER_VCONV_WITH_STRIDE_UNIT(f162s32f, int32_t, half);
REGISTER_VCONV_WITH_STRIDE_UNIT(f162s32r, int32_t, half);
REGISTER_VCONV_WITH_STRIDE_UNIT(f162s32z, int32_t, half);
REGISTER_VCONV_WITH_STRIDE_UNIT(f162s8, int8_t, half);
REGISTER_VCONV_WITH_STRIDE_UNIT(f162s8a, int8_t, half);
REGISTER_VCONV_WITH_STRIDE_UNIT(f162s8c, int8_t, half);
REGISTER_VCONV_WITH_STRIDE_UNIT(f162s8f, int8_t, half);
REGISTER_VCONV_WITH_STRIDE_UNIT(f162s8z, int8_t, half);
REGISTER_VCONV_WITH_STRIDE_UNIT(f162u8, uint8_t, half);
REGISTER_VCONV_WITH_STRIDE_UNIT(f162u8a, uint8_t, half);
REGISTER_VCONV_WITH_STRIDE_UNIT(f162u8c, uint8_t, half);
REGISTER_VCONV_WITH_STRIDE_UNIT(f162u8f, uint8_t, half);
REGISTER_VCONV_WITH_STRIDE_UNIT(f162u8z, uint8_t, half);
REGISTER_VCONV_WITH_STRIDE_UNIT(f322f16, half, float);
REGISTER_VCONV_WITH_STRIDE_UNIT(f322f16o, half, float);
REGISTER_VCONV_WITH_STRIDE_UNIT(f322s16r, int16_t, float);
REGISTER_VCONV_WITH_STRIDE_UNIT(f322s16z, int16_t, float);
REGISTER_VCONV_WITH_STRIDE_UNIT(f322s32a, int32_t, float);
REGISTER_VCONV_WITH_STRIDE_UNIT(f322s32c, int32_t, float);
REGISTER_VCONV_WITH_STRIDE_UNIT(f322s32f, int32_t, float);
REGISTER_VCONV_WITH_STRIDE_UNIT(f322s32r, int32_t, float);
REGISTER_VCONV_WITH_STRIDE_UNIT(f322s32z, int32_t, float);
REGISTER_VCONV_WITH_STRIDE_UNIT(s162f16, half, int16_t);
REGISTER_VCONV_WITH_STRIDE_UNIT(s162f32, float, int16_t);
REGISTER_VCONV_WITH_STRIDE_UNIT(s322f32, float, int32_t);
REGISTER_VCONV_WITH_STRIDE_UNIT(s82f16, half, int8_t);
REGISTER_VCONV_WITH_STRIDE_UNIT(u82f16, half, uint8_t);

REGISTER_VCONV_F162S4_WITHOUT_STRIDE_UNIT_M200(f162s4);

REGISTER_VCBD_WITH_STRIDE_UNIT(s322s16, int16_t, int32_t);

REGISTER_VCONV_WITH_STRIDE_UNIT_AND_HALF_BLOCK(f162s16r, int16_t, half);
REGISTER_VCONV_WITH_STRIDE_UNIT_AND_HALF_BLOCK(deqs162b8, uint8_t, int16_t);
REGISTER_VCONV_WITH_STRIDE_UNIT_AND_HALF_BLOCK(vdeqs162b8, uint8_t, int16_t);
REGISTER_VCONV_WITH_STRIDE_UNIT_AND_HALF_BLOCK(deqs162b8, int8_t, int16_t);
REGISTER_VCONV_WITH_STRIDE_UNIT_AND_HALF_BLOCK(vdeqs162b8, int8_t, int16_t);
REGISTER_VCONV_WITH_STRIDE_UNIT_AND_HALF_BLOCK(s162f16, half, int16_t);
#endif

#if defined (__NPU_ARCH__) && __NPU_ARCH__ == 2201
REGISTER_VCONV_WITHOUT_STRIDE_UNIT(s322f32a, float, int32_t);
REGISTER_VCONV_WITHOUT_STRIDE_UNIT(s322f32c, float, int32_t);
REGISTER_VCONV_WITHOUT_STRIDE_UNIT(s322f32f, float, int32_t);
REGISTER_VCONV_WITHOUT_STRIDE_UNIT(s322f32r, float, int32_t);
REGISTER_VCONV_WITHOUT_STRIDE_UNIT(s322f32z, float, int32_t);
REGISTER_VCONV_WITHOUT_STRIDE_UNIT(deqs162b8h, int8_t, int16_t);
REGISTER_VCONV_WITHOUT_STRIDE_UNIT(deqs162b8h, uint8_t, int16_t);
REGISTER_VCONV_WITHOUT_STRIDE_UNIT(deqs162b8l, int8_t, int16_t);
REGISTER_VCONV_WITHOUT_STRIDE_UNIT(deqs162b8l, uint8_t, int16_t);
REGISTER_VCONV_WITHOUT_STRIDE_UNIT(vdeqs162b8h, int8_t, int16_t);
REGISTER_VCONV_WITHOUT_STRIDE_UNIT(vdeqs162b8h, uint8_t, int16_t);
REGISTER_VCONV_WITHOUT_STRIDE_UNIT(vdeqs162b8l, int8_t, int16_t);
REGISTER_VCONV_WITHOUT_STRIDE_UNIT(vdeqs162b8l, uint8_t, int16_t);
REGISTER_VCONV_S42F16_WITHOUT_STRIDE_UNIT(s42f16);

REGISTER_VCONV_UINT16_WITHOUT_STRIDE_UNIT(f162s8r, int8_t, half);
REGISTER_VCONV_UINT16_WITHOUT_STRIDE_UNIT(f162u8r, uint8_t, half);
REGISTER_VCONV_UINT16_WITHOUT_STRIDE_UNIT(f322f16a, half, float);
REGISTER_VCONV_UINT16_WITHOUT_STRIDE_UNIT(f322f16c, half, float);
REGISTER_VCONV_UINT16_WITHOUT_STRIDE_UNIT(f322f16f, half, float);
REGISTER_VCONV_UINT16_WITHOUT_STRIDE_UNIT(f322f16r, half, float);
REGISTER_VCONV_UINT16_WITHOUT_STRIDE_UNIT(f322f16z, half, float);
REGISTER_VCONV_UINT16_WITHOUT_STRIDE_UNIT(f322s16a, int16_t, float);
REGISTER_VCONV_UINT16_WITHOUT_STRIDE_UNIT(f322s16c, int16_t, float);
REGISTER_VCONV_UINT16_WITHOUT_STRIDE_UNIT(f322s16f, int16_t, float);
REGISTER_VCONV_UINT16_WITHOUT_STRIDE_UNIT(f322s16r, int16_t, float);
REGISTER_VCONV_UINT16_WITHOUT_STRIDE_UNIT(f322s16z, int16_t, float);
REGISTER_VCONV_UINT16_WITHOUT_STRIDE_UNIT(f322s32a, int32_t, float);
REGISTER_VCONV_UINT16_WITHOUT_STRIDE_UNIT(f322s32c, int32_t, float);
REGISTER_VCONV_UINT16_WITHOUT_STRIDE_UNIT(f322s32f, int32_t, float);
REGISTER_VCONV_UINT16_WITHOUT_STRIDE_UNIT(f322s32r, int32_t, float);
REGISTER_VCONV_UINT16_WITHOUT_STRIDE_UNIT(f322s32z, int32_t, float);
REGISTER_VCONV_UINT16_WITHOUT_STRIDE_UNIT(s162f16, half, int16_t);
REGISTER_VCONV_UINT16_WITHOUT_STRIDE_UNIT(s162f16a, half, int16_t);
REGISTER_VCONV_UINT16_WITHOUT_STRIDE_UNIT(s162f16c, half, int16_t);
REGISTER_VCONV_UINT16_WITHOUT_STRIDE_UNIT(s162f16f, half, int16_t);
REGISTER_VCONV_UINT16_WITHOUT_STRIDE_UNIT(s162f16r, half, int16_t);
REGISTER_VCONV_UINT16_WITHOUT_STRIDE_UNIT(s162f16z, half, int16_t);
REGISTER_VCONV_UINT16_WITHOUT_STRIDE_UNIT(s162f32, float, int16_t);
REGISTER_VCONV_UINT16_WITHOUT_STRIDE_UNIT(s322f32, float, int32_t);
REGISTER_VCONV_UINT16_WITHOUT_STRIDE_UNIT(s322f32a, float, int32_t);
REGISTER_VCONV_UINT16_WITHOUT_STRIDE_UNIT(s322f32c, float, int32_t);
REGISTER_VCONV_UINT16_WITHOUT_STRIDE_UNIT(s322f32f, float, int32_t);
REGISTER_VCONV_UINT16_WITHOUT_STRIDE_UNIT(s322f32r, float, int32_t);
REGISTER_VCONV_UINT16_WITHOUT_STRIDE_UNIT(s322f32z, float, int32_t);
REGISTER_VCONV_UINT16_WITHOUT_STRIDE_UNIT(s82f16, half, int8_t);
REGISTER_VCONV_UINT16_WITHOUT_STRIDE_UNIT(u82f16, half, uint8_t);
REGISTER_VCONV_UINT16_WITHOUT_STRIDE_UNIT(f322f32a, float, float);
REGISTER_VCONV_UINT16_WITHOUT_STRIDE_UNIT(f322f32c, float, float);
REGISTER_VCONV_UINT16_WITHOUT_STRIDE_UNIT(f322f32f, float, float);
REGISTER_VCONV_UINT16_WITHOUT_STRIDE_UNIT(f322f32r, float, float);
REGISTER_VCONV_UINT16_WITHOUT_STRIDE_UNIT(f322f32z, float, float);
REGISTER_VCONV_UINT16_WITHOUT_STRIDE_UNIT(f322bf16a, bfloat16_t, float);
REGISTER_VCONV_UINT16_WITHOUT_STRIDE_UNIT(f322bf16c, bfloat16_t, float);
REGISTER_VCONV_UINT16_WITHOUT_STRIDE_UNIT(f322bf16f, bfloat16_t, float);
REGISTER_VCONV_UINT16_WITHOUT_STRIDE_UNIT(f322bf16r, bfloat16_t, float);
REGISTER_VCONV_UINT16_WITHOUT_STRIDE_UNIT(f322bf16z, bfloat16_t, float);
REGISTER_VCONV_UINT16_WITHOUT_STRIDE_UNIT(f322s64a, int64_t, float);
REGISTER_VCONV_UINT16_WITHOUT_STRIDE_UNIT(f322s64c, int64_t, float);
REGISTER_VCONV_UINT16_WITHOUT_STRIDE_UNIT(f322s64f, int64_t, float);
REGISTER_VCONV_UINT16_WITHOUT_STRIDE_UNIT(f322s64r, int64_t, float);
REGISTER_VCONV_UINT16_WITHOUT_STRIDE_UNIT(f322s64z, int64_t, float);
REGISTER_VCONV_UINT16_WITHOUT_STRIDE_UNIT(bf162f32, float, bfloat16_t);
REGISTER_VCONV_UINT16_WITHOUT_STRIDE_UNIT(bf162s32a, int32_t, bfloat16_t);
REGISTER_VCONV_UINT16_WITHOUT_STRIDE_UNIT(bf162s32c, int32_t, bfloat16_t);
REGISTER_VCONV_UINT16_WITHOUT_STRIDE_UNIT(bf162s32f, int32_t, bfloat16_t);
REGISTER_VCONV_UINT16_WITHOUT_STRIDE_UNIT(bf162s32r, int32_t, bfloat16_t);
REGISTER_VCONV_UINT16_WITHOUT_STRIDE_UNIT(bf162s32z, int32_t, bfloat16_t);
REGISTER_VCONV_UINT16_WITHOUT_STRIDE_UNIT(f162s16a, int16_t, half);
REGISTER_VCONV_UINT16_WITHOUT_STRIDE_UNIT(f162s16c, int16_t, half);
REGISTER_VCONV_UINT16_WITHOUT_STRIDE_UNIT(f162s16f, int16_t, half);
REGISTER_VCONV_UINT16_WITHOUT_STRIDE_UNIT(f162s16r, int16_t, half);
REGISTER_VCONV_UINT16_WITHOUT_STRIDE_UNIT(f162s16z, int16_t, half);
REGISTER_VCONV_UINT16_WITHOUT_STRIDE_UNIT(s322s16, int16_t, int32_t);
REGISTER_VCONV_UINT16_WITHOUT_STRIDE_UNIT(s322s64, int64_t, int32_t);
REGISTER_VCONV_UINT16_WITHOUT_STRIDE_UNIT(s642f32a, float, int64_t);
REGISTER_VCONV_UINT16_WITHOUT_STRIDE_UNIT(s642f32c, float, int64_t);
REGISTER_VCONV_UINT16_WITHOUT_STRIDE_UNIT(s642f32f, float, int64_t);
REGISTER_VCONV_UINT16_WITHOUT_STRIDE_UNIT(s642f32r, float, int64_t);
REGISTER_VCONV_UINT16_WITHOUT_STRIDE_UNIT(s642f32z, float, int64_t);
REGISTER_VCONV_UINT16_WITHOUT_STRIDE_UNIT(s642s32, int32_t, int64_t);
REGISTER_VCONV_F162S4_WITHOUT_STRIDE_UNIT(f162s4);
REGISTER_VCONV_F162S4_WITHOUT_STRIDE_UNIT(f162s4a);
REGISTER_VCONV_F162S4_WITHOUT_STRIDE_UNIT(f162s4c);
REGISTER_VCONV_F162S4_WITHOUT_STRIDE_UNIT(f162s4f);
REGISTER_VCONV_F162S4_WITHOUT_STRIDE_UNIT(f162s4r);
REGISTER_VCONV_F162S4_WITHOUT_STRIDE_UNIT(f162s4z);
#endif

#if defined (__NPU_ARCH__) && (__NPU_ARCH__ == 2201 || __NPU_ARCH__ == 2002)
template <typename T1, typename T2>
void BinaryCastCompute(const std::string& intrName, T1* dst, T2* src0, T2* src1, uint8_t repeat,
    uint16_t dstBlockStride, uint16_t src0BlockStride, uint16_t src1BlockStride, uint8_t dstRepeatStride,
    uint8_t src0RepeatStride, uint8_t src1RepeatStride, bool repeatStrideMode, bool strideSizeMode, bool h = false)
{
    ModelFactory& modelFactory = ModelFactory::Instance();
    modelFactory.SetSubCoreId(1);

    uint64_t dstByteLen = 0;
    uint64_t src0ByteLen = 0;
    uint64_t src1ByteLen = 0;
    uint16_t dstBlockNum = DEFAULT_BLK_NUM;
    uint16_t srcBlockNum = DEFAULT_BLK_NUM;
    if constexpr (sizeof(T1) > sizeof(T2)) {
        srcBlockNum /= (sizeof(T1) / sizeof(T2));
    } else if constexpr (sizeof(T1) < sizeof(T2)) {
        dstBlockNum /= (sizeof(T2) / sizeof(T1));
    }
    dstByteLen = modelFactory.GetVectorExtent(repeat, dstBlockStride, dstRepeatStride,
        AscendCUtils::GetC0Count(sizeof(T1)), dstBlockNum) * sizeof(T1);
    src0ByteLen = modelFactory.GetVectorExtent(repeat, src0BlockStride, src0RepeatStride,
        AscendCUtils::GetC0Count(sizeof(T2)), srcBlockNum) * sizeof(T2);
    src1ByteLen = modelFactory.GetVectorExtent(repeat, src1BlockStride, src1RepeatStride,
        AscendCUtils::GetC0Count(sizeof(T2)), srcBlockNum) * sizeof(T2);

    uint64_t readMemAddr = 0;
    uint64_t writeMemAddr0 = dstByteLen;
    uint64_t writeMemAddr1 = writeMemAddr0 + src0ByteLen;
    // substr intrName to get "vsubreluconv" which is its 0-11 digit
    std::string newIntrName = intrName.substr(0, 12);
    // substr intrName to get dataType
    std::string dataType = intrName.substr(13);
#if defined (__NPU_ARCH__) && __NPU_ARCH__ == 2002
    encoding::VecBinaryCastEncoding encoding(newIntrName, dataType, repeat, dstBlockStride, src0BlockStride,
        src1BlockStride, dstRepeatStride, src0RepeatStride, src1RepeatStride, repeatStrideMode, strideSizeMode, h);
#elif defined (__NPU_ARCH__) && __NPU_ARCH__ == 2201
    (void)repeatStrideMode;
    (void)strideSizeMode;
    encoding::VecBinaryCastEncoding encoding(newIntrName, dataType, repeat, dstBlockStride, src0BlockStride,
        src1BlockStride, dstRepeatStride, src0RepeatStride, src1RepeatStride, h);
#endif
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
    modelFactory.SetInput(writeMemAddr0, PVMemScope::UB, src0, src0ByteLen);
    modelFactory.SetInput(writeMemAddr1, PVMemScope::UB, src1, src1ByteLen);
    modelFactory.SetInput(readMemAddr, PVMemScope::UB, dst, dstByteLen);
    modelFactory.Run(encoding.instrValue);
    modelFactory.GetOutput(readMemAddr, PVMemScope::UB, dst, dstByteLen);
}
#endif

#if defined (__NPU_ARCH__) && __NPU_ARCH__ == 2201
#define REGISTER_VEC_BINARY_CAST(INTRI, DST_TYPE, SRC_TYPE)                                                           \
    void INTRI(DST_TYPE* dst, SRC_TYPE* src0, SRC_TYPE* src1, uint8_t repeat, uint8_t dstBlockStride,                 \
    uint8_t src0BlockStride, uint8_t src1BlockStride, uint8_t dstRepeatStride, uint8_t src0RepeatStride,              \
    uint8_t src1RepeatStride, bool h)                                                                                 \
    {                                                                                                                 \
        ASCENDC_LOG(ASCENDC_LOG_DEBUG,                                                                                \
            "%s((__ubuf__ %s*)dst, (__ubuf__ %s*)src0, (__ubuf__ %s*)src1, repeat=%hhu, "                             \
            "dstBlockStride=%hhu, src0BlockStride=%hhu, src1BlockStride=%hhu, dstRepeatStride=%hhu, "                 \
            "src0RepeatStride=%hhu, src1RepeatStride=%hhu, h=%hhu);",                                                 \
            __func__, #DST_TYPE, #SRC_TYPE, #SRC_TYPE, repeat, dstBlockStride, src0BlockStride, src1BlockStride,      \
            dstRepeatStride, src0RepeatStride, src1RepeatStride, static_cast<uint8_t>(h));                            \
        BinaryCastCompute(#INTRI, dst, src0, src1, repeat, dstBlockStride, src0BlockStride, src1BlockStride,          \
            dstRepeatStride, src0RepeatStride, src1RepeatStride, 0, 0, h);                                            \
    }
#endif

#if defined (__NPU_ARCH__) && __NPU_ARCH__ == 2002
#define REGISTER_VEC_BINARY_CAST(INTRI, DST_TYPE, SRC_TYPE)                                                      \
    void INTRI(DST_TYPE* dst, SRC_TYPE* src0, SRC_TYPE* src1, uint8_t repeat, uint8_t dstBlockStride,            \
        uint8_t src0BlockStride, uint8_t src1BlockStride, uint8_t dstRepeatStride, uint8_t src0RepeatStride,     \
        uint8_t src1RepeatStride, bool repeatStrideMode, bool strideSizeMode, bool h)                            \
    {                                                                                                            \
        ASCENDC_LOG(ASCENDC_LOG_DEBUG,                                                                           \
            "%s((__ubuf__ %s*)dst, (__ubuf__ %s*)src0, (__ubuf__ %s*)src1, repeat=%hhu, "                        \
            "dstBlockStride=%hhu, src0BlockStride=%hhu, src1BlockStride=%hhu, dstRepeatStride=%hhu, "            \
            "src0RepeatStride=%hhu, src1RepeatStride=%hhu, h=%hhu);",                                            \
            __func__, #DST_TYPE, #SRC_TYPE, #SRC_TYPE, repeat, dstBlockStride, src0BlockStride, src1BlockStride, \
            dstRepeatStride, src0RepeatStride, src1RepeatStride, static_cast<uint8_t>(h));                       \
        BinaryCastCompute(#INTRI, dst, src0, src1, repeat, dstBlockStride, src0BlockStride, src1BlockStride,     \
            dstRepeatStride, src0RepeatStride, src1RepeatStride, repeatStrideMode, strideSizeMode, h);           \
    }
#endif

#if defined (__NPU_ARCH__) && (__NPU_ARCH__ == 2201 || __NPU_ARCH__ == 2002)
REGISTER_VEC_BINARY_CAST(vsubreluconv_f162s8, int8_t, half);
REGISTER_VEC_BINARY_CAST(vsubreluconv_f322f16, half, float);
REGISTER_VEC_BINARY_CAST(vsubreluconv_s162s8, int8_t, int16_t);
REGISTER_VEC_BINARY_CAST(vaddreluconv_f162s8, int8_t, half);
REGISTER_VEC_BINARY_CAST(vaddreluconv_f322f16, half, float);
REGISTER_VEC_BINARY_CAST(vaddreluconv_s162s8, int8_t, int16_t);
#endif

} // namespace AscendC
