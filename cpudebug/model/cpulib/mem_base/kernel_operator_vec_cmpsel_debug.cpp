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
 * \file kernel_operator_vec_cmpsel_debug.cpp
 * \brief
 */
#include "kernel_utils.h"
#include "encoding/instr_encoding.h"
#include "model/model_factory.h"
#include "ascendc_log.h"

namespace AscendC {
/* ***************************************************************************************
 * ************************************** Compare ****************************************
 * ************************************************************************************** */
const std::map<std::string, uint32_t> CMP_MODE_MAP {
    { "eq", 0b000 }, { "ne", 0b001 }, { "lt", 0b010 }, { "gt", 0b011 }, { "ge", 0b100 }, { "le", 0b101 },
};

const std::map<std::string, uint32_t> CMP_DATA_TYPE_MAP {
    { "half", 0 },
    { "float", 1 },
    { "int32_t", 2 }
};

void VcmpvComputeCCE(std::string dataTypeStr, std::string cmpModeStr, void* dst, void* src0, void* src1, uint8_t repeat,
    uint8_t dstBlockStride, uint8_t src0BlockStride, uint8_t src1BlockStride, uint8_t dstRepeatStride,
    uint8_t src0RepeatStride, uint8_t src1RepeatStride, uint32_t dstTypeSize, uint32_t srcTypeSize)
{
    (void)(dstTypeSize);
    ASSERT((srcTypeSize > 0) && "Invalid src datatype size!");
    ModelFactory& modelFactory = ModelFactory::Instance();
    modelFactory.SetSubCoreId(1);
    uint64_t dstByteLen = repeat * ONE_REPEAT_BYTE_SIZE / srcTypeSize / ONE_BYTE_BIT_SIZE;
    uint64_t src0ByteLen = (repeat - 1) * src0RepeatStride * DEFAULT_C0_SIZE +
        src0BlockStride * DEFAULT_BLK_NUM * DEFAULT_C0_SIZE;
    uint64_t src1ByteLen = (repeat - 1) * src1RepeatStride * DEFAULT_C0_SIZE +
        src1BlockStride * DEFAULT_BLK_NUM * DEFAULT_C0_SIZE;

    uint32_t conditionOp = CMP_MODE_MAP.at(cmpModeStr);
    uint32_t dataType = CMP_DATA_TYPE_MAP.at(dataTypeStr);
    uint64_t readMemAddr = 0;
    uint64_t writeMemAddr0 = readMemAddr + dstByteLen;
    writeMemAddr0 = DivCeil(writeMemAddr0, DEFAULT_C0_SIZE) * DEFAULT_C0_SIZE;
    uint64_t writeMemAddr1 = writeMemAddr0 + src0ByteLen;
    writeMemAddr1 = DivCeil(writeMemAddr1, DEFAULT_C0_SIZE) * DEFAULT_C0_SIZE;
    encoding::VcmpvEncoding encoding(dataType, conditionOp, repeat, dstBlockStride, src0BlockStride, src1BlockStride,
        dstRepeatStride, src0RepeatStride, src1RepeatStride);
    GPRRegPairList gprRegPairList {
        { static_cast<uint64_t>(encoding.xd), readMemAddr },
        { static_cast<uint64_t>(encoding.xn), writeMemAddr0 },
        { static_cast<uint64_t>(encoding.xm), writeMemAddr1 },
        { static_cast<uint64_t>(encoding.xt), encoding.xtValue },
    };

    modelFactory.SetGPRRegisters(gprRegPairList);
    modelFactory.SetInput(writeMemAddr0, PVMemScope::UB, src0, src0ByteLen);
    modelFactory.SetInput(writeMemAddr1, PVMemScope::UB, src1, src1ByteLen);
    modelFactory.SetInput(readMemAddr, PVMemScope::UB, dst, dstByteLen);
    modelFactory.Run(encoding.instrValue);
    modelFactory.GetOutput(readMemAddr, PVMemScope::UB, dst, dstByteLen);
}

#define REGISTER_VCMPV(SRC_TYPE, CMP_MODE)                                                                             \
    void vcmpv_##CMP_MODE(__ubuf__ uint8_t* dst, __ubuf__ SRC_TYPE* src0, __ubuf__ SRC_TYPE* src1, uint8_t repeat,     \
        uint8_t dstBlockStride, uint8_t src0BlockStride, uint8_t src1BlockStride, uint8_t dstRepeatStride,             \
        uint8_t src0RepeatStride, uint8_t src1RepeatStride)                                                            \
    {                                                                                                                  \
        ASCENDC_LOG(ASCENDC_LOG_DEBUG,                                                                                 \
            "%s((__ubuf__ uint8_t*)dst, (__ubuf__ %s*)src0, (__ubuf__ %s*)src1, repeat=%hhu, "                         \
            "dstBlockStride=%hhu, src0BlockStride=%hhu, src1BlockStride=%hhu, dstRepeatStride=%hhu, "                  \
            "src0RepeatStride=%hhu, src1RepeatStride=%hhu)",                                                           \
            __func__, #SRC_TYPE, #SRC_TYPE, repeat, dstBlockStride, src0BlockStride, src1BlockStride, dstRepeatStride, \
            src0RepeatStride, src1RepeatStride);                                                                       \
        VcmpvComputeCCE(#SRC_TYPE, #CMP_MODE, static_cast<void*>(dst), static_cast<void*>(src0),                       \
            static_cast<void*>(src1), repeat, dstBlockStride, src0BlockStride, src1BlockStride, dstRepeatStride,       \
            src0RepeatStride, src1RepeatStride, sizeof(uint8_t), sizeof(SRC_TYPE));                                    \
    }
