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
 * \file kernel_operator_reg_base_vec_mask_debug.cpp
 * \brief
 */
#include "kernel_utils.h"
#include "encoding/instr_encoding.h"
#include "model/model_factory.h"
#include "ascendc_log.h"

namespace AscendC {
template <typename T, typename T1>
void PregCompute(const std::string& intrName, T& pdIndex, T pnIndex, T1 pmIndex, T pgIndex)
{
    ModelFactory& modelFactory = ModelFactory::Instance();
    pdIndex = modelFactory.GetNewPregIndex();
    std::vector<uint8_t>& pdBuffer = modelFactory.GetPreg(pdIndex);
    std::vector<uint8_t>& pnBuffer = modelFactory.GetPreg(pnIndex);
    std::vector<uint8_t>& pgBuffer = modelFactory.GetPreg(pgIndex);

    // index 0 is remained for pnot
    uint32_t pdModelIndex = 1;
    uint32_t pnModelIndex = 2;
    uint32_t pmModelIndex = 0;
    uint32_t pgModelIndex = 3;

    std::vector<std::pair<std::uint32_t, uint8_t*>> pRegLists = {
        {pdModelIndex, reinterpret_cast<uint8_t*>(pdBuffer.data())},
        {pnModelIndex, reinterpret_cast<uint8_t*>(pnBuffer.data())},
        {pgModelIndex, reinterpret_cast<uint8_t*>(pgBuffer.data())},
    };
    if (intrName != "pnot") {
        std::vector<uint8_t>& pmBuffer = modelFactory.GetPreg(pmIndex);
        pRegLists.push_back({pmModelIndex, reinterpret_cast<uint8_t*>(pmBuffer.data())});
    }

    modelFactory.SetArchiRegisters(RecRegType::PREG, pRegLists);
    encoding::VecPregEncoding encoding(intrName, pdModelIndex, pnModelIndex, pmModelIndex, pgModelIndex);
    modelFactory.Run({encoding.instrValue}, 1);

    ArchiRegPairList resRegLists = {
        {pdModelIndex, reinterpret_cast<uint8_t*>(pdBuffer.data())},
    };
    modelFactory.GetArchiRegisters(RecRegType::PREG, resRegLists);
}

#define REGISTER_VEC_PREG(INTRI)                                                 \
    void INTRI(vector_bool& pd, vector_bool pn, vector_bool pm, vector_bool pg)  \
    {                                                                            \
        PregCompute(#INTRI, pd, pn, pm, pg);                                     \
    }

REGISTER_VEC_PREG(pand);
REGISTER_VEC_PREG(por);
REGISTER_VEC_PREG(pxor);
REGISTER_VEC_PREG(psel);
REGISTER_VEC_PREG(pset);

void pnot(vector_bool& pd, vector_bool pn, vector_bool pg)
{
    PregCompute("pnot", pd, pn, 0, pg);
}
} // namespace AscendC
