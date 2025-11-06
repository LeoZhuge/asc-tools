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
#if defined (__NPU_ARCH__) && ((__NPU_ARCH__ == 3101) || (__NPU_ARCH__ == 5102))
#include "kernel_utils.h"
#include "encoding/instr_encoding.h"
#include "model/model_factory.h"
#include "ascendc_log.h"

namespace AscendC {
template <typename T, typename U, typename T1>
void Dhistv2Compute(T src, U& dst, T1 pregIndex, uint32_t mode)
{
    ModelFactory& modelFactory = ModelFactory::Instance();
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
    encoding::Dhistv2Encoding encoding(dstIndex, srcIndex, pgIndex, mode);
    modelFactory.Run({encoding.instrValue}, 1);
 
    ArchiRegPairList resRegLists = {
        {dstIndex, reinterpret_cast<uint8_t*>(dst.data())},
    };
    modelFactory.GetArchiRegisters(RecRegType::VREG, resRegLists);
}

#define REGISTER_DHISTV2(INTRI, SRC_TYPE, DST_TYPE, TYPE1)                                          \
    void INTRI(DST_TYPE& dst, SRC_TYPE src, TYPE1 preg, uint32_t mode)                              \
    {                                                                                               \
        Dhistv2Compute<SRC_TYPE, DST_TYPE, TYPE1>(src, dst, preg, mode);                    \
    }
 
REGISTER_DHISTV2(dhistv2, vector_u8, vector_u16, vector_bool);
 
template <typename T, typename U, typename T1>
void Chistv2Compute(T src, U& dst, T1 pregIndex, uint32_t mode)
{
    ModelFactory& modelFactory = ModelFactory::Instance();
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
    encoding::Chistv2Encoding encoding(dstIndex, srcIndex, pgIndex, mode);
    modelFactory.Run({encoding.instrValue}, 1);
 
    ArchiRegPairList resRegLists = {
        {dstIndex, reinterpret_cast<uint8_t*>(dst.data())},
    };
    modelFactory.GetArchiRegisters(RecRegType::VREG, resRegLists);
}
 
#define REGISTER_CHISTV2(INTRI, SRC_TYPE, DST_TYPE, TYPE1)                                           \
    void INTRI(DST_TYPE& dst, SRC_TYPE src, TYPE1 preg, uint32_t mode)                               \
{                                                                                                    \
        Chistv2Compute<SRC_TYPE, DST_TYPE, TYPE1>(src, dst, preg, mode);                     \
    }
 
REGISTER_CHISTV2(chistv2, vector_u8, vector_u16, vector_bool);
 
} // namespace AscendC

#endif