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

namespace AscendC {
const std::map<std::string, uint8_t> REDUCE_TYPE_MAP{
    { "vcgmin", 0b0111 }, { "vcgmax", 0b0110 }, { "vcgadd", 0b0101 }, { "vcpadd", 0b1000 },
    { "vcmax", 0b0011 },  { "vcmin", 0b0100 },  { "vcadd", 0b0010 },
};

template <typename T1, typename T2>
void ReduceCompute(const std::string& intrName, const std::string& dataType, T1& dst, T1 &src, T2 pregIndex)
{
    ModelFactory& modelFactory = ModelFactory::Instance();
    std::string dtype = dataType.substr(7);
    uint32_t dstIndex = 0;
    uint32_t srcIndex = 1; // random vreg index
    uint32_t pgIndex = 0; // random preg index

    std::vector<uint8_t>& pregBuffer = modelFactory.GetPreg(pregIndex);
    ArchiRegPairList vRegLists = {
        { dstIndex, reinterpret_cast<uint8_t*>(dst.data()) },
        { srcIndex, reinterpret_cast<uint8_t*>(src.data()) },
    };
    ArchiRegPairList pRegLists = {
        { pgIndex, reinterpret_cast<uint8_t*>(pregBuffer.data()) },
    };

    modelFactory.SetArchiRegisters(RecRegType::VREG, vRegLists);

    modelFactory.SetArchiRegisters(RecRegType::PREG, pRegLists);

    encoding::VecReduceEncoding encoding(intrName, dtype, dstIndex, srcIndex, pgIndex, REDUCE_TYPE_MAP.at(intrName));

    modelFactory.Run({ encoding.instrValue }, 1);
    ArchiRegPairList resRegLists = {
        { dstIndex, reinterpret_cast<uint8_t*>(dst.data()) },
    };
    modelFactory.GetArchiRegisters(RecRegType::VREG, resRegLists);
}

#define REGISTER_VEC_REDUCE(INTRI, TYPE, TYPE1)                                                            \
    void INTRI(TYPE& dst, TYPE src, TYPE1 preg, Literal mode)                                              \
    {                                                                                                      \
        (void)(mode);                                                                                      \
        ASCENDC_LOG(ASCENDC_LOG_DEBUG, "%s((%s)dst, (%s)src, (%s)preg);", __func__, #TYPE, #TYPE, #TYPE1); \
        ReduceCompute<TYPE, TYPE1>(#INTRI, #TYPE, dst, src, preg);                                         \
    }                                                                                                      \
    void INTRI(TYPE& dst, TYPE src, TYPE1 preg, int32_t mode)                                              \
    {                                                                                                      \
        (void)(mode);                                                                                      \
        ASCENDC_LOG(ASCENDC_LOG_DEBUG, "%s((%s)dst, (%s)src, (%s)preg);", __func__, #TYPE, #TYPE, #TYPE1); \
        ReduceCompute<TYPE, TYPE1>(#INTRI, #TYPE, dst, src, preg);                                         \
    }

REGISTER_VEC_REDUCE(vcmax, vector_f16, vector_bool);
REGISTER_VEC_REDUCE(vcmax, vector_f32, vector_bool);
REGISTER_VEC_REDUCE(vcmax, vector_s16, vector_bool);
REGISTER_VEC_REDUCE(vcmax, vector_s32, vector_bool);
REGISTER_VEC_REDUCE(vcmax, vector_u16, vector_bool);
REGISTER_VEC_REDUCE(vcmax, vector_u32, vector_bool);
REGISTER_VEC_REDUCE(vcmin, vector_f16, vector_bool);
REGISTER_VEC_REDUCE(vcmin, vector_f32, vector_bool);
REGISTER_VEC_REDUCE(vcmin, vector_s16, vector_bool);
REGISTER_VEC_REDUCE(vcmin, vector_s32, vector_bool);
REGISTER_VEC_REDUCE(vcmin, vector_u16, vector_bool);
REGISTER_VEC_REDUCE(vcmin, vector_u32, vector_bool);
REGISTER_VEC_REDUCE(vcgadd, vector_f16, vector_bool);
REGISTER_VEC_REDUCE(vcgadd, vector_f32, vector_bool);
REGISTER_VEC_REDUCE(vcgadd, vector_s16, vector_bool);
REGISTER_VEC_REDUCE(vcgadd, vector_u16, vector_bool);
REGISTER_VEC_REDUCE(vcgadd, vector_s32, vector_bool);
REGISTER_VEC_REDUCE(vcgadd, vector_u32, vector_bool);
REGISTER_VEC_REDUCE(vcgmax, vector_f16, vector_bool);
REGISTER_VEC_REDUCE(vcgmax, vector_f32, vector_bool);
REGISTER_VEC_REDUCE(vcgmax, vector_s16, vector_bool);
REGISTER_VEC_REDUCE(vcgmax, vector_u16, vector_bool);
REGISTER_VEC_REDUCE(vcgmax, vector_s32, vector_bool);
REGISTER_VEC_REDUCE(vcgmax, vector_u32, vector_bool);
REGISTER_VEC_REDUCE(vcgmin, vector_f16, vector_bool);
REGISTER_VEC_REDUCE(vcgmin, vector_f32, vector_bool);
REGISTER_VEC_REDUCE(vcgmin, vector_s16, vector_bool);
REGISTER_VEC_REDUCE(vcgmin, vector_u16, vector_bool);
REGISTER_VEC_REDUCE(vcgmin, vector_s32, vector_bool);
REGISTER_VEC_REDUCE(vcgmin, vector_u32, vector_bool);

REGISTER_VEC_REDUCE(vcpadd, vector_f16, vector_bool);
REGISTER_VEC_REDUCE(vcpadd, vector_f32, vector_bool);


template <typename T1, typename T2>
void ReduceAddCompute(const std::string& intrName, const std::string& dataType, T1& dst, T2 &src, vector_bool pregIndex)
{
    ModelFactory& modelFactory = ModelFactory::Instance();
    std::string dtype = dataType.substr(7);
    uint32_t dstIdx = 0;
    uint32_t pgIndex = 0; // random preg index
    uint32_t srcIdx = 1; // random vreg index

    std::vector<uint8_t>& pregBuffer = modelFactory.GetPreg(pregIndex);
    ArchiRegPairList vRegList = {
        { dstIdx, reinterpret_cast<uint8_t*>(dst.data()) },
        { srcIdx, reinterpret_cast<uint8_t*>(src.data()) },
    };
    ArchiRegPairList pRegList = {
        { pgIndex, reinterpret_cast<uint8_t*>(pregBuffer.data()) },
    };

    modelFactory.SetArchiRegisters(RecRegType::VREG, vRegList);

    modelFactory.SetArchiRegisters(RecRegType::PREG, pRegList);

    encoding::VecReduceEncoding encoding(intrName, dtype, dstIdx, srcIdx, pgIndex, REDUCE_TYPE_MAP.at(intrName));

    modelFactory.Run({ encoding.instrValue }, 1);
    ArchiRegPairList resRegLists = {
        { dstIdx, reinterpret_cast<uint8_t*>(dst.data()) },
    };
    modelFactory.GetArchiRegisters(RecRegType::VREG, resRegLists);
}

#define REGISTER_MICRO_VEC_REDUCE(INTRI, TYPE, TYPE1)                                                            \
    void INTRI(TYPE& dst, TYPE1 src, vector_bool preg, Literal mode)                                             \
    {                                                                                                            \
        ASCENDC_LOG(ASCENDC_LOG_DEBUG, "%s((%s)dst, (%s)src, (%s)preg);", __func__, #TYPE, #TYPE, #TYPE1);       \
        (void)mode;                                                                                              \
        ReduceAddCompute<TYPE, TYPE1>(#INTRI, #TYPE1, dst, src, preg);                                           \
    }                                                                                                            \
    void INTRI(TYPE& dst, TYPE1 src, vector_bool preg, int32_t mode)                                             \
    {                                                                                                            \
        ASCENDC_LOG(ASCENDC_LOG_DEBUG, "%s((%s)dst, (%s)src, (%s)preg);", __func__, #TYPE, #TYPE, #TYPE1);       \
        (void)mode;                                                                                              \
        ReduceAddCompute<TYPE, TYPE1>(#INTRI, #TYPE1, dst, src, preg);                                           \
    }
REGISTER_MICRO_VEC_REDUCE(vcadd, vector_f16, vector_f16);
REGISTER_MICRO_VEC_REDUCE(vcadd, vector_f32, vector_f32);
REGISTER_MICRO_VEC_REDUCE(vcadd, vector_u32, vector_u32);
REGISTER_MICRO_VEC_REDUCE(vcadd, vector_u32, vector_u16);
REGISTER_MICRO_VEC_REDUCE(vcadd, vector_s32, vector_s32);
REGISTER_MICRO_VEC_REDUCE(vcadd, vector_s32, vector_s16);
} // namespace AscendC
