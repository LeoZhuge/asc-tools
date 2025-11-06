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
 * \file kernel_operator_set_atomic_add_debug.cpp
 * \brief
 */
#include <bitset>
#include <string>
#include "kernel_utils.h"
#include "encoding/instr_encoding.h"
#include "model/model_factory.h"
#include "ascendc_log.h"

#if defined(__NPU_ARCH__) &&                                                \
    ((__NPU_ARCH__ == 2201) || (__NPU_ARCH__ == 3002) ||                    \
     (__NPU_ARCH__ == 3102) || (__NPU_ARCH__ == 3101) ||                    \
     (__NPU_ARCH__ == 5102))
constexpr uint64_t ATOMIC_CTRL_BUFFER = 6;
#else
constexpr uint64_t ATOMIC_CTRL_BUFFER = 60;
#endif
constexpr uint64_t ATOMIC_CTRL_BUFFER_NEW = 6;

static const std::map<std::string, uint32_t> TYPE_LEN_MAP {
    { "f32", 4 }, { "f16", 2 }, { "bf16", 2 }, { "s32", 4 }, { "s16", 2 },
    { "s8", 1 }, { "none", 0 }
};

constexpr uint64_t ATOMIC_CTRL_SATURATION = 48;

constexpr uint64_t ATOMIC_CTRL_OP_TYPE = 9;
enum AtomicType {
    SUM,
    MAX,
    MIN
};
extern AtomicType g_atomicType;
namespace AscendC {
void ClearBit(uint64_t& ctrlValue, uint64_t idx)
{
    (ctrlValue) &=~ (1ll << (idx));
}

void SetBit(uint64_t& ctrlValue, uint64_t idx)
{
    (ctrlValue) |= (1ll << (idx));
}

#if defined (__NPU_ARCH__) && ((__NPU_ARCH__ == 2201) || (__NPU_ARCH__ == 3002) ||                      \
     (__NPU_ARCH__ == 3102) || (__NPU_ARCH__ == 3101) || (__NPU_ARCH__ == 5102) ||                      \
     (__NPU_ARCH__ == 3103) || (__NPU_ARCH__ == 3113))
void AtomicCompute(const std::string intriName)
{
    ModelFactory& modelFactory = ModelFactory::Instance();
    std::string atomicDataType = intriName.substr(11);
    modelFactory.atomicDType_ = TYPE_LEN_MAP.at(atomicDataType);

#if defined (__NPU_ARCH__) && (__NPU_ARCH__ == 5102)
    AscendC::ModelFactory::Instance().SetSubCoreId(0);
#elif defined (__NPU_ARCH__) && ((__NPU_ARCH__ == 1001) || (__NPU_ARCH__ == 2002) || (__NPU_ARCH__ == 2201))
    if ASCEND_IS_AIC {
        AscendC::ModelFactory::Instance().SetSubCoreId(0);
    } else if ASCEND_IS_AIV {
        AscendC::ModelFactory::Instance().SetSubCoreId(1);
    }
#elif defined (__NPU_ARCH__) && __NPU_ARCH__ == 3002
    AscendC::ModelFactory::Instance().SetSubCoreId(1);
#elif defined (__NPU_ARCH__) && __NPU_ARCH__ == 3102
    AscendC::ModelFactory::Instance().SetSubCoreId(0);
#elif defined (__NPU_ARCH__) && __NPU_ARCH__ == 3101
    if ASCEND_IS_AIC {
        AscendC::ModelFactory::Instance().SetSubCoreId(0);
    } else if ASCEND_IS_AIV {
        AscendC::ModelFactory::Instance().SetSubCoreId(1);
    }
#elif defined (__NPU_ARCH__) && ((__NPU_ARCH__ == 3103) || (__NPU_ARCH__ == 3113))
    AscendC::ModelFactory::Instance().SetSubCoreId(0);
#endif

    uint64_t ctrlValue = 0;
    modelFactory.GetSPRRegister("CTRL", &ctrlValue);
    std::vector<int> atomicCtrl = encoding::GlobalParams::Instance().atomicMap.at(atomicDataType);
    std::vector<int> atomicOperationType = encoding::GlobalParams::Instance().atomicOpTypeMap.at(g_atomicType);
#if defined (__NPU_ARCH__) && ((__NPU_ARCH__ == 3003) || (__NPU_ARCH__ == 3103) || (__NPU_ARCH__ == 3113))
    if (atomicDataType.compare("f16") == 0 || atomicDataType.compare("bf16") == 0) {
        // Saturation control of BF16/FP16 computation
        SetBit(ctrlValue, ATOMIC_CTRL_SATURATION);
    }
#endif
    for (uint64_t i = 0; i < atomicOperationType.size(); ++i) {
        if (atomicOperationType[i] == 0) {
            ClearBit(ctrlValue, ATOMIC_CTRL_OP_TYPE + i);
        } else {
            SetBit(ctrlValue, ATOMIC_CTRL_OP_TYPE + i);
        }
    }
    for (uint64_t i = 0; i < atomicCtrl.size(); ++i) {
        if (atomicCtrl[i] == 0) {
            ClearBit(ctrlValue, ATOMIC_CTRL_BUFFER + i);
        } else {
            SetBit(ctrlValue, ATOMIC_CTRL_BUFFER + i);
        }
    }

    SPRRegPairList sprRegPairList = {
        {"CTRL", ctrlValue},
    };

    modelFactory.SetSPRRegisters(sprRegPairList);
}
#endif

