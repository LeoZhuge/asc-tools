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
 * \file kernel_operator_vec_gather_debug.cpp
 * \brief
 */
#include "kernel_utils.h"
#include "encoding/instr_encoding.h"
#include "model/model_factory.h"
#include "ascendc_log.h"

namespace AscendC {
#if defined (__NPU_ARCH__) && ((__NPU_ARCH__ == 2201) || (__NPU_ARCH__ == 3002) ||                       \
     (__NPU_ARCH__ == 3102) || (__NPU_ARCH__ == 3101) || (__NPU_ARCH__ == 5102))
template <typename T>
void GatherCompute(const std::string& intrName, const std::string& dataType, T* dst, uint32_t* offset,
    const uint32_t offsetAddr, uint8_t repeat, uint8_t dstBlockStride, uint16_t dstRepeatStride)
{
    (void)(offsetAddr);
    ModelFactory& modelFactory = ModelFactory::Instance();
    modelFactory.SetSubCoreId(1);

    int c0Count = ONE_BLK_SIZE / sizeof(T);
    uint64_t dstLen = modelFactory.GetVectorExtent(repeat, dstBlockStride, dstRepeatStride, c0Count);
    uint64_t src0Len = modelFactory.GetGatherSrcLength();
    uint64_t offsetLen = static_cast<uint64_t>(repeat) * 8;

    uint64_t readMemAddr = 0;
    uint64_t writeMemAddr0 = readMemAddr + dstLen * sizeof(T);
    uint64_t writeMemAddr1 = writeMemAddr0 + src0Len * sizeof(T);
    uint8_t dstRepeatStride0 = (dstRepeatStride & 0xff);
    uint8_t dstRepeatStride1 = ((dstRepeatStride >> 8) & 0xf);

    encoding::VecGatherEncoding encoding(intrName, dataType, writeMemAddr0,
        repeat, dstBlockStride, dstRepeatStride0, dstRepeatStride1);
    GPRRegPairList gprRegPairList {
        { static_cast<uint64_t>(encoding.xd), readMemAddr },
        { static_cast<uint64_t>(encoding.xn), writeMemAddr1 },
        { static_cast<uint64_t>(encoding.xt), encoding.xtValue },
    };

    modelFactory.SetGPRRegisters(gprRegPairList);
    uint64_t cpuSrc0Addr = modelFactory.GetGatherSrcAddr();
    modelFactory.SetInput(writeMemAddr0, PVMemScope::UB, reinterpret_cast<void*>(cpuSrc0Addr), src0Len * sizeof(T));
    modelFactory.SetInput(writeMemAddr1, PVMemScope::UB, offset, offsetLen * sizeof(int32_t));
    modelFactory.SetInput(readMemAddr, PVMemScope::UB, dst, dstLen * sizeof(T));
    modelFactory.Run(encoding.instrValue);
    modelFactory.GetOutput(readMemAddr, PVMemScope::UB, dst, dstLen * sizeof(T));
}