REGISTER_VCMPV(half, eq);
REGISTER_VCMPV(float, eq);
REGISTER_VCMPV(half, ge);
REGISTER_VCMPV(float, ge);
REGISTER_VCMPV(half, gt);
REGISTER_VCMPV(float, gt);
REGISTER_VCMPV(half, le);
REGISTER_VCMPV(float, le);
REGISTER_VCMPV(half, lt);
REGISTER_VCMPV(float, lt);
REGISTER_VCMPV(half, ne);
REGISTER_VCMPV(float, ne);
#if defined (__NPU_ARCH__) && __NPU_ARCH__ == 2201
    REGISTER_VCMPV(int32_t, eq);
#endif

#if defined (__NPU_ARCH__) && ((__NPU_ARCH__ == 2002) || (__NPU_ARCH__ == 2201) ||                       \
     (__NPU_ARCH__ == 3002) || (__NPU_ARCH__ == 3102) ||                       \
     (__NPU_ARCH__ == 3101) || (__NPU_ARCH__ == 5102))
void VcmpComputeCCE(std::string dataTypeStr, std::string cmpModeStr, void* src0, void* src1, uint8_t repeat,
    uint8_t dstBlockStride, uint8_t src0BlockStride, uint8_t src1BlockStride, uint8_t dstRepeatStride,
    uint8_t src0RepeatStride, uint8_t src1RepeatStride, uint32_t srcTypeSize)
{
    ASSERT((srcTypeSize > 0) && "Invalid src datatype size!");
    ModelFactory& modelFactory = ModelFactory::Instance();
    modelFactory.SetSubCoreId(1);
    uint64_t src0ByteLen = src0BlockStride * DEFAULT_BLK_NUM * DEFAULT_C0_SIZE;
    uint64_t src1ByteLen = src1BlockStride * DEFAULT_BLK_NUM * DEFAULT_C0_SIZE;

    uint32_t conditionOp = CMP_MODE_MAP.at(cmpModeStr);
    uint64_t writeMemAddr0 = 0;
    uint64_t writeMemAddr1 = writeMemAddr0 + src0ByteLen;
    writeMemAddr1 = DivCeil(writeMemAddr1, DEFAULT_C0_SIZE) * DEFAULT_C0_SIZE;
    uint64_t cmpmask0 = 0;
    uint64_t cmpmask1 = 0;
    encoding::VcmpEncoding encoding(dataTypeStr, conditionOp, repeat, dstBlockStride, src0BlockStride, src1BlockStride,
        dstRepeatStride, src0RepeatStride, src1RepeatStride);
    GPRRegPairList gprRegPairList {
        { static_cast<uint64_t>(encoding.xn), writeMemAddr0 },
        { static_cast<uint64_t>(encoding.xm), writeMemAddr1 },
        { static_cast<uint64_t>(encoding.xt), encoding.xtValue },
    };
    SPRRegPairList sprRegPairList { { "MASK0", modelFactory.GetMaskLow() }, { "MASK1", modelFactory.GetMaskHigh() } };
    modelFactory.SetGPRRegisters(gprRegPairList);
    modelFactory.SetSPRRegisters(sprRegPairList);
    modelFactory.SetInput(writeMemAddr0, PVMemScope::UB, src0, src0ByteLen);
    modelFactory.SetInput(writeMemAddr1, PVMemScope::UB, src1, src1ByteLen);
    modelFactory.Run(encoding.instrValue);
    modelFactory.GetSPRRegister("CMPMASK0", &cmpmask0);
    modelFactory.GetSPRRegister("CMPMASK1", &cmpmask1);
    modelFactory.SetCmpMaskLow(cmpmask0);
    modelFactory.SetCmpMaskHigh(cmpmask1);
}

