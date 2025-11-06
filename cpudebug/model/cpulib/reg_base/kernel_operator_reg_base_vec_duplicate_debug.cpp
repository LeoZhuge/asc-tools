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
 * \file kernel_operator_reg_base_vec_duplicate_debug.cpp
 * \brief
 */
#include "kernel_utils.h"
#include "encoding/instr_encoding.h"
#include "model/model_factory.h"
#include "ascendc_log.h"
#include "securec.h"

namespace AscendC {
template <typename T, typename T1, typename T2, typename Mode>
void DuplicatesCompute(const std::string& intrName, const std::string& dataType,
    T& dst, T1 scalar, T2 pregIndex, Mode mode)
{
    (void)(intrName);
    ModelFactory& modelFactory = ModelFactory::Instance();
    std::string dtype = dataType.substr(7);
    uint32_t dstIndex = 0;
    uint32_t scalarIndex = 70; // random vreg index
    uint32_t pgIndex = 0; // random preg index
    uint64_t val = 0;
    std::vector<uint8_t>& pregBuffer = modelFactory.GetPreg(pregIndex);

    ArchiRegPairList vRegList = {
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
    ArchiRegPairList sRegList = {
        {scalarIndex, reinterpret_cast<uint8_t*>(&val)},
    };
    ArchiRegPairList pRegList = {
        {pgIndex, reinterpret_cast<uint8_t*>(pregBuffer.data())},
    };
    modelFactory.SetArchiRegisters(RecRegType::VREG, vRegList);
    modelFactory.SetArchiRegisters(RecRegType::SREG, sRegList);
    modelFactory.SetArchiRegisters(RecRegType::PREG, pRegList);
#if defined (__NPU_ARCH__) && ((__NPU_ARCH__ == 3101) || (__NPU_ARCH__ == 5102))
    uint8_t modeValue = static_cast<uint8_t>(mode == static_cast<uint8_t>(ZEROING_VALUE));
    encoding::VecDupsEncoding encoding(dtype, dstIndex, scalarIndex, pgIndex, modeValue);
    modelFactory.Run({encoding.instrValue}, 1);
#else
    (void)mode;
    encoding::VecDupsEncoding encoding(dtype, dstIndex, scalarIndex, pgIndex);
    modelFactory.Run({encoding.instrValue}, 1);
#endif
    ArchiRegPairList resRegLists = {
        {dstIndex, reinterpret_cast<uint8_t*>(dst.data())},
    };
    modelFactory.GetArchiRegisters(RecRegType::VREG, resRegLists);
}

#define REGISTER_VEC_DUPLICATE_SCALAR(INTRI, TYPE, TYPE1, TYPE2)                        \
    void INTRI(TYPE& dst, TYPE1 scalar, TYPE2 preg, Literal mode)                       \
    {                                                                                   \
        ASCENDC_LOG(ASCENDC_LOG_DEBUG,                                                  \
            "%s((%s)dst, (%s)scalar, (%s)preg);",                                       \
            __func__, #TYPE, #TYPE1, #TYPE2);                                           \
        DuplicatesCompute<TYPE, TYPE1, TYPE2>(#INTRI, #TYPE, dst, scalar, preg, mode);  \
    }                                                                                   \
    void INTRI(TYPE& dst, TYPE1 scalar, TYPE2 preg, int32_t mode)                       \
    {                                                                                   \
        ASCENDC_LOG(ASCENDC_LOG_DEBUG,                                                  \
            "%s((%s)dst, (%s)scalar, (%s)preg);",                                       \
            __func__, #TYPE, #TYPE1, #TYPE2);                                           \
        DuplicatesCompute<TYPE, TYPE1, TYPE2>(#INTRI, #TYPE, dst, scalar, preg, mode);  \
    }                                                                                   \

REGISTER_VEC_DUPLICATE_SCALAR(vdup, vector_u8, uint8_t, vector_bool);
REGISTER_VEC_DUPLICATE_SCALAR(vdup, vector_s8, int8_t, vector_bool);
REGISTER_VEC_DUPLICATE_SCALAR(vdup, vector_f16, half, vector_bool);
REGISTER_VEC_DUPLICATE_SCALAR(vdup, vector_f32, float, vector_bool);
REGISTER_VEC_DUPLICATE_SCALAR(vdup, vector_u16, uint16_t, vector_bool);
REGISTER_VEC_DUPLICATE_SCALAR(vdup, vector_u32, uint32_t, vector_bool);
REGISTER_VEC_DUPLICATE_SCALAR(vdup, vector_s16, int16_t, vector_bool);
REGISTER_VEC_DUPLICATE_SCALAR(vdup, vector_s32, int32_t, vector_bool);
REGISTER_VEC_DUPLICATE_SCALAR(vdup, vector_bf16, bfloat16_t, vector_bool);

#if defined (__NPU_ARCH__) && ((__NPU_ARCH__ == 3101) || (__NPU_ARCH__ == 5102) || \
(__NPU_ARCH__ == 3003) || (__NPU_ARCH__ == 3103) || (__NPU_ARCH__ == 3113))
template <typename T, typename T2, typename Mode> void DuplicateCompute(const std::string &dataType, T &dst, T src, T2 pregIndex,
    Mode mode)
{
    ModelFactory &modelFactory = ModelFactory::Instance();
    std::string dtype = dataType.substr(7);
    uint32_t dstIndex = 0;
    uint32_t srcIndex = 0;
    uint32_t pgIndex = 0; // random preg index
    std::vector<uint8_t> &pregBuffer = modelFactory.GetPreg(pregIndex);

    ArchiRegPairList vRegList = {
        { dstIndex, reinterpret_cast<uint8_t *>(dst.data()) },
        { srcIndex, reinterpret_cast<uint8_t *>(src.data()) },
    };
    ArchiRegPairList pRegList = {
        { pgIndex, reinterpret_cast<uint8_t *>(pregBuffer.data()) },
    };
    modelFactory.SetArchiRegisters(RecRegType::VREG, vRegList);
    modelFactory.SetArchiRegisters(RecRegType::PREG, pRegList);

#if defined (__NPU_ARCH__) && ((__NPU_ARCH__ == 3003) || (__NPU_ARCH__ == 3103) || (__NPU_ARCH__ == 3113))
    (void)mode;
    encoding::VecDupsEncoding encoding(dtype, dstIndex, srcIndex, pgIndex);
#else
    uint8_t modeValue = static_cast<uint8_t>(mode == static_cast<uint8_t>(ZEROING_VALUE));
    encoding::VecDupEncoding encoding(dtype, dstIndex, srcIndex, pgIndex, modeValue);
#endif
    modelFactory.Run({encoding.instrValue}, 1);
    ArchiRegPairList resRegLists = {
        { dstIndex, reinterpret_cast<uint8_t *>(dst.data()) },
    };
    modelFactory.GetArchiRegisters(RecRegType::VREG, resRegLists);
}

#define REGISTER_VEC_DUPLICATE(INTRI, TYPE)                                      \
    void INTRI(TYPE &dst, TYPE src, vector_bool preg, int32_t POS, Literal mode) \
    {                                                                            \
        if (POS == 0) {                                                          \
            DuplicateCompute<TYPE>(#TYPE, dst, src, preg, mode);                       \
        }                                                                        \
    }                                                                            \
    void INTRI(TYPE &dst, TYPE src, vector_bool preg, int32_t POS, int32_t mode) \
    {                                                                            \
        if (POS == 0) {                                                          \
            DuplicateCompute<TYPE>(#TYPE, dst, src, preg, mode);                       \
        }                                                                        \
    }

REGISTER_VEC_DUPLICATE(vdup, vector_u8);
REGISTER_VEC_DUPLICATE(vdup, vector_s8);
REGISTER_VEC_DUPLICATE(vdup, vector_u16);
REGISTER_VEC_DUPLICATE(vdup, vector_s16);
REGISTER_VEC_DUPLICATE(vdup, vector_f16);
REGISTER_VEC_DUPLICATE(vdup, vector_bf16);
REGISTER_VEC_DUPLICATE(vdup, vector_u32);
REGISTER_VEC_DUPLICATE(vdup, vector_s32);
REGISTER_VEC_DUPLICATE(vdup, vector_f32);
#endif
} // namespace AscendC