#if defined (__NPU_ARCH__) && __NPU_ARCH__ == 2002
void AtomicCompute(const std::string intriName)
{
    ModelFactory& modelFactory = ModelFactory::Instance();
    std::string atomicDataType = intriName.substr(11);
    if (atomicDataType != "none") {
        g_isAtomic = true;
    }
    modelFactory.atomicDType_ = TYPE_LEN_MAP.at(atomicDataType);

    uint64_t ctrlValue = 0;
    modelFactory.GetSPRRegister("CTRL", &ctrlValue);
    std::vector<int> atomicCtrl = encoding::GlobalParams::Instance().atomicMap.at(atomicDataType);
    for (uint64_t i = 0; i < atomicCtrl.size(); ++i) {
        if (atomicCtrl[i] == 0) {
            ClearBit(ctrlValue, ATOMIC_CTRL_BUFFER + i);
        } else {
            SetBit(ctrlValue, ATOMIC_CTRL_BUFFER + i);
        }
    }

    SPRRegPairList sprRegPairList = {
        {"CTRL", ctrlValue},
    };

    modelFactory.SetSPRRegisters(sprRegPairList);
}
#endif


#define REGISTER_SET_ATOMIC(INTRI)                                                                        \
    void INTRI()                                                                                          \
    {                                                                                                     \
        ASCENDC_LOG(ASCENDC_LOG_DEBUG, "%s();", __func__);                                                \
        AtomicCompute(#INTRI);                                                                            \
    }
#if defined (__NPU_ARCH__) && ((__NPU_ARCH__ == 2201) || (__NPU_ARCH__ == 3002) ||                        \
     (__NPU_ARCH__ == 3102) || (__NPU_ARCH__ == 3101) ||                                                  \
     __NPU_ARCH__ == 2002 || (__NPU_ARCH__ == 5102))
REGISTER_SET_ATOMIC(set_atomic_none);
REGISTER_SET_ATOMIC(set_atomic_f32);
REGISTER_SET_ATOMIC(set_atomic_f16);
REGISTER_SET_ATOMIC(set_atomic_s16);
#endif

#if defined (__NPU_ARCH__) && ((__NPU_ARCH__ == 2201) || (__NPU_ARCH__ == 3002) ||                       \
     (__NPU_ARCH__ == 3102) || (__NPU_ARCH__ == 3101) || (__NPU_ARCH__ == 5102))
REGISTER_SET_ATOMIC(set_atomic_bf16);
REGISTER_SET_ATOMIC(set_atomic_s8);
REGISTER_SET_ATOMIC(set_atomic_s32);
#endif
} // namespace AscendC