#define REGISTER_VCMP(SRC_TYPE, CMP_MODE)                                                                              \
    void vcmp_##CMP_MODE(__ubuf__ SRC_TYPE* src0, __ubuf__ SRC_TYPE* src1, uint8_t repeat,                             \
        uint8_t dstBlockStride, uint8_t src0BlockStride, uint8_t src1BlockStride, uint8_t dstRepeatStride,             \
        uint8_t src0RepeatStride, uint8_t src1RepeatStride)                                                            \
    {                                                                                                                  \
        ASCENDC_LOG(ASCENDC_LOG_DEBUG,                                                                                 \
            "%s((__ubuf__ %s*)src0, (__ubuf__ %s*)src1, repeat=%hhu, "                                                 \
            "dstBlockStride=%hhu, src0BlockStride=%hhu, src1BlockStride=%hhu, dstRepeatStride=%hhu, "                  \
            "src0RepeatStride=%hhu, src1RepeatStride=%hhu)",                                                           \
            __func__, #SRC_TYPE, #SRC_TYPE, repeat, dstBlockStride, src0BlockStride, src1BlockStride, dstRepeatStride, \
            src0RepeatStride, src1RepeatStride);                                                                       \
        VcmpComputeCCE(#SRC_TYPE, #CMP_MODE, static_cast<void*>(src0),                                                 \
            static_cast<void*>(src1), repeat, dstBlockStride, src0BlockStride, src1BlockStride, dstRepeatStride,       \
            src0RepeatStride, src1RepeatStride, sizeof(SRC_TYPE));                                                     \
    }

REGISTER_VCMP(half, eq);
REGISTER_VCMP(float, eq);
REGISTER_VCMP(half, ge);
REGISTER_VCMP(float, ge);
REGISTER_VCMP(half, gt);
REGISTER_VCMP(float, gt);
REGISTER_VCMP(half, le);
REGISTER_VCMP(float, le);
REGISTER_VCMP(half, lt);
REGISTER_VCMP(float, lt);
REGISTER_VCMP(half, ne);
REGISTER_VCMP(float, ne);
#endif

/* ***************************************************************************************
 * *********************************** CompareScalar *************************************
 * ************************************************************************************** */
#if defined (__NPU_ARCH__) && ((__NPU_ARCH__ == 2002) || (__NPU_ARCH__ == 2201) ||                       \
     (__NPU_ARCH__ == 3002) || (__NPU_ARCH__ == 3102) ||                       \
     (__NPU_ARCH__ == 3101) || (__NPU_ARCH__ == 5102))
