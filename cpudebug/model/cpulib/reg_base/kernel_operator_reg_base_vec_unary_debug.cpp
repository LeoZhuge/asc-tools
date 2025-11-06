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
 * \file kernel_operator_reg_base_vec_unary_debug.cpp
 * \brief
 */
#include "kernel_utils.h"
#include "encoding/instr_encoding.h"
#include "model/model_factory.h"
#include "ascendc_log.h"

namespace AscendC {
template <typename T1, typename T2, typename Mode>
void UnaryCompute(const std::string& intrName, const std::string& dataType,
    T1& dst, T1 src, T2 pregIndex, Mode mode)
{
    (void)(mode);
    ModelFactory& modelFactory = ModelFactory::Instance();
    std::string dtype = dataType.substr(7);
    uint32_t dstIndex = 0;
    uint32_t srcIndex = 1; // random vreg index
    uint32_t pgIndex = 0; // random preg index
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

    if (intrName == "vabs" && (dtype == "s8" || dtype == "s16" || dtype == "s32")) {
        encoding::AbsIntegerEncoding encoding(intrName, dtype, dstIndex, srcIndex, pgIndex); // vabs的数据类型是整数。
        modelFactory.Run({encoding.instrValue}, 1);
        ArchiRegPairList resRegLists = {
            {dstIndex, reinterpret_cast<uint8_t*>(dst.data())},
        };
        modelFactory.GetArchiRegisters(RecRegType::VREG, resRegLists);
    } else {
        encoding::VecUnaryEncoding encoding(intrName, dtype, dstIndex, srcIndex, pgIndex); // vabs的数据类型是浮点。
        modelFactory.Run({encoding.instrValue}, 1);
        ArchiRegPairList resRegLists = {
            {dstIndex, reinterpret_cast<uint8_t*>(dst.data())},
        };
        modelFactory.GetArchiRegisters(RecRegType::VREG, resRegLists);
    }
}

#define REGISTER_VEC_UNARY(INTRI, TYPE, TYPE1)                                  \
    void INTRI(TYPE& dst, TYPE src, TYPE1 preg, Literal mode)        \
    {                                                                            \
        ASCENDC_LOG(ASCENDC_LOG_DEBUG,                                           \
            "%s((%s)dst, (%s)src, (%s)preg);",                        \
            __func__, #TYPE, #TYPE, #TYPE1);                              \
        UnaryCompute<TYPE, TYPE1>(#INTRI, #TYPE, dst, src, preg, mode);  \
    }                                                                \
    void INTRI(TYPE& dst, TYPE src, TYPE1 preg, int32_t mode)        \
    {                                                                            \
        ASCENDC_LOG(ASCENDC_LOG_DEBUG,                                           \
            "%s((%s)dst, (%s)src, (%s)preg);",                        \
            __func__, #TYPE, #TYPE, #TYPE1);                              \
        UnaryCompute<TYPE, TYPE1>(#INTRI, #TYPE, dst, src, preg, mode);  \
    }

REGISTER_VEC_UNARY(vabs, vector_f16, vector_bool);
REGISTER_VEC_UNARY(vrec, vector_f16, vector_bool);
REGISTER_VEC_UNARY(vrsqrt, vector_f16, vector_bool);
REGISTER_VEC_UNARY(vrelu, vector_f16, vector_bool);
REGISTER_VEC_UNARY(vsqrt, vector_f16, vector_bool);
REGISTER_VEC_UNARY(vln, vector_f16, vector_bool);
REGISTER_VEC_UNARY(vexp, vector_f16, vector_bool);
REGISTER_VEC_UNARY(vnot, vector_f16, vector_bool);

REGISTER_VEC_UNARY(vabs, vector_s16, vector_bool);

REGISTER_VEC_UNARY(vabs, vector_f32, vector_bool);
REGISTER_VEC_UNARY(vrec, vector_f32, vector_bool);
REGISTER_VEC_UNARY(vrsqrt, vector_f32, vector_bool);
REGISTER_VEC_UNARY(vrelu, vector_f32, vector_bool);
REGISTER_VEC_UNARY(vsqrt, vector_f32, vector_bool);
REGISTER_VEC_UNARY(vln, vector_f32, vector_bool);
REGISTER_VEC_UNARY(vexp, vector_f32, vector_bool);
REGISTER_VEC_UNARY(vnot, vector_f32, vector_bool);

REGISTER_VEC_UNARY(vabs, vector_s32, vector_bool);
REGISTER_VEC_UNARY(vrelu, vector_s32, vector_bool);
REGISTER_VEC_UNARY(vnot, vector_s32, vector_bool);

REGISTER_VEC_UNARY(vabs, vector_s8, vector_bool);
REGISTER_VEC_UNARY(vnot, vector_s8, vector_bool);

REGISTER_VEC_UNARY(vnot, vector_u8, vector_bool);
REGISTER_VEC_UNARY(vnot, vector_u16, vector_bool);
REGISTER_VEC_UNARY(vnot, vector_s16, vector_bool);
REGISTER_VEC_UNARY(vnot, vector_u32, vector_bool);
REGISTER_VEC_UNARY(vneg, vector_s8, vector_bool);
REGISTER_VEC_UNARY(vneg, vector_s16, vector_bool);
REGISTER_VEC_UNARY(vneg, vector_s32, vector_bool);
REGISTER_VEC_UNARY(vneg, vector_f16, vector_bool);
REGISTER_VEC_UNARY(vneg, vector_f32, vector_bool);
} // namespace AscendC