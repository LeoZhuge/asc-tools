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
 * \file kernel_operator_reg_base_vec_binary_debug.cpp
 * \brief
 */
#include "kernel_utils.h"
#include "encoding/instr_encoding.h"
#include "model/model_factory.h"
#include "ascendc_log.h"
#include "securec.h"

namespace AscendC {
template <typename T1, typename T2, typename T3>
void ReduceMergingCompute(const std::string& intrName, const std::string& dataType, T1& dst,
    T1 src0, T2 scalar, T3 pregIndex);

template <typename T1, typename T2, typename T3, typename Mode>
void ScalarBinaryCompute(const std::string& intrName, const std::string& dataType,
    T1& dst, T1 src0, T2 scalar, T3 pregIndex, Mode mode)
{
#if defined (__NPU_ARCH__) && (__NPU_ARCH__ == 3113)
    // Only support ReduceSum and ReduceMax currently;
    if ((intrName == "vmuls") &&
        (std::is_same<Mode, int32_t>::value && mode == 1)) {
        ReduceMergingCompute<T1, T2, T3>(intrName, dataType, dst, src0, scalar, pregIndex);
        return;
    }
#endif
    (void)(mode);
    (void)(intrName);
    ModelFactory& modelFactory = ModelFactory::Instance();
    std::string dtype = dataType.substr(7);
    uint32_t dstIndex = 0;
    uint32_t src0Index = 1; // random vreg index
    uint32_t scalarIndex = 70; // random vreg index
    uint32_t pgIndex = 0; // random preg index
    uint64_t val = 0;
    std::vector<uint8_t>& pregBuffer = modelFactory.GetPreg(pregIndex);
    ArchiRegPairList vRegLists = {
        {dstIndex, reinterpret_cast<uint8_t*>(dst.data())},
        {src0Index, reinterpret_cast<uint8_t*>(src0.data())},
    };

    ArchiRegPairList pRegLists = {
        {pgIndex, reinterpret_cast<uint8_t*>(pregBuffer.data())},
    };

    if constexpr (IsSameType<T2, half>::value || IsSameType<T2, bfloat16_t>::value) {
        T2 scalar_tmp = static_cast<T2>(scalar);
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
    modelFactory.SetArchiRegisters(RecRegType::PREG, pRegLists);
    modelFactory.SetArchiRegisters(RecRegType::SREG, sRegLists);
    encoding::ScalarBinaryEncoding encoding(intrName, dtype, dstIndex, src0Index, scalarIndex, pgIndex);
 
    modelFactory.Run({encoding.instrValue}, 1);
    ArchiRegPairList resRegLists = {
        {dstIndex, reinterpret_cast<uint8_t*>(dst.data())},
    };
    modelFactory.GetArchiRegisters(RecRegType::VREG, resRegLists);
}
 
template <typename T1, typename T2, typename T3, typename T4>
void ScalarBinaryCompute(const std::string& intrName, const std::string& dataType,
    T1& dst, T2 src0, T3 scalar, T4 pregIndex, int32_t mode)
{
    (void)(intrName);
    ModelFactory& modelFactory = ModelFactory::Instance();
    std::string dtype = dataType.substr(7);
    uint32_t dstIndex = 0;
    uint32_t src0Index = 1; // random vreg index
    uint32_t scalarIndex = 70; // random vreg index
    uint32_t pgIndex = 0; // random preg index
    std::vector<uint8_t>& pregBuffer = modelFactory.GetPreg(pregIndex);
    ArchiRegPairList vRegLists = {
        {dstIndex, reinterpret_cast<uint8_t*>(dst.data())},
        {src0Index, reinterpret_cast<uint8_t*>(src0.data())},
    };

    ArchiRegPairList pRegLists = {
        {pgIndex, reinterpret_cast<uint8_t*>(pregBuffer.data())},
    };
    ArchiRegPairList sRegLists = {
        {scalarIndex, reinterpret_cast<uint8_t*>(&scalar)},
    };
    modelFactory.SetArchiRegisters(RecRegType::VREG, vRegLists);
    modelFactory.SetArchiRegisters(RecRegType::PREG, pRegLists);
    modelFactory.SetArchiRegisters(RecRegType::SREG, sRegLists);
    if (mode == 0) {
        // u16 Type encoding is equivalent to  {0b01, part mode even}
        dtype = "u16";
    } else if (mode == 1) {
        // s16 Type encoding is equivalent to  {0b01, part mode odd}
        dtype = "s16";
    }
    encoding::ScalarBinaryEncoding encoding(intrName, dtype, dstIndex, src0Index, scalarIndex, pgIndex);

    modelFactory.Run({encoding.instrValue}, 1);
    ArchiRegPairList resRegLists = {
        {dstIndex, reinterpret_cast<uint8_t*>(dst.data())},
    };
    modelFactory.GetArchiRegisters(RecRegType::VREG, resRegLists);
}
 
#if defined (__NPU_ARCH__) && (__NPU_ARCH__ == 3113)
template <typename T1, typename T2>
void SelCompute(const std::string& intrName, const std::string& dataType,
    T1& dst, T1 src0, T1 scalar, T2 pregIndex)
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
        {src1Index, reinterpret_cast<uint8_t*>(scalar.data())},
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

// Mock merging mode
template <typename T1, typename T2, typename T3>
void ReduceMergingCompute(const std::string& intrName, const std::string& dataType,
    T1& dst, T1 src0, T2 scalar, T3 pregIndex)
{
    T1 tmpReg;
    // Step1: vmuls writes data into tmpReg
    ScalarBinaryCompute<T1, T2, T3>(intrName, dataType, tmpReg, src0, scalar, pregIndex, MODE_ZEROING);
    // Step2: Vsel data from tmpReg and orginal dst
    SelCompute<T1, T3>(intrName, dataType, dst, tmpReg, dst, pregIndex);
}
#endif

#define REGISTER_VEC_BINARY_SCALAR(INTRI, TYPE, SCALAR_TYPE, TYPE1)                                             \
    void INTRI(TYPE& dst, TYPE src0, SCALAR_TYPE scalar, TYPE1 preg, Literal mode)                              \
    {                                                                                                           \
        ASCENDC_LOG(ASCENDC_LOG_DEBUG,                                                                          \
            "%s((%s)dst, (%s)src0, (%s)scalar, (%s)preg);",                                                     \
            __func__, #TYPE, #TYPE, #SCALAR_TYPE, #TYPE1);                                                      \
        ScalarBinaryCompute<TYPE, SCALAR_TYPE, TYPE1>(#INTRI, #TYPE, dst, src0, scalar, preg, mode);            \
    }                                                                                                           \
    void INTRI(TYPE& dst, TYPE src0, SCALAR_TYPE scalar, TYPE1 preg)                                            \
    {                                                                                                           \
        ASCENDC_LOG(ASCENDC_LOG_DEBUG,                                                                          \
            "%s((%s)dst, (%s)src0, (%s)scalar, (%s)preg);",                                                     \
            __func__, #TYPE, #TYPE, #SCALAR_TYPE, #TYPE1);                                                      \
        ScalarBinaryCompute<TYPE, SCALAR_TYPE, TYPE1>(#INTRI, #TYPE, dst, src0, scalar, preg, MODE_ZEROING);    \
    }                                                                                                           \
    void INTRI(TYPE& dst, TYPE src0, SCALAR_TYPE scalar, TYPE1 preg, int32_t mode)                              \
    {                                                                                                           \
        ASCENDC_LOG(ASCENDC_LOG_DEBUG,                                                                          \
            "%s((%s)dst, (%s)src0, (%s)scalar, (%s)preg);",                                                     \
            __func__, #TYPE, #TYPE, #SCALAR_TYPE, #TYPE1);                                                      \
        ScalarBinaryCompute<TYPE, SCALAR_TYPE, TYPE1>(#INTRI, #TYPE, dst, src0, scalar, preg, mode);            \
    }
 
REGISTER_VEC_BINARY_SCALAR(vmuls, vector_f16, half, vector_bool);
REGISTER_VEC_BINARY_SCALAR(vmuls, vector_f32, float, vector_bool);
REGISTER_VEC_BINARY_SCALAR(vmuls, vector_u16, uint16_t, vector_bool);
REGISTER_VEC_BINARY_SCALAR(vmuls, vector_s16, int16_t, vector_bool);
REGISTER_VEC_BINARY_SCALAR(vmuls, vector_u32, uint32_t, vector_bool);
REGISTER_VEC_BINARY_SCALAR(vmuls, vector_s32, int32_t, vector_bool);

REGISTER_VEC_BINARY_SCALAR(vlrelu, vector_f16, half, vector_bool);
REGISTER_VEC_BINARY_SCALAR(vlrelu, vector_f32, float, vector_bool);

REGISTER_VEC_BINARY_SCALAR(vshls, vector_u8, int16_t, vector_bool);
REGISTER_VEC_BINARY_SCALAR(vshls, vector_s8, int16_t, vector_bool);
REGISTER_VEC_BINARY_SCALAR(vshls, vector_s16, int16_t, vector_bool);
REGISTER_VEC_BINARY_SCALAR(vshls, vector_s32, int16_t, vector_bool);
REGISTER_VEC_BINARY_SCALAR(vshls, vector_u16, int16_t, vector_bool);
REGISTER_VEC_BINARY_SCALAR(vshls, vector_u32, int16_t, vector_bool);

REGISTER_VEC_BINARY_SCALAR(vshrs, vector_u8, int16_t, vector_bool);
REGISTER_VEC_BINARY_SCALAR(vshrs, vector_s8, int16_t, vector_bool);
REGISTER_VEC_BINARY_SCALAR(vshrs, vector_s16, int16_t, vector_bool);
REGISTER_VEC_BINARY_SCALAR(vshrs, vector_s32, int16_t, vector_bool);
REGISTER_VEC_BINARY_SCALAR(vshrs, vector_u16, int16_t, vector_bool);
REGISTER_VEC_BINARY_SCALAR(vshrs, vector_u32, int16_t, vector_bool);

REGISTER_VEC_BINARY_SCALAR(vadds, vector_f16, half, vector_bool);
REGISTER_VEC_BINARY_SCALAR(vadds, vector_f32, float, vector_bool);
REGISTER_VEC_BINARY_SCALAR(vadds, vector_u8, uint8_t, vector_bool);
REGISTER_VEC_BINARY_SCALAR(vadds, vector_s8, int8_t, vector_bool);
REGISTER_VEC_BINARY_SCALAR(vadds, vector_u16, uint16_t, vector_bool);
REGISTER_VEC_BINARY_SCALAR(vadds, vector_s16, int16_t, vector_bool);
REGISTER_VEC_BINARY_SCALAR(vadds, vector_s32, int32_t, vector_bool);
REGISTER_VEC_BINARY_SCALAR(vadds, vector_u32, uint32_t, vector_bool);
REGISTER_VEC_BINARY_SCALAR(vadds, vector_bf16, bfloat16_t, vector_bool);

REGISTER_VEC_BINARY_SCALAR(vmaxs, vector_f16, half, vector_bool);
REGISTER_VEC_BINARY_SCALAR(vmaxs, vector_f32, float, vector_bool);
REGISTER_VEC_BINARY_SCALAR(vmaxs, vector_u8, uint8_t, vector_bool);
REGISTER_VEC_BINARY_SCALAR(vmaxs, vector_s8, int8_t, vector_bool);
REGISTER_VEC_BINARY_SCALAR(vmaxs, vector_u16, uint16_t, vector_bool);
REGISTER_VEC_BINARY_SCALAR(vmaxs, vector_s16, int16_t, vector_bool);
REGISTER_VEC_BINARY_SCALAR(vmaxs, vector_u32, uint32_t, vector_bool);
REGISTER_VEC_BINARY_SCALAR(vmaxs, vector_s32, int32_t, vector_bool);
REGISTER_VEC_BINARY_SCALAR(vmaxs, vector_bf16, bfloat16_t, vector_bool);

REGISTER_VEC_BINARY_SCALAR(vmins, vector_f16, half, vector_bool);
REGISTER_VEC_BINARY_SCALAR(vmins, vector_f32, float, vector_bool);
REGISTER_VEC_BINARY_SCALAR(vmins, vector_u8, uint8_t, vector_bool);
REGISTER_VEC_BINARY_SCALAR(vmins, vector_s8, int8_t, vector_bool);
REGISTER_VEC_BINARY_SCALAR(vmins, vector_u16, uint16_t, vector_bool);
REGISTER_VEC_BINARY_SCALAR(vmins, vector_s16, int16_t, vector_bool);
REGISTER_VEC_BINARY_SCALAR(vmins, vector_u32, uint32_t, vector_bool);
REGISTER_VEC_BINARY_SCALAR(vmins, vector_s32, int32_t, vector_bool);
REGISTER_VEC_BINARY_SCALAR(vmins, vector_bf16, bfloat16_t, vector_bool);

#if defined (__NPU_ARCH__) && (__NPU_ARCH__ != 3003) && (__NPU_ARCH__ != 3103) && (__NPU_ARCH__ != 3113)
void vmulscvt(vector_f16& dst, vector_f32 src0, float scalar, vector_bool preg, int32_t partMode)
{
    ASCENDC_LOG(ASCENDC_LOG_DEBUG,
        "%s((%s)dst, (%s)src0, (%s)scalar, (%s)preg);",
        __func__, "vector_f16", "vector_f32", "float", "vector_bool");
    ScalarBinaryCompute<vector_f16, vector_f32, float, vector_bool>(
        "vmulscvt", "vector_f16", dst, src0, scalar, preg, partMode);
}
#endif
} // namespace AscendC