template <typename T>
void VcmpvsComputeCCE(std::string dataTypeStr, std::string cmpModeStr, void* dst, void* src0, T src1, uint8_t repeat,
    uint16_t dstBlockStride, uint16_t srcBlockStride, uint16_t dstRepeatStride, uint16_t srcRepeatStride,
    uint32_t dstTypeSize, uint32_t srcTypeSize)
{
    (void)(dstTypeSize);
    ASSERT((srcTypeSize > 0) && "Invalid src datatype size!");
    ModelFactory& modelFactory = ModelFactory::Instance();
    modelFactory.SetSubCoreId(1);
    uint64_t dstByteLen = repeat * ONE_REPEAT_BYTE_SIZE / srcTypeSize / ONE_BYTE_BIT_SIZE;
    uint64_t srcByteLen = (repeat - 1) * srcRepeatStride * DEFAULT_C0_SIZE +
        srcBlockStride * DEFAULT_BLK_NUM * DEFAULT_C0_SIZE;
    uint32_t conditionOp = CMP_MODE_MAP.at(cmpModeStr);
    uint32_t dataType = CMP_DATA_TYPE_MAP.at(dataTypeStr);
    encoding::VcmpvsEncoding encoding(dataType, conditionOp, repeat, dstBlockStride, srcBlockStride,
        dstRepeatStride, srcRepeatStride);
    uint64_t readMemAddr = 0;
    uint64_t writeMemAddr0 = readMemAddr + dstByteLen;
    writeMemAddr0 = DivCeil(writeMemAddr0, DEFAULT_C0_SIZE) * DEFAULT_C0_SIZE;
    GPRRegPairList gprRegPairList {
        { static_cast<uint64_t>(encoding.xd), readMemAddr },
        { static_cast<uint64_t>(encoding.xn), writeMemAddr0 },
        { static_cast<uint64_t>(encoding.xm), GetScalarBitcode(src1) },
        { static_cast<uint64_t>(encoding.xt), encoding.xtValue },
    };

    modelFactory.SetGPRRegisters(gprRegPairList);
    modelFactory.SetInput(writeMemAddr0, PVMemScope::UB, src0, srcByteLen);
    modelFactory.SetInput(readMemAddr, PVMemScope::UB, dst, dstByteLen);
    modelFactory.Run(encoding.instrValue);
    modelFactory.GetOutput(readMemAddr, PVMemScope::UB, dst, dstByteLen);
}

#if defined (__NPU_ARCH__) && __NPU_ARCH__ == 2002
#define REGISTER_VCMPVS(SRC_TYPE, CMP_MODE)                                                                         \
    void vcmpvs_##CMP_MODE(__ubuf__ uint8_t* dst, __ubuf__ SRC_TYPE* src0, SRC_TYPE src1, uint8_t repeat,           \
        uint16_t dstBlockStride, uint16_t srcBlockStride, uint8_t dstRepeatStride, uint8_t srcRepeatStride)         \
    {                                                                                                               \
        ASCENDC_LOG(ASCENDC_LOG_DEBUG,                                                                              \
            "%s((__ubuf__ uint8_t*)dst, (__ubuf__ %s*)src0, (__ubuf__ %s*)src1, repeat=%hhu, "                      \
            "dstBlockStride=%hhu, srcBlockStride=%hhu, dstRepeatStride=%hhu, "                                      \
            "srcRepeatStride=%hhu)",                                                                                \
            __func__, #SRC_TYPE, #SRC_TYPE, repeat, dstBlockStride, srcBlockStride, dstRepeatStride,                \
            srcRepeatStride);                                                                                       \
        VcmpvsComputeCCE(#SRC_TYPE, #CMP_MODE, static_cast<void*>(dst), static_cast<void*>(src0),                   \
            static_cast<SRC_TYPE>(src1), repeat, dstBlockStride, srcBlockStride,                                    \
            static_cast<uint16_t>(dstRepeatStride), static_cast<uint16_t>(srcRepeatStride),                         \
            sizeof(uint8_t), sizeof(SRC_TYPE));                                                                     \
    }

