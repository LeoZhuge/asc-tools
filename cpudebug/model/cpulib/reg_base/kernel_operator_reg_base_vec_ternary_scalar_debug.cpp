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
 * \file kernel_operator_reg_base_vec_ternary_scalar_debug.cpp
 * \brief
 */
#include "kernel_utils.h"
#include "encoding/instr_encoding.h"
#include "model/model_factory.h"
#include "ascendc_log.h"

namespace AscendC {
#if defined (__NPU_ARCH__) && ((__NPU_ARCH__ == 3101) || (__NPU_ARCH__ == 5102))
constexpr uint32_t RANDOM_SREG_INDEX = 70;

template <typename T1, typename T2, typename T3, typename Mode>
void ScalarTernaryCompute(const std::string& intrName, const std::string& dataType,
    T1& dst, T1 src0, T2 scalar, T3 pregIndex, Mode mode)
{
    (void)(mode);
    (void)(intrName);
    ModelFactory& modelFactory = ModelFactory::Instance();
    std::string dtype = dataType.substr(7);
    uint32_t dstIndex = 0;
    uint32_t src0Index = 1; // random vreg index
    uint32_t scalarIndex = RANDOM_SREG_INDEX; // random vreg index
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
    encoding::AxpyEncoding encoding(intrName, dtype, dstIndex, src0Index, scalarIndex, pgIndex);
 
    modelFactory.Run({encoding.instrValue}, 1);
    ArchiRegPairList resRegLists = {
        {dstIndex, reinterpret_cast<uint8_t*>(dst.data())},
    };
    modelFactory.GetArchiRegisters(RecRegType::VREG, resRegLists);
}
 
#define REGISTER_SCALAR_TERNARY(INTRI, TYPE, SCALAR_TYPE, TYPE1)                                                \
    void INTRI(TYPE& dst, TYPE src0, SCALAR_TYPE scalar, TYPE1 preg, Literal mode)                              \
    {                                                                                                           \
        ASCENDC_LOG(ASCENDC_LOG_DEBUG,                                                                          \
            "%s((%s)dst, (%s)src0, (%s)scalar, (%s)preg);",                                                     \
            __func__, #TYPE, #TYPE, #SCALAR_TYPE, #TYPE1);                                                      \
        ScalarTernaryCompute<TYPE, SCALAR_TYPE, TYPE1>(#INTRI, #TYPE, dst, src0, scalar, preg, mode);           \
    }                                                                                                           \
    void INTRI(TYPE& dst, TYPE src0, SCALAR_TYPE scalar, TYPE1 preg, int32_t mode)                              \
    {                                                                                                           \
        ASCENDC_LOG(ASCENDC_LOG_DEBUG,                                                                          \
            "%s((%s)dst, (%s)src0, (%s)scalar, (%s)preg);",                                                     \
            __func__, #TYPE, #TYPE, #SCALAR_TYPE, #TYPE1);                                                      \
        ScalarTernaryCompute<TYPE, SCALAR_TYPE, TYPE1>(#INTRI, #TYPE, dst, src0, scalar, preg, mode);           \
    }

REGISTER_SCALAR_TERNARY(vaxpy, vector_f16, half, vector_bool);
REGISTER_SCALAR_TERNARY(vaxpy, vector_f32, float, vector_bool);
#endif // __NPU_ARCH__ == 3101
} // namespace AscendC
