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
 * \file kernel_operator_vec_scatter_debug.cpp
 * \brief
 */
#include "kernel_utils.h"
#include "encoding/instr_encoding.h"
#include "model/model_factory.h"
#include "ascendc_log.h"

namespace AscendC {
#if defined (__NPU_ARCH__) && __NPU_ARCH__ == 2002
template <typename T>
void ScatterCompute(const std::string& intrName, const std::string& dataType, uint32_t* dstOffsetLocal, T* src,
    uint64_t config)
{
    ModelFactory& modelFactory = ModelFactory::Instance();
    modelFactory.SetSubCoreId(1);

    uint8_t srcRepeatStride = ((config >> 40) & 0xFF);
    uint8_t repeat = ((config >> 56) & 0xFF);
    int c0Count = ONE_BLK_SIZE / sizeof(T);
    uint16_t srcBlockStride  = 1;
    uint64_t srcLen = modelFactory.GetVectorExtent(repeat, srcBlockStride, srcRepeatStride, c0Count);
    uint64_t dstLen = modelFactory.GetScatterDstLength();
    uint64_t offsetBaseLen = 128;
    uint64_t offsetLen = static_cast<uint64_t>(repeat) * offsetBaseLen;
    uint64_t writeMemAddr = 0;
    uint64_t readMemAddr0 = writeMemAddr + srcLen * sizeof(T);
    uint64_t readMemAddr1 = readMemAddr0 + dstLen * sizeof(T);

    encoding::ScatterEncoding encoding(intrName, dataType, readMemAddr0, srcRepeatStride, repeat);
    GPRRegPairList gprRegPairList{
        { static_cast<uint64_t>(encoding.xd), readMemAddr1 },
        { static_cast<uint64_t>(encoding.xn), writeMemAddr },
        { static_cast<uint64_t>(encoding.xt), encoding.xtValue },
    };
    SPRRegPairList sprRegPairList{ { "MASK0", modelFactory.GetMaskLow() }, { "MASK1", modelFactory.GetMaskHigh() } };

    modelFactory.SetGPRRegisters(gprRegPairList);
    modelFactory.SetSPRRegisters(sprRegPairList);
    uint64_t cpuDst0Addr = modelFactory.GetScatterDstAddr();
    modelFactory.SetInput(readMemAddr0, PVMemScope::UB, reinterpret_cast<void*>(cpuDst0Addr), dstLen * sizeof(T));
    modelFactory.SetInput(readMemAddr1, PVMemScope::UB, dstOffsetLocal, offsetLen * sizeof(uint32_t));
    modelFactory.SetInput(writeMemAddr, PVMemScope::UB, src, srcLen * sizeof(T));
    modelFactory.Run(encoding.instrValue);
    modelFactory.GetOutput(readMemAddr0, PVMemScope::UB, reinterpret_cast<void*>(cpuDst0Addr), dstLen * sizeof(T));
}

#define REGISTER_VEC_SCATTER(INSTR, TYPE)                                            \
    void INSTR(uint32_t* dstOffsetLocal, TYPE* src, uint64_t config)                 \
    {                                                                                \
        ASCENDC_LOG(ASCENDC_LOG_DEBUG,                                               \
            "(__ubuf__ int32_t*)dstOffsetLocal, %s((__ubuf__ %s*)src, config=%lu)",  \
            __func__, #TYPE, config);                                                \
        ScatterCompute(#INSTR, #TYPE, dstOffsetLocal, src, config);                  \
    }

REGISTER_VEC_SCATTER(vscatter, uint16_t)
REGISTER_VEC_SCATTER(vscatter, uint32_t)
#endif
} // namespace AscendC