#elif defined (__NPU_ARCH__) && __NPU_ARCH__ == 2201
#define REGISTER_VCMPVS(SRC_TYPE, CMP_MODE)                                                                         \
    void vcmpvs_##CMP_MODE(__ubuf__ uint8_t* dst, __ubuf__ SRC_TYPE* src0, SRC_TYPE src1, uint8_t repeat,           \
        uint16_t dstBlockStride, uint16_t srcBlockStride, uint16_t dstRepeatStride, uint16_t srcRepeatStride)       \
    {                                                                                                               \
        ASCENDC_LOG(ASCENDC_LOG_DEBUG,                                                                              \
            "%s((__ubuf__ uint8_t*)dst, (__ubuf__ %s*)src0, (__ubuf__ %s*)src1, repeat=%hhu, "                      \
            "dstBlockStride=%hhu, srcBlockStride=%hhu, dstRepeatStride=%hhu, "                                      \
            "srcRepeatStride=%hhu)",                                                                                \
            __func__, #SRC_TYPE, #SRC_TYPE, repeat, dstBlockStride, srcBlockStride, dstRepeatStride,                \
            srcRepeatStride);                                                                                       \
        VcmpvsComputeCCE(#SRC_TYPE, #CMP_MODE, static_cast<void*>(dst), static_cast<void*>(src0),                   \
            static_cast<SRC_TYPE>(src1), repeat, dstBlockStride, srcBlockStride, dstRepeatStride,                   \
            srcRepeatStride, sizeof(uint8_t), sizeof(SRC_TYPE));                                                    \
    }
#endif
#endif

#if defined (__NPU_ARCH__) && (__NPU_ARCH__ == 2002 || __NPU_ARCH__ == 2201)
REGISTER_VCMPVS(half, eq);
REGISTER_VCMPVS(float, eq);
REGISTER_VCMPVS(half, ge);
REGISTER_VCMPVS(float, ge);
REGISTER_VCMPVS(half, gt);
REGISTER_VCMPVS(float, gt);
REGISTER_VCMPVS(half, le);
REGISTER_VCMPVS(float, le);
REGISTER_VCMPVS(half, lt);
REGISTER_VCMPVS(float, lt);
REGISTER_VCMPVS(half, ne);
REGISTER_VCMPVS(float, ne);
#endif

#if defined (__NPU_ARCH__) && __NPU_ARCH__ == 2201
REGISTER_VCMPVS(int32_t, eq);
#endif

/* ***************************************************************************************
 * *************************************** Select ****************************************
 * ************************************************************************************** */
const std::map<std::string, uint32_t> SEL_DATA_TYPE_MAP {
    { "half", 0b101 },
    { "float", 0b111 },
};