#define REGISTER_VEC_GATHERB(INSTR, TYPE)                                                                      \
    void INSTR(TYPE* dst, uint32_t* offset, const uint32_t offsetAddr,                                         \
        const uint16_t dstRepeatStride, const uint8_t dstBlockStride, const uint8_t repeat)                    \
    {                                                                                                          \
        ASCENDC_LOG(ASCENDC_LOG_DEBUG,                                                                               \
            "%s((__ubuf__ %s*)dst, (__ubuf__ int32_t*)offset, repeat=%hhu, "                                   \
            "dstBlockStride=%hhu, dstRepeatStride=%hu)",                                                      \
            __func__, #TYPE, repeat, dstBlockStride, dstRepeatStride);                                         \
        GatherCompute(#INSTR, #TYPE, dst, offset, offsetAddr, repeat, dstBlockStride, dstRepeatStride);        \
    }

REGISTER_VEC_GATHERB(vgatherb, uint16_t)
REGISTER_VEC_GATHERB(vgatherb, uint32_t)
#endif

#if defined (__NPU_ARCH__) && ((__NPU_ARCH__ == 2201) || (__NPU_ARCH__ == 3002) ||                       \
     (__NPU_ARCH__ == 3102) || (__NPU_ARCH__ == 3101) ||                                                \
    __NPU_ARCH__ == 2002 || (__NPU_ARCH__ == 5102))
template <typename T>
void GatherCompute(const std::string &intrName, const std::string &dataType, T *dst, uint32_t *offset,
    const uint32_t offsetAddr, uint16_t dstRepeatStride, uint8_t repeat)
{
    (void)(offsetAddr);
    ModelFactory &modelFactory = ModelFactory::Instance();
    modelFactory.SetSubCoreId(1);
    uint64_t srcLen = modelFactory.GetGatherSrcLength();
    uint64_t dstLen = srcLen;
    uint64_t offsetLen = static_cast<uint64_t>(repeat) * 128;
    uint64_t readMemAddr = 0;
    uint64_t writeMemAddr0 = readMemAddr + dstLen * sizeof(T);
    uint64_t writeMemAddr1 = writeMemAddr0 + srcLen * sizeof(T);

    encoding::GatherEncoding encoding(intrName, dataType, writeMemAddr0, dstRepeatStride, repeat);
    GPRRegPairList gprRegPairList{
        { static_cast<uint64_t>(encoding.xd), readMemAddr },
        { static_cast<uint64_t>(encoding.xn), writeMemAddr1 },
        { static_cast<uint64_t>(encoding.xt), encoding.xtValue },
    };
    SPRRegPairList sprRegPairList { { "MASK0", modelFactory.GetMaskLow() }, { "MASK1", modelFactory.GetMaskHigh() } };
    
    modelFactory.SetGPRRegisters(gprRegPairList);
    modelFactory.SetSPRRegisters(sprRegPairList);
    uint64_t cpuSrc0Addr = modelFactory.GetGatherSrcAddr();
    modelFactory.SetInput(writeMemAddr0, PVMemScope::UB, reinterpret_cast<void *>(cpuSrc0Addr), srcLen * sizeof(T));
    modelFactory.SetInput(writeMemAddr1, PVMemScope::UB, offset, offsetLen * sizeof(uint32_t));
    modelFactory.SetInput(readMemAddr, PVMemScope::UB, dst, dstLen * sizeof(T));
    modelFactory.Run(encoding.instrValue);
    modelFactory.GetOutput(readMemAddr, PVMemScope::UB, dst, dstLen * sizeof(T));
}
#endif

#if defined (__NPU_ARCH__) && ((__NPU_ARCH__ == 2201) || (__NPU_ARCH__ == 3002) ||                       \
     (__NPU_ARCH__ == 3102) || (__NPU_ARCH__ == 3101) || (__NPU_ARCH__ == 5102))
#define REGISTER_VEC_GATHER(INSTR, TYPE)                                                               \
    void INSTR(TYPE *dst, uint32_t *offset, const uint32_t offsetAddr, const uint16_t dstRepeatStride, \
        const uint8_t repeat)                                                                          \
    {                                                                                                  \
        ASCENDC_LOG(ASCENDC_LOG_DEBUG,                                                                 \
            "%s((__ubuf__ %s*)dst, (__ubuf__ int32_t*)offset, repeat=%hhu, "                           \
            "dstRepeatStride=%hu)",                                                                    \
            __func__, #TYPE, repeat, dstRepeatStride);                                                 \
        GatherCompute(#INSTR, #TYPE, dst, offset, offsetAddr, dstRepeatStride, repeat);                \
    }

REGISTER_VEC_GATHER(vgather, uint16_t)
REGISTER_VEC_GATHER(vgather, uint32_t)
#endif

#if defined (__NPU_ARCH__) && __NPU_ARCH__ == 2002
template <typename T>
void GatherCompute(const std::string &intrName, const std::string &dataType, T *dst, uint32_t *offset,
    uint64_t config)
{
    uint32_t offsetAddr = 0;
    uint16_t dstRepeatStride = ((config >> 32) & 0xFF);
    uint8_t repeat = ((config >> 56) & 0xFF);
    GatherCompute(intrName, dataType, dst, offset, offsetAddr, dstRepeatStride, repeat);
}

#define REGISTER_VEC_GATHER(INSTR, TYPE)                                                               \
    void INSTR(TYPE *dst, uint32_t *offset, uint64_t config)                                           \
    {                                                                                                  \
        ASCENDC_LOG(ASCENDC_LOG_DEBUG,                                                                 \
            "%s((__ubuf__ %s*)dst, (__ubuf__ int32_t*)offset, config=%lu)",                            \
            __func__, #TYPE, config);                                                                  \
        GatherCompute(#INSTR, #TYPE, dst, offset, config);                                             \
    }

REGISTER_VEC_GATHER(vgather, uint16_t)
REGISTER_VEC_GATHER(vgather, uint32_t)
#endif
} // namespace AscendC
