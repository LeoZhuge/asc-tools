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
 * \file kernel_operator_set_aipp_debug.cpp
 * \brief
 */
#include <bitset>
#include "kernel_utils.h"
#include "encoding/instr_encoding.h"
#include "model/model_factory.h"
#include "ascendc_log.h"

namespace AscendC {
#if defined (__NPU_ARCH__) && ((__NPU_ARCH__ == 2201) || (__NPU_ARCH__ == 2002) || (__NPU_ARCH__ == 3002))
void SetAippCompute(const std::string intriName, uint64_t config)
{
    ModelFactory& modelFactory = ModelFactory::Instance();
    SPRRegPairList sprRegPairList = {
        {intriName, config},
    };
#if defined (__NPU_ARCH__) && __NPU_ARCH__ == 3002
    modelFactory.SetSubCoreId(0); // set subcore id to 0 to access L1
#endif // __NPU_ARCH__ == 3002
    modelFactory.SetSPRRegisters(sprRegPairList);
}

#define REGISTER_SET_AIPP(AIPP_ID)                                                                        \
    void set_aipp_spr_##AIPP_ID(uint64_t config)                                                          \
    {                                                                                                     \
        ASCENDC_LOG(ASCENDC_LOG_DEBUG, "%s();", __func__);                                                \
        SetAippCompute("AIPP_SPR_" #AIPP_ID, config);                                                     \
    }

REGISTER_SET_AIPP(0)
REGISTER_SET_AIPP(1)
REGISTER_SET_AIPP(2)
REGISTER_SET_AIPP(3)
REGISTER_SET_AIPP(4)
REGISTER_SET_AIPP(5)
REGISTER_SET_AIPP(6)
REGISTER_SET_AIPP(7)
REGISTER_SET_AIPP(8)
REGISTER_SET_AIPP(9)
#if defined (__NPU_ARCH__) && __NPU_ARCH__ == 3002
REGISTER_SET_AIPP(18)
REGISTER_SET_AIPP(19)
REGISTER_SET_AIPP(20)
REGISTER_SET_AIPP(21)
#endif // (__NPU_ARCH__ == 3002)
#endif // (__NPU_ARCH__ == 2201) || (__NPU_ARCH__ == 2002) || (__NPU_ARCH__ == 3002)
} // namespace AscendC