void VselComputeCCE(std::string dataTypeStr, void* dst, void* src0, void* src1, uint8_t repeat, uint8_t dstBlockStride,
    uint8_t src0BlockStride, uint8_t src1BlockStride, uint8_t dstRepeatStride, uint8_t src0RepeatStride,
    uint8_t src1RepeatStride, uint32_t byteSize, uint8_t selectMode = 0, uint8_t repeatStrideMode = 0,
    uint8_t strideSizeMode = 0)
{
    ModelFactory& modelFactory = ModelFactory::Instance();
    modelFactory.SetSubCoreId(1);

    int32_t c0Count = AscendCUtils::GetC0Count(byteSize);
    uint64_t dstByteLen = modelFactory.GetVectorExtent(repeat, dstBlockStride, dstRepeatStride, c0Count) * byteSize;
    uint64_t src0ByteLen = modelFactory.GetVectorExtent(repeat, src0BlockStride, src0RepeatStride, c0Count) * byteSize;
    uint64_t src1ByteLen = modelFactory.GetVectorExtent(repeat, src1BlockStride, src1RepeatStride, c0Count) * byteSize;
    uint64_t selByteLen = repeat * c0Count * DEFAULT_BLK_NUM / ONE_BYTE_BIT_SIZE;

    if (modelFactory.GetMaskMode() != 0) {
        selByteLen = (repeat * modelFactory.GetMaskLow() + ONE_BYTE_BIT_SIZE - 1) / ONE_BYTE_BIT_SIZE;
    }

    if (selectMode == static_cast<uint32_t>(SELMODE::VSEL_TENSOR_SCALAR_MODE)) {
        src1ByteLen = selByteLen;
    }

    uint32_t dataType = SEL_DATA_TYPE_MAP.at(dataTypeStr);
    encoding::VselEncoding encoding(selectMode, dataType, repeat, dstBlockStride, src0BlockStride, src1BlockStride,
        dstRepeatStride, src0RepeatStride, src1RepeatStride, repeatStrideMode, strideSizeMode);

    uint64_t readMemAddr = 0;
    uint64_t writeMemAddr0 = readMemAddr + dstByteLen;
    writeMemAddr0 = DivCeil(writeMemAddr0, DEFAULT_C0_SIZE) * DEFAULT_C0_SIZE;
    uint64_t writeMemAddr1 = writeMemAddr0 + src0ByteLen;
    writeMemAddr1 = DivCeil(writeMemAddr1, DEFAULT_C0_SIZE) * DEFAULT_C0_SIZE;
    uint64_t writeSelMemAddr = writeMemAddr1 + src1ByteLen;
    writeSelMemAddr = DivCeil(writeSelMemAddr, DEFAULT_C0_SIZE) * DEFAULT_C0_SIZE;

    GPRRegPairList gprRegPairList {
        { static_cast<uint64_t>(encoding.xd), readMemAddr },
        { static_cast<uint64_t>(encoding.xn), writeMemAddr0 },
        { static_cast<uint64_t>(encoding.xm), writeMemAddr1 },
        { static_cast<uint64_t>(encoding.xt), encoding.xtValue },
    };

    uint64_t cmpMask0Value = 0;
    void* sel = nullptr;
    if (selectMode == static_cast<uint32_t>(SELMODE::VSEL_TENSOR_TENSOR_MODE)) {
        cmpMask0Value = writeSelMemAddr;
        sel = reinterpret_cast<void*>(modelFactory.GetCmpMaskLow());
    } else {
        cmpMask0Value = modelFactory.GetCmpMaskLow();
    }

    SPRRegPairList sprRegPairList {
        { "MASK0", modelFactory.GetMaskLow() },
        { "MASK1", modelFactory.GetMaskHigh() },
        { "CMPMASK0", cmpMask0Value },
        { "CMPMASK1", modelFactory.GetCmpMaskHigh() },
    };

    modelFactory.SetGPRRegisters(gprRegPairList);
    modelFactory.SetSPRRegisters(sprRegPairList);
    modelFactory.SetInput(writeMemAddr0, PVMemScope::UB, src0, src0ByteLen);
    modelFactory.SetInput(writeMemAddr1, PVMemScope::UB, src1, src1ByteLen);
    modelFactory.SetInput(readMemAddr, PVMemScope::UB, dst, dstByteLen);
    if (selectMode == static_cast<uint32_t>(SELMODE::VSEL_TENSOR_TENSOR_MODE)) {
        modelFactory.SetInput(writeSelMemAddr, PVMemScope::UB, sel, selByteLen);
    }
    modelFactory.Run(encoding.instrValue);
    modelFactory.GetOutput(readMemAddr, PVMemScope::UB, dst, dstByteLen);
}

