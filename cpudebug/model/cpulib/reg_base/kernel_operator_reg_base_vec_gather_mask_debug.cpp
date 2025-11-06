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
 * \file kernel_operator_reg_base_vec_gather_mask_debug.cpp
 * \brief
 */
#include "kernel_utils.h"
#include "encoding/instr_encoding.h"
#include "model/model_factory.h"
#include "ascendc_log.h"

namespace AscendC {
template <typename T, typename T1, typename Dist>
void VsqzCompute(const std::string& intrName, const std::string& dataType,
    T& dst, T src, T1 pregIndex, Dist store)
{
    ModelFactory& modelFactory = ModelFactory::Instance();
    std::string dtype = dataType.substr(7);
    uint32_t srcIndex = 1;
    uint32_t pgIndex = 0;
    uint32_t dstIndex = 0;
    std::vector<uint8_t>& pregBuffer = modelFactory.GetPreg(pregIndex);

    ArchiRegPairList vRegLists = {
        {dstIndex, reinterpret_cast<uint8_t*>(dst.data())},
        {srcIndex, reinterpret_cast<uint8_t*>(src.data())},
    };
    ArchiRegPairList pRegLists = {
        {pgIndex, reinterpret_cast<uint8_t*>(pregBuffer.data())},
    };
    modelFactory.SetArchiRegisters(RecRegType::VREG, vRegLists);
    modelFactory.SetArchiRegisters(RecRegType::PREG, pRegLists);
    uint8_t tagP = IsSameType<Dist, Literal>::value ? (store == MODE_STORED ? 0b01 : 0b00) : store;
    encoding::VecSqzEncoding encoding(intrName, dtype, dstIndex, srcIndex, pgIndex, tagP);
    modelFactory.Run({encoding.instrValue}, 1);

    ArchiRegPairList resRegLists = {
        {dstIndex, reinterpret_cast<uint8_t*>(dst.data())},
    };
    modelFactory.GetArchiRegisters(RecRegType::VREG, resRegLists);
}

#define REGISTER_VEC_SQZ(INTRI, TYPE, TYPE1)                                             \
    void INTRI(TYPE& dst, TYPE src, TYPE1 preg, Literal store)                          \
    {                                                                                    \
        ASCENDC_LOG(ASCENDC_LOG_DEBUG,                                                   \
            "%s((%s&)dst, (%s)src, (%s)preg);",                                           \
            __func__, #TYPE, #TYPE, #TYPE1);                                              \
        VsqzCompute<TYPE, TYPE1>(#INTRI, #TYPE, dst, src, preg, store);                  \
    }                                                                                   \
    void INTRI(TYPE& dst, TYPE src, TYPE1 preg, uint32_t store)                          \
    {                                                                                    \
        ASCENDC_LOG(ASCENDC_LOG_DEBUG,                                                   \
            "%s((%s&)dst, (%s)src, (%s)preg);",                                           \
            __func__, #TYPE, #TYPE, #TYPE1);                                               \
        VsqzCompute<TYPE, TYPE1>(#INTRI, #TYPE, dst, src, preg, store);                  \
    }

REGISTER_VEC_SQZ(vsqz, vector_u8, vector_bool);
REGISTER_VEC_SQZ(vsqz, vector_s8, vector_bool);
REGISTER_VEC_SQZ(vsqz, vector_f16, vector_bool);
REGISTER_VEC_SQZ(vsqz, vector_u16, vector_bool);
REGISTER_VEC_SQZ(vsqz, vector_s16, vector_bool);
REGISTER_VEC_SQZ(vsqz, vector_f32, vector_bool);
REGISTER_VEC_SQZ(vsqz, vector_u32, vector_bool);
REGISTER_VEC_SQZ(vsqz, vector_s32, vector_bool);

#if defined (__NPU_ARCH__) && ((__NPU_ARCH__ == 3003) || (__NPU_ARCH__ == 3103) || (__NPU_ARCH__ == 3113))
template <typename T, typename T1>
void VusqzCompute(const std::string& intrName, const std::string& dataType,
    T& dst, T1 pregIndex)
{
    ModelFactory& modelFactory = ModelFactory::Instance();
    std::string dtype = dataType.substr(7);
    uint32_t srcIndex = 1;
    uint32_t pgIndex = 0;
    uint32_t dstIndex = 0;
    std::vector<uint8_t>& pregBuffer = modelFactory.GetPreg(pregIndex);

    ArchiRegPairList vRegLists = {
        {dstIndex, reinterpret_cast<uint8_t*>(dst.data())},
    };
    ArchiRegPairList pRegLists = {
        {pgIndex, reinterpret_cast<uint8_t*>(pregBuffer.data())},
    };
    modelFactory.SetArchiRegisters(RecRegType::VREG, vRegLists);
    modelFactory.SetArchiRegisters(RecRegType::PREG, pRegLists);
    encoding::VecUsqzEncoding encoding(intrName, dtype, dstIndex, pgIndex);
    modelFactory.Run({encoding.instrValue}, 1);

    ArchiRegPairList resRegLists = {
        {dstIndex, reinterpret_cast<uint8_t*>(dst.data())},
    };
    modelFactory.GetArchiRegisters(RecRegType::VREG, resRegLists);
}

#define REGISTER_VEC_USQZ(INTRI, TYPE, TYPE1)                                             \
    void INTRI(TYPE& dst, TYPE1 preg)                                                     \
    {                                                                                     \
        ASCENDC_LOG(ASCENDC_LOG_DEBUG,                                                    \
            "%s((%s)dst, (%s)preg);",                                                     \
            __func__, #TYPE, #TYPE1);                                                     \
        VusqzCompute<TYPE, TYPE1>(#INTRI, #TYPE, dst, preg);                              \
    }

REGISTER_VEC_USQZ(vusqz, vector_u8, vector_bool);
REGISTER_VEC_USQZ(vusqz, vector_s8, vector_bool);
REGISTER_VEC_USQZ(vusqz, vector_u16, vector_bool);
REGISTER_VEC_USQZ(vusqz, vector_s16, vector_bool);
REGISTER_VEC_USQZ(vusqz, vector_u32, vector_bool);
REGISTER_VEC_USQZ(vusqz, vector_s32, vector_bool);
#endif

namespace {
void SprclrCompute(uint32_t sprId)
{
    ModelFactory& modelFactory = ModelFactory::Instance();
    encoding::VecSprclrEncoding encoding(sprId);
    modelFactory.Run({encoding.instrValue}, 1);
}
}

#define REGISTER_SPRCLR(INTRI)                                                           \
    void INTRI(Literal sprId)                                                            \
    {                                                                                    \
        SprclrCompute(sprId);                                                            \
    }                                                                                    \
    void INTRI(uint32_t sprId)                                                            \
    {                                                                                    \
        SprclrCompute(sprId);                                                            \
    }

REGISTER_SPRCLR(sprclr);
} // namespace AscendC
