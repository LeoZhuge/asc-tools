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
 * \file kernel_operator_reg_base_vec_cmpsel_debug.cpp
 * \brief
 */
#include "kernel_utils.h"
#include "encoding/instr_encoding.h"
#include "model/model_factory.h"
#include "ascendc_log.h"
#include "securec.h"

namespace AscendC {
template <typename T, typename T1>
void CmpCompute(const std::string& intrName, const std::string& dataType,
    T& dst, T1 src1, T1 src2, T pregIndex)
{
    ModelFactory& modelFactory = ModelFactory::Instance();
    std::string dtype = dataType.substr(7);
    uint32_t src1Index = 1;
    uint32_t src2Index = 2;
    uint32_t pgIndex = 0;
    uint32_t pdIndex = 1;
    std::vector<uint8_t>& pregBuffer = modelFactory.GetPreg(pregIndex);
    dst = modelFactory.GetNewPregIndex();
    std::vector<uint8_t>& dstBuffer = modelFactory.GetPreg(dst);

    ArchiRegPairList vRegLists = {
        {src1Index, reinterpret_cast<uint8_t*>(src1.data())},
        {src2Index, reinterpret_cast<uint8_t*>(src2.data())},
    };
    ArchiRegPairList pRegLists = {
        {pgIndex, reinterpret_cast<uint8_t*>(pregBuffer.data())},
    };
    modelFactory.SetArchiRegisters(RecRegType::VREG, vRegLists);
    modelFactory.SetArchiRegisters(RecRegType::PREG, pRegLists);
    encoding::VecCmpEncoding encoding(intrName, dtype, pdIndex, src1Index, src2Index, pgIndex);
    modelFactory.Run({encoding.instrValue}, 1);

    ArchiRegPairList resRegLists = {
        {pdIndex, reinterpret_cast<uint8_t*>(dstBuffer.data())},
    };
    modelFactory.GetArchiRegisters(RecRegType::PREG, resRegLists);
}

#define REGISTER_VEC_CMP(INTRI, TYPE, TYPE1)                                     \
    void INTRI(TYPE& dst, TYPE1 src1, TYPE1 src2, TYPE preg)                     \
    {                                                                            \
        ASCENDC_LOG(ASCENDC_LOG_DEBUG,                                           \
            "%s((%s)dst, (%s)src1, (%s)src2, (%s)preg);",                        \
            __func__, #TYPE, #TYPE, #TYPE, #TYPE1);                              \
        CmpCompute<TYPE, TYPE1>(#INTRI, #TYPE1, dst, src1, src2, preg);          \
    }

#define REGISTER_VEC_CMP_ALL(TYPE)              \
REGISTER_VEC_CMP(vcmp_eq, vector_bool, TYPE)    \
REGISTER_VEC_CMP(vcmp_ne, vector_bool, TYPE)    \
REGISTER_VEC_CMP(vcmp_gt, vector_bool, TYPE)    \
REGISTER_VEC_CMP(vcmp_ge, vector_bool, TYPE)    \
REGISTER_VEC_CMP(vcmp_lt, vector_bool, TYPE)    \
REGISTER_VEC_CMP(vcmp_le, vector_bool, TYPE)    \

REGISTER_VEC_CMP_ALL(vector_u8)
REGISTER_VEC_CMP_ALL(vector_s8)
REGISTER_VEC_CMP_ALL(vector_u16)
REGISTER_VEC_CMP_ALL(vector_s16)
REGISTER_VEC_CMP_ALL(vector_u32)
REGISTER_VEC_CMP_ALL(vector_s32)
REGISTER_VEC_CMP_ALL(vector_f16)
REGISTER_VEC_CMP_ALL(vector_f32)
REGISTER_VEC_CMP_ALL(vector_bf16)

#if defined (__NPU_ARCH__) && (defined(__DAV_M300__) || (__NPU_ARCH__ == 3101) || (__NPU_ARCH__ == 5102) || \
(__NPU_ARCH__ == 3003) || (__NPU_ARCH__ == 3103) || (__NPU_ARCH__ == 3113))
template <typename T, typename T1, typename T2>
void CmpsCompute(const std::string& intrName, const std::string& dataType,
    T& dst, T1 src1, T2 src2, T pregIndex)
{
    ModelFactory& modelFactory = ModelFactory::Instance();
    std::string dtype = dataType.substr(7);
    uint32_t src1Index = 1;
    uint32_t src2Index = 70; // random vreg index
    uint32_t pgIndex = 0;
    uint32_t pdIndex = 1;
    std::vector<uint8_t>& pregBuffer = modelFactory.GetPreg(pregIndex);
    dst = modelFactory.GetNewPregIndex();
    std::vector<uint8_t>& dstBuffer = modelFactory.GetPreg(dst);

    ArchiRegPairList vRegLists = {
        {src1Index, reinterpret_cast<uint8_t*>(src1.data())},
    };
    ArchiRegPairList sRegList = {
        {src2Index, reinterpret_cast<uint8_t*>(&src2)},
    };
    ArchiRegPairList pRegLists = {
        {pgIndex, reinterpret_cast<uint8_t*>(pregBuffer.data())},
    };
    modelFactory.SetArchiRegisters(RecRegType::VREG, vRegLists);
    modelFactory.SetArchiRegisters(RecRegType::SREG, sRegList);
    modelFactory.SetArchiRegisters(RecRegType::PREG, pRegLists);
    encoding::VecCmpsEncoding encoding(intrName, dtype, pdIndex, src1Index, src2Index, pgIndex);
    modelFactory.Run({encoding.instrValue}, 1);

    ArchiRegPairList resRegLists = {
        {pdIndex, reinterpret_cast<uint8_t*>(dstBuffer.data())},
    };
    modelFactory.GetArchiRegisters(RecRegType::PREG, resRegLists);
}

#define REGISTER_VEC_CMPS(INTRI, TYPE, TYPE1, TYPE2)                             \
    void INTRI(TYPE& dst, TYPE1 src1, TYPE2 src2, TYPE preg)                     \
    {                                                                            \
        ASCENDC_LOG(ASCENDC_LOG_DEBUG,                                           \
            "%s((%s)dst, (%s)src1, (%s)src2, (%s)preg);",                        \
            __func__, #TYPE, #TYPE, #TYPE2, #TYPE1);                             \
        CmpsCompute<TYPE, TYPE1>(#INTRI, #TYPE1, dst, src1, src2, preg);         \
    }

#define REGISTER_VEC_CMPS_ALL(TYPE1, TYPE2)             \
REGISTER_VEC_CMPS(vcmps_eq, vector_bool, TYPE1, TYPE2)  \
REGISTER_VEC_CMPS(vcmps_ne, vector_bool, TYPE1, TYPE2)  \
REGISTER_VEC_CMPS(vcmps_gt, vector_bool, TYPE1, TYPE2)  \
REGISTER_VEC_CMPS(vcmps_ge, vector_bool, TYPE1, TYPE2)  \
REGISTER_VEC_CMPS(vcmps_lt, vector_bool, TYPE1, TYPE2)  \
REGISTER_VEC_CMPS(vcmps_le, vector_bool, TYPE1, TYPE2)  \

REGISTER_VEC_CMPS_ALL(vector_u8, uint8_t)
REGISTER_VEC_CMPS_ALL(vector_s8, int8_t)
REGISTER_VEC_CMPS_ALL(vector_u16, uint16_t)
REGISTER_VEC_CMPS_ALL(vector_s16, int16_t)
REGISTER_VEC_CMPS_ALL(vector_u32, uint32_t)
REGISTER_VEC_CMPS_ALL(vector_s32, int32_t)
REGISTER_VEC_CMPS_ALL(vector_f16, half)
REGISTER_VEC_CMPS_ALL(vector_f32, float)
#if defined (__NPU_ARCH__) && ((__NPU_ARCH__ == 3101) || (__NPU_ARCH__ == 5102) || \
(__NPU_ARCH__ == 3003) || (__NPU_ARCH__ == 3103) || (__NPU_ARCH__ == 3113))
REGISTER_VEC_CMPS_ALL(vector_bf16, bfloat16_t)
#endif
#endif

template <typename T1, typename T2>
void SelCompute(const std::string& intrName, const std::string& dataType,
    T1& dst, T1 src0, T1 src1, T2 pregIndex)
{
    ModelFactory& modelFactory = ModelFactory::Instance();
    std::string dtype = dataType.substr(7);
    uint32_t dstIndex = 0;
    uint32_t src0Index = 1;
    uint32_t src1Index = 2;
    uint32_t pgIndex = 0;
    std::vector<uint8_t>& pregBuffer = modelFactory.GetPreg(pregIndex);

    ArchiRegPairList vRegLists = {
        {dstIndex, reinterpret_cast<uint8_t*>(dst.data())},
        {src0Index, reinterpret_cast<uint8_t*>(src0.data())},
        {src1Index, reinterpret_cast<uint8_t*>(src1.data())},
    };
    ArchiRegPairList pRegLists = {
        {pgIndex, reinterpret_cast<uint8_t*>(pregBuffer.data())},
    };
    modelFactory.SetArchiRegisters(RecRegType::VREG, vRegLists);
    modelFactory.SetArchiRegisters(RecRegType::PREG, pRegLists);
    encoding::VecSelEncoding encoding(intrName, dtype, dstIndex, src0Index, src1Index, pgIndex);
    modelFactory.Run({encoding.instrValue}, 1);

    ArchiRegPairList resRegLists = {
        {dstIndex, reinterpret_cast<uint8_t*>(dst.data())},
    };
    modelFactory.GetArchiRegisters(RecRegType::VREG, resRegLists);
}

#define REGISTER_VEC_SEL(INTRI, TYPE, TYPE1)                                  \
    void INTRI(TYPE& dst, TYPE src0, TYPE src1, TYPE1 preg)                   \
    {                                                                         \
        ASCENDC_LOG(ASCENDC_LOG_DEBUG,                                        \
            "%s((%s)dst, (%s)src0, (%s)src1, (%s)preg);",                     \
            __func__, #TYPE, #TYPE, #TYPE, #TYPE1);                           \
        SelCompute<TYPE, TYPE1>(#INTRI, #TYPE, dst, src0, src1, preg);        \
    }

// vmov(dst, src, preg) equals sel(dst, src, dst, preg), mode should be MERGING
#define REGISTER_VMOV_PREG(INTRI, TYPE, TYPE1)                                \
    void INTRI(TYPE& dst, TYPE src0, TYPE1 preg, int32_t mode)                \
    {                                                                         \
        ASCENDC_LOG(ASCENDC_LOG_DEBUG,                                        \
            "%s((%s)dst, (%s)src0, (%s)src1, (%s)preg, (%d)mode);",           \
            __func__, #TYPE, #TYPE, #TYPE, #TYPE1, mode);                     \
        SelCompute<TYPE, TYPE1>("vsel", #TYPE, dst, src0, dst, preg);         \
    }
 
REGISTER_VEC_SEL(vsel, vector_u8, vector_bool);
REGISTER_VEC_SEL(vsel, vector_s8, vector_bool);
REGISTER_VEC_SEL(vsel, vector_u16, vector_bool);
REGISTER_VEC_SEL(vsel, vector_s16, vector_bool);
REGISTER_VEC_SEL(vsel, vector_u32, vector_bool);
REGISTER_VEC_SEL(vsel, vector_s32, vector_bool);
REGISTER_VEC_SEL(vsel, vector_f16, vector_bool);
REGISTER_VEC_SEL(vsel, vector_f32, vector_bool);

REGISTER_VMOV_PREG(vmov, vector_u8, vector_bool);
REGISTER_VMOV_PREG(vmov, vector_s8, vector_bool);
REGISTER_VMOV_PREG(vmov, vector_u16, vector_bool);
REGISTER_VMOV_PREG(vmov, vector_s16, vector_bool);
REGISTER_VMOV_PREG(vmov, vector_u32, vector_bool);
REGISTER_VMOV_PREG(vmov, vector_s32, vector_bool);
REGISTER_VMOV_PREG(vmov, vector_f16, vector_bool);
REGISTER_VMOV_PREG(vmov, vector_f32, vector_bool);

#if defined (__NPU_ARCH__) && ((__NPU_ARCH__ == 3101) || (__NPU_ARCH__ == 5102))
REGISTER_VEC_SEL(vsel, vector_bf16, vector_bool);
REGISTER_VMOV_PREG(vmov, vector_bf16, vector_bool);
#endif

#if defined (__NPU_ARCH__) && ((__NPU_ARCH__ == 3101) || (__NPU_ARCH__ == 5102))
template <typename T>
void SelrCompute(const std::string& dataType, T& dst, T src0, T src1)
{
    ModelFactory& modelFactory = ModelFactory::Instance();
    std::string dtype = dataType.substr(7);
    uint32_t dstIndex = 0;
    uint32_t src0Index = 1;
    uint32_t src1Index = 2;

    ArchiRegPairList vRegLists = {
        {dstIndex, reinterpret_cast<uint8_t*>(dst.data())},
        {src0Index, reinterpret_cast<uint8_t*>(src0.data())},
        {src1Index, reinterpret_cast<uint8_t*>(src1.data())},
    };

    modelFactory.SetArchiRegisters(RecRegType::VREG, vRegLists);
    encoding::VecSelrEncoding encoding(dtype, dstIndex, src0Index, src1Index);
    modelFactory.Run({encoding.instrValue}, 1);
 
    ArchiRegPairList resRegLists = {
        {dstIndex, reinterpret_cast<uint8_t*>(dst.data())},
    };
    modelFactory.GetArchiRegisters(RecRegType::VREG, resRegLists);
}

#define REGISTER_VEC_SELR(INTRI, TYPE)                                        \
    void INTRI(TYPE& dst, TYPE src0, TYPE src1)                               \
    {                                                                         \
        SelrCompute<TYPE>(#TYPE, dst, src0, src1);                            \
    }

REGISTER_VEC_SELR(vselr, vector_u8);
REGISTER_VEC_SELR(vselr, vector_u16);
REGISTER_VEC_SELR(vselr, vector_u32);
#endif

template <typename T, typename T1>
void VbrCompute(const std::string& intrName, const std::string& dataType,
    T& dst, T1 scalar)
{
    (void)(intrName);
    ModelFactory& modelFactory = ModelFactory::Instance();
    std::string dtype = dataType.substr(7);
    uint32_t dstIndex = 0;
    uint32_t scalarIndex = 70;
 
    uint64_t val = 0;
    ArchiRegPairList vRegLists = {
        {dstIndex, reinterpret_cast<uint8_t*>(dst.data())},
    };

    if constexpr (IsSameType<T1, half>::value || IsSameType<T1, bfloat16_t>::value) {
        T1 scalar_tmp = static_cast<T1>(scalar);
        uint16_t scalar_u16 = scalar_tmp.val;
        val = static_cast<uint64_t>(scalar_u16);
    } else {
        error_t err = memcpy_s(&val, sizeof(val), &scalar, sizeof(scalar));
        ASSERT(err == EOK);
    }
    ArchiRegPairList sRegLists = {
        {scalarIndex, reinterpret_cast<uint8_t*>(&val)},
    };
    modelFactory.SetArchiRegisters(RecRegType::VREG, vRegLists);
    modelFactory.SetArchiRegisters(RecRegType::SREG, sRegLists);
    encoding::VecVbrEncoding encoding(dtype, dstIndex, scalarIndex);
    modelFactory.Run({encoding.instrValue}, 1);

    ArchiRegPairList resRegLists = {
        {dstIndex, reinterpret_cast<uint8_t*>(dst.data())},
    };
    modelFactory.GetArchiRegisters(RecRegType::VREG, resRegLists);
}

#define REGISTER_VEC_VBR(INTRI, TYPE, TYPE1)                              \
    void INTRI(TYPE& dst, TYPE1 scalar)                                   \
    {                                                                     \
        VbrCompute<TYPE, TYPE1>(#INTRI, #TYPE, dst, scalar);              \
    }

REGISTER_VEC_VBR(vbr, vector_u8, uint8_t);
REGISTER_VEC_VBR(vbr, vector_s8, int8_t);
REGISTER_VEC_VBR(vbr, vector_bf16, bfloat16_t);
REGISTER_VEC_VBR(vbr, vector_u16, uint16_t);
REGISTER_VEC_VBR(vbr, vector_s16, int16_t);
REGISTER_VEC_VBR(vbr, vector_f16, half);
REGISTER_VEC_VBR(vbr, vector_u32, uint32_t);
REGISTER_VEC_VBR(vbr, vector_s32, int32_t);
REGISTER_VEC_VBR(vbr, vector_f32, float);

#if defined (__NPU_ARCH__) && ((__NPU_ARCH__ == 3101) || (__NPU_ARCH__ == 5102) || \
(__NPU_ARCH__ == 3003) || (__NPU_ARCH__ == 3103) || (__NPU_ARCH__ == 3113))
template <typename T, typename T1>
void VciModeCompute(const std::string &intrName, const std::string &dataType, T &dst, T1 scalar, uint32_t mode)
{
    (void)(intrName);
    ModelFactory &modelFactory = ModelFactory::Instance();
    std::string dtype = dataType.substr(7);
    uint32_t dstIndex = 0;
    uint32_t scalarIndex = 70;
 
    ArchiRegPairList vRegLists = {
        { dstIndex, reinterpret_cast<uint8_t *>(dst.data()) },
    };
    ArchiRegPairList sRegLists = {
        { scalarIndex, reinterpret_cast<uint8_t *>(&scalar) },
    };
    modelFactory.SetArchiRegisters(RecRegType::VREG, vRegLists);
    modelFactory.SetArchiRegisters(RecRegType::SREG, sRegLists);
    encoding::VecVciModeEncoding encoding(dtype, dstIndex, scalarIndex, mode);
    modelFactory.Run({ encoding.instrValue }, 1);
 
    ArchiRegPairList resRegLists = {
        { dstIndex, reinterpret_cast<uint8_t *>(dst.data()) },
    };
    modelFactory.GetArchiRegisters(RecRegType::VREG, resRegLists);
}

#define REGISTER_VEC_VCI_MICRO(INTRI, TYPE, TYPE1)                     \
    void INTRI(TYPE &dst, TYPE1 scalar, int mode)                      \
    {                                                                  \
        VciModeCompute<TYPE, TYPE1>(#INTRI, #TYPE, dst, scalar, mode); \
    }
REGISTER_VEC_VCI_MICRO(vci, vector_s32, int32_t);
REGISTER_VEC_VCI_MICRO(vci, vector_s16, int16_t);
REGISTER_VEC_VCI_MICRO(vci, vector_s8, int8_t);
REGISTER_VEC_VCI_MICRO(vci, vector_f16, half);
REGISTER_VEC_VCI_MICRO(vci, vector_f32, float);
#endif

#if defined(__DAV_M300__)
template <typename T, typename T1>
void VciCompute(const std::string &intrName, const std::string &dataType, T &dst, T1 scalar, Literal order)
{
    (void)(intrName);
    ModelFactory &modelFactory = ModelFactory::Instance();
    std::string dtype = dataType.substr(7);
    uint32_t dstIndex = 0;
    uint32_t scalarIndex = 70;

    ArchiRegPairList vRegLists = {
        { dstIndex, reinterpret_cast<uint8_t *>(dst.data()) },
    };
    ArchiRegPairList sRegLists = {
        { scalarIndex, reinterpret_cast<uint8_t *>(&scalar) },
    };
    modelFactory.SetArchiRegisters(RecRegType::VREG, vRegLists);
    modelFactory.SetArchiRegisters(RecRegType::SREG, sRegLists);
    encoding::VecVciEncoding encoding(dtype, dstIndex, scalarIndex, order);
    modelFactory.Run({ encoding.instrValue }, 1);

    ArchiRegPairList resRegLists = {
        { dstIndex, reinterpret_cast<uint8_t *>(dst.data()) },
    };
    modelFactory.GetArchiRegisters(RecRegType::VREG, resRegLists);
}

#define REGISTER_VEC_VCI(INTRI, TYPE, TYPE1)                                                                   \
    void INTRI(TYPE &dst, TYPE1 scalar, Literal order)                                                         \
    {                                                                                                          \
        ASCENDC_LOG(ASCENDC_LOG_DEBUG, "%s((%s&)dst, (%s)scalar, (%s)preg);", __func__, #TYPE, #TYPE, #TYPE1); \
        VciCompute<TYPE, TYPE1>(#INTRI, #TYPE, dst, scalar, order);                                            \
    }

REGISTER_VEC_VCI(vci, vector_s32, int32_t);
REGISTER_VEC_VCI(vci, vector_s16, int16_t);
REGISTER_VEC_VCI(vci, vector_s8, int8_t);
REGISTER_VEC_VCI(vci, vector_f16, half);
REGISTER_VEC_VCI(vci, vector_f32, float);
#endif
} // namespace AscendC