#define REGISTER_VSEL(TYPE1, TYPE2)                                                                                    \
    void vsel(__ubuf__ TYPE1* dst, __ubuf__ TYPE1* src0, __ubuf__ TYPE2* src1, uint8_t repeat, uint8_t dstBlockStride, \
        uint8_t src0BlockStride, uint8_t src1BlockStride, uint8_t dstRepeatStride, uint8_t src0RepeatStride,           \
        uint8_t src1RepeatStride, uint8_t selectMode, bool repeatStrideMode, bool strideSizeMode)                      \
    {                                                                                                                  \
        uint8_t repeatStrideModetmp = static_cast<uint8_t>(repeatStrideMode);                                          \
        uint8_t strideSizeModetmp = static_cast<uint8_t>(strideSizeMode);                                              \
        ASCENDC_LOG(ASCENDC_LOG_DEBUG,                                                                                 \
            "%s((__ubuf__ %s*)dst, (__ubuf__ %s*)src0, (__ubuf__ %s*)src1, repeat=%hhu, "                              \
            "dstBlockStride=%hhu, src0BlockStride=%hhu, src1BlockStride=%hhu, dstRepeatStride=%hhu, "                  \
            "src0RepeatStride=%hhu, src1RepeatStride=%hhu, "                                                           \
            "selectMode=%hhu, repeatStrideMode=%hhu, strideSizeMode=%hhu);",                                           \
            __func__, #TYPE1, #TYPE1, #TYPE2, repeat, dstBlockStride, src0BlockStride, src1BlockStride,                \
            dstRepeatStride, src0RepeatStride, src1RepeatStride, selectMode, repeatStrideModetmp, strideSizeModetmp);  \
        VselComputeCCE(#TYPE1, static_cast<void*>(dst), static_cast<void*>(src0), static_cast<void*>(src1), repeat,    \
            dstBlockStride, src0BlockStride, src1BlockStride, dstRepeatStride, src0RepeatStride, src1RepeatStride,     \
            sizeof(TYPE1), selectMode, repeatStrideModetmp, strideSizeModetmp);                                        \
    }
REGISTER_VSEL(half, half);
REGISTER_VSEL(float, float);
REGISTER_VSEL(half, void);
REGISTER_VSEL(float, void);

#define REGISTER_VSEL_SIMPLE(TYPE1, TYPE2)                                                                             \
    void vsel(__ubuf__ TYPE1* dst, __ubuf__ TYPE1* src0, __ubuf__ TYPE2* src1, uint8_t repeat, uint8_t dstBlockStride, \
        uint8_t src0BlockStride, uint8_t src1BlockStride, uint8_t dstRepeatStride, uint8_t src0RepeatStride,           \
        uint8_t src1RepeatStride)                                                                                      \
    {                                                                                                                  \
        AscendC::vsel(dst, src0, src1, repeat, dstBlockStride, src0BlockStride, src1BlockStride, dstRepeatStride,               \
            src0RepeatStride, src1RepeatStride, 0, false, false);                                                      \
    }
#define REGISTER_VSEL_SIMPLE_C220(TYPE1, TYPE2)                                                                        \
    void vsel(__ubuf__ TYPE1* dst, __ubuf__ TYPE1* src0, __ubuf__ TYPE2* src1, uint8_t repeat, uint8_t dstBlockStride, \
        uint8_t src0BlockStride, uint8_t src1BlockStride, uint8_t dstRepeatStride, uint8_t src0RepeatStride,           \
        uint8_t src1RepeatStride, uint8_t selectMode)                                                                  \
    {                                                                                                                  \
        AscendC::vsel(dst, src0, src1, repeat, dstBlockStride, src0BlockStride, src1BlockStride, dstRepeatStride,               \
            src0RepeatStride, src1RepeatStride, selectMode, false, false);                                             \
    }
REGISTER_VSEL_SIMPLE(half, half);
REGISTER_VSEL_SIMPLE(float, float);
REGISTER_VSEL_SIMPLE(half, void);
REGISTER_VSEL_SIMPLE(float, void);

REGISTER_VSEL_SIMPLE_C220(half, half);
REGISTER_VSEL_SIMPLE_C220(float, float);
REGISTER_VSEL_SIMPLE_C220(half, void);
REGISTER_VSEL_SIMPLE_C220(float, void);
} // namespace AscendC
