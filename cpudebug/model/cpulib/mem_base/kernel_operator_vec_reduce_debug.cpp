/**
* Copyright (c) 2025 Huawei Technologies Co., Ltd.
* This program is free software, you can redistribute it and/or modify it under the terms and conditions of
* CANN Open Software License Agreement Version 2.0 (the "License").
* Please refer to the License for details. You may not use this file except in compliance with the License.
* THIS SOFTWARE IS PROVIDED ON AN "AS IS" BASIS, WITHOUT WARRANTIES OF ANY KIND, EITHER EXPRESS OR IMPLIED,
* INCLUDING BUT NOT LIMITED TO NON-INFRINGEMENT, MERCHANTABILITY, OR FITNESS FOR A PARTICULAR PURPOSE.
* See LICENSE in the root of the software repository for the full text of the License.
*/

/*!
 * \file kernel_operator_vec_reduce_debug.cpp
 * \brief
 */
#include "kernel_utils.h"
#include "encoding/instr_encoding.h"
#include "model/model_factory.h"
#include "ascendc_log.h"

namespace AscendC {
enum class SIMDDataType {
    B8 = 0b000,
    B16 = 0b001,
    B32 = 0b010,
    S8 = 0b011,
    S32 = 0b100,
    F16 = 0b101,
    FMIX = 0b110,
    F32 = 0b111,
};

/* *************** BlockReduceMax /BlockReduceMin /BlockReduceSum PairReduceSum ********************* */
void ReduceComputeCCE(void* dst, void* src, int32_t dstLen, int32_t srcLen, PVMemScope dstScope, PVMemScope srcScope,
    uint32_t dataType, uint64_t iMASK0, uint64_t iMASK1, uint64_t readMemAddr, uint64_t writeMemAddr, uint32_t xmInstr,
    uint8_t repeat, uint16_t dstRepStride, uint16_t srcBlkStride, uint16_t srcRepStride)
{
    ASCENDC_LOG(ASCENDC_LOG_DEBUG,
                "dst, src, dstLen=%d, srcLen=%d, dstScope=%u, srcScope=%u, dataType=%u, iMASK0=0x%lX, iMASK1=0x%lX, "
                "readMemAddr=0x%lX, riteMemAddr=0x%lX, xmInstr=0x%X, repeat=%hhu,dstRepStride=%hu, srcBlkStride=%hu, "
                "srcRepStride=%hu",
                dstLen, srcLen, static_cast<uint32_t>(dstScope), static_cast<uint32_t>(srcScope),
                static_cast<uint32_t>(dataType), iMASK0, iMASK1, readMemAddr, writeMemAddr, xmInstr, repeat,
                dstRepStride, srcBlkStride, srcRepStride);

    encoding::ReduceEncoding encoding(xmInstr, dataType, srcBlkStride, dstRepStride, srcRepStride, repeat);

    readMemAddr = (readMemAddr + ONE_BLK_SIZE - 1) & (~(ONE_BLK_SIZE - 1)); // pvmodel need 32 align
    writeMemAddr = (writeMemAddr + ONE_BLK_SIZE - 1) & (~(ONE_BLK_SIZE - 1)); // pvmodel need 32 align

    GPRRegPairList gprRegPairList {
        { static_cast<uint64_t>(encoding.xd), readMemAddr },
        { static_cast<uint64_t>(encoding.xn), writeMemAddr },
        { static_cast<uint64_t>(encoding.xt), encoding.xtValue },
    };
    SPRRegPairList sprRegPairList {
        { "MASK0", iMASK0 },
        { "MASK1", iMASK1 },
    };
    ModelFactory& modelFactory = ModelFactory::Instance();
    modelFactory.SetSubCoreId(1);
    modelFactory.SetGPRRegisters(gprRegPairList);
    modelFactory.SetSPRRegisters(sprRegPairList);
    modelFactory.SetInput(writeMemAddr, srcScope, src, srcLen);
    modelFactory.SetInput(readMemAddr, dstScope, dst, dstLen);
    modelFactory.Run(encoding.instrValue);
    modelFactory.GetOutput(readMemAddr, dstScope, dst, dstLen);
}

const std::map<std::string, uint32_t> CONV_REDUCE_DATA_TYPE {
    { "half", static_cast<uint32_t>(SIMDDataType::F16) },
    { "float", static_cast<uint32_t>(SIMDDataType::F32) },
};

const std::map<std::string, uint32_t> CONV_REDUCE_XM_MAP {
    { "vcgmin", 0b01011 }, { "vcgmax", 0b01010 }, { "vcgadd", 0b01100 }, { "vcpadd", 0b01111 },
    { "vcmax", 0b01000 },  { "vcmin", 0b01001 },  { "vcadd", 0b00111 },
};

__aicore__ inline void CheckReduceIntriParam(const int32_t repeat, const int32_t srcBlkStride,
    const int32_t dstRepStride, const int32_t srcRepStride)
{
    (void)repeat;
    (void)srcBlkStride;
    (void)dstRepStride;
    (void)srcRepStride;
    ASSERT(MAX_REPEAT_TIMES >= repeat);
    ASSERT(repeat >= MIN_REPEAT_TIMES);
    ASSERT(MAX_16BITS_STRIDE >= srcBlkStride);
    ASSERT(MAX_16BITS_STRIDE >= dstRepStride);
    ASSERT(MAX_16BITS_STRIDE >= srcRepStride);
}

template <typename T>
void BlockReduceSeries(std::string funcName, std::string typeName, T* dst, T* src, uint8_t repeat,
    uint16_t dstRepStride, uint16_t srcBlkStride, uint16_t srcRepStride)
{
    CheckReduceIntriParam(repeat, srcBlkStride, dstRepStride, srcRepStride);

    ASCENDC_LOG(ASCENDC_LOG_DEBUG,
        "%s((__ubuf__ %s*)dst, (__ubuf__ %s*)src, repeat=%hhu, dstRepStride=%hu, srcBlkStride=%hu, "
        "srcRepStride=%hu);",
        funcName.c_str(), typeName.c_str(), typeName.c_str(), repeat, dstRepStride, srcBlkStride,
        srcRepStride);

    ModelFactory& modelFactory = ModelFactory::Instance();
    modelFactory.SetSubCoreId(1);
    int32_t c0Count = AscendCUtils::GetC0Count(sizeof(T));

    uint16_t newRepeat = repeat;
    if (modelFactory.GetMaskMode() != 0) { // support counter mode
        uint32_t maskLen = modelFactory.GetMaskLow();
        newRepeat = DivCeil(maskLen, c0Count * DEFAULT_REPEAT_STRIDE);
    }
    uint64_t srcLen = modelFactory.GetVectorExtent(newRepeat, srcBlkStride, srcRepStride, c0Count) * sizeof(T);

    uint64_t dstLen = 0;
    if (funcName == "vcpadd") {
        dstLen = modelFactory.GetVectorExtent(1, DEFAULT_BLK_STRIDE, dstRepStride, c0Count);
        dstLen = DivCeil(dstLen, PAIR_REDUCE_SUM_MERGES) * sizeof(T);
        dstLen = dstLen + (newRepeat - 1) * dstRepStride * PAIR_REDUCE_REPEAT_STRIDE_LEN;
    } else {
        dstLen = modelFactory.GetVectorExtent(1, DEFAULT_BLK_STRIDE, dstRepStride, c0Count) * sizeof(T);
        dstLen = DivCeil(dstLen, DEFAULT_C0_SIZE) * sizeof(T);
        dstLen = dstLen + (newRepeat - 1) * dstRepStride * DEFAULT_BLK_NUM * sizeof(T);
    }

    ReduceComputeCCE(dst, src, dstLen, srcLen, PVMemScope::UB, PVMemScope::UB, CONV_REDUCE_DATA_TYPE.at(typeName),
        modelFactory.GetMaskLow(), modelFactory.GetMaskHigh(), 0, dstLen, CONV_REDUCE_XM_MAP.at(funcName), repeat,
        dstRepStride, srcBlkStride, srcRepStride);
}

#define REGISTER_REDUCE_WITHOUT_MODE(REDUCESTR, DATA_TYPE)                                                       \
    void REDUCESTR(DATA_TYPE* dst, DATA_TYPE* src, uint8_t repeat, uint16_t dstRepStride, uint16_t srcBlkStride, \
        uint16_t srcRepStride)                                                                                   \
    {                                                                                                            \
        BlockReduceSeries(#REDUCESTR, #DATA_TYPE, dst, src, repeat, dstRepStride, srcBlkStride, srcRepStride);   \
    }

REGISTER_REDUCE_WITHOUT_MODE(vcgmax, float);
REGISTER_REDUCE_WITHOUT_MODE(vcgmax, half);
REGISTER_REDUCE_WITHOUT_MODE(vcgmin, float);
REGISTER_REDUCE_WITHOUT_MODE(vcgmin, half);
REGISTER_REDUCE_WITHOUT_MODE(vcgadd, float);
REGISTER_REDUCE_WITHOUT_MODE(vcgadd, half);
REGISTER_REDUCE_WITHOUT_MODE(vcpadd, float);
REGISTER_REDUCE_WITHOUT_MODE(vcpadd, half);

/* *************** WholeReduceMax /WholeReduceMin /WholeReduceSum ********************* */
void WholeReduceComputeCCE(void* dst, void* src, int32_t dstLen, int32_t srcLen, PVMemScope dstScope,
    PVMemScope srcScope, SIMDDataType dataType, uint64_t iMASK0, uint64_t iMASK1, uint64_t readMemAddr,
    uint64_t writeMemAddr, uint32_t xmInstr, uint8_t repeat, uint16_t dstRepStride, uint16_t srcBlkStride,
    uint16_t srcRepStride, bool repeatStrideMode, bool strideSizeMode, Order_t order)
{
    ASCENDC_LOG(ASCENDC_LOG_DEBUG,
                "dst, src, dstLen=%d, srcLen=%d, dstScope=%u, srcScope=%u, dataType=%u, iMASK0=0x%lX, "
                "iMASK1=0x%lX, readMemAddr=0x%lX, writeMemAddr=0x%lX, xmInstr=0x%X, repeat=%hhu, dstRepStride=%hu, "
                "srcBlkStride=%hu, srcRepStride=%hu, repeatStrideMode=%hu, strideSizeMode=%hu, order=%hu",
                dstLen, srcLen, static_cast<uint32_t>(dstScope), static_cast<uint32_t>(srcScope),
                static_cast<uint32_t>(dataType), iMASK0, iMASK1, readMemAddr, writeMemAddr, xmInstr, repeat,
                dstRepStride, srcBlkStride, srcRepStride, repeatStrideMode, strideSizeMode, order);

    ModelFactory& modelFactory = ModelFactory::Instance();
    modelFactory.SetSubCoreId(1);
    encoding::WholeReduceEncoding encoding(xmInstr, static_cast<uint32_t>(dataType), srcBlkStride, dstRepStride,
        srcRepStride, repeat, order);

    readMemAddr = (readMemAddr + ONE_BLK_SIZE - 1) & (~(ONE_BLK_SIZE - 1)); // pvmodel need 32 align
    writeMemAddr = (writeMemAddr + ONE_BLK_SIZE - 1) & (~(ONE_BLK_SIZE - 1)); // pvmodel need 32 align

    GPRRegPairList gprRegPairList {
        { static_cast<uint64_t>(encoding.xd), readMemAddr },
        { static_cast<uint64_t>(encoding.xn), writeMemAddr },
        { static_cast<uint64_t>(encoding.xt), encoding.xtValue },
    };
    SPRRegPairList sprRegPairList {
        { "MASK0", iMASK0 },
        { "MASK1", iMASK1 },
    };
    modelFactory.SetGPRRegisters(gprRegPairList);
    modelFactory.SetSPRRegisters(sprRegPairList);
    modelFactory.SetInput(writeMemAddr, srcScope, src, srcLen);
    modelFactory.SetInput(readMemAddr, dstScope, dst, dstLen);
    modelFactory.Run(encoding.instrValue);
    modelFactory.GetOutput(readMemAddr, dstScope, dst, dstLen);
}

template <typename T>
void WholeReduceSeries(std::string funcName, T* dst, T* src, uint8_t repeat, uint16_t dstRepStride,
    uint16_t srcBlkStride, uint16_t srcRepStride, bool repeatStrideMode, bool strideSizeMode, bool order)
{
    CheckReduceIntriParam(repeat, srcBlkStride, dstRepStride, srcRepStride);
    Order_t newOrder = Order_t::VALUE_INDEX;
    if (order) {
        newOrder = Order_t::INDEX_VALUE;
    }
    SIMDDataType dataType;
    std::string typeName;
    if constexpr (SupportType<T, half, uint16_t, int16_t>()) {
        dataType = SIMDDataType::F16;
        typeName = "half";
    } else if (std::is_same<T, float>::value) {
        dataType = SIMDDataType::F32;
        typeName = "float";
    }

    ASCENDC_LOG(ASCENDC_LOG_DEBUG,
        "%s((__ubuf__ %s*)dst, (__ubuf__ %s*)src, repeat=%hhu, dstRepStride=%hu, srcBlkStride=%hu, "
        "srcRepStride=%hu);",
        funcName.c_str(), typeName.c_str(), typeName.c_str(), repeat, dstRepStride, srcBlkStride, srcRepStride);

    ModelFactory& modelFactory = ModelFactory::Instance();
    modelFactory.SetSubCoreId(1);

    // if current mask mode is mask counter mode, repeat must be 1
    if (modelFactory.GetMaskMode() != 0) {
        repeat = 1;
    }
    int32_t c0Count = AscendCUtils::GetC0Count(sizeof(T));
    uint64_t srcLen = modelFactory.GetVectorExtent(repeat, srcBlkStride, srcRepStride, c0Count) * sizeof(T);
    // dst repeat stride is in unit of 1 element, block len and block num should be 1
    uint64_t dstLen = modelFactory.GetVectorExtent(1, DEFAULT_BLK_STRIDE, dstRepStride, 1, 1) * sizeof(T);
    dstLen = (dstLen + DEFAULT_BLOCK_SIZE - 1) / DEFAULT_BLOCK_SIZE * sizeof(T);
    dstLen = (dstRepStride != 0) ? (dstLen + (repeat - 1) * dstRepStride * sizeof(T)) : sizeof(T);

    if (funcName == "vcmax" || funcName == "vcmin") {
        dstLen = dstLen * VREDUCE_PER_REP_OUTPUT; // vcmax/vcmin  dstlen need double
    }

    WholeReduceComputeCCE(dst, src, dstLen, srcLen, PVMemScope::UB, PVMemScope::UB, dataType, modelFactory.GetMaskLow(),
        modelFactory.GetMaskHigh(), 0, dstLen, CONV_REDUCE_XM_MAP.at(funcName), repeat, dstRepStride, srcBlkStride,
        srcRepStride, repeatStrideMode, strideSizeMode, newOrder);
}

template <typename T>
void WholeReduceSeriesC220(std::string funcName, T* dst, T* src, uint8_t repeat, uint16_t dstRepStride,
    uint16_t srcBlkStride, uint16_t srcRepStride, Order_t order)
{
    CheckReduceIntriParam(repeat, srcBlkStride, dstRepStride, srcRepStride);

    SIMDDataType dataType;
    if constexpr (SupportType<T, half, uint16_t, int16_t>()) {
        dataType = SIMDDataType::F16;
    } else if (std::is_same<T, float>::value) {
        dataType = SIMDDataType::F32;
    }

    ModelFactory& modelFactory = ModelFactory::Instance();
    modelFactory.SetSubCoreId(1);

    // if current mask mode is mask counter mode, repeat must be 1
    int32_t c0Count = AscendCUtils::GetC0Count(sizeof(T));
    uint64_t srcLen = modelFactory.GetVectorExtent(repeat, srcBlkStride, srcRepStride, c0Count) * sizeof(T);
    uint64_t dstLen = modelFactory.GetVectorExtent(1, DEFAULT_BLK_STRIDE, dstRepStride, c0Count) * sizeof(T);
    dstLen = (dstLen + DEFAULT_BLOCK_SIZE - 1) / DEFAULT_BLOCK_SIZE * sizeof(T);
    dstLen = (dstRepStride != 0) ? (dstLen + (repeat - 1) * dstRepStride * sizeof(T)) : sizeof(T);

    if (funcName == "vcmax" || funcName == "vcmin") {
        dstLen = dstLen * VREDUCE_PER_REP_OUTPUT; // vcmax/vcmin  dstlen need double
    }

    WholeReduceComputeCCE(dst, src, dstLen, srcLen, PVMemScope::UB, PVMemScope::UB, dataType, modelFactory.GetMaskLow(),
        modelFactory.GetMaskHigh(), 0, dstLen, CONV_REDUCE_XM_MAP.at(funcName), repeat, dstRepStride, srcBlkStride,
        srcRepStride, 0, 0, order);
}

#define REGISTER_VEC_WHOLEREDUCE(INTRI, TYPE)                                                                   \
    void INTRI(TYPE* dst, TYPE* src, uint8_t repeat, uint16_t dstRepeatStride, uint16_t srcBlockStride,         \
        uint16_t srcRepeatStride)                                                                               \
    {                                                                                                           \
        WholeReduceSeries(#INTRI, dst, src, repeat, dstRepeatStride, srcBlockStride, srcRepeatStride, 0, 0, 0); \
    }
#define REGISTER_VEC_WHOLEREDUCE_MODE(INTRI, TYPE)                                                      \
    void INTRI(TYPE* dst, TYPE* src, uint8_t repeat, uint16_t dstRepeatStride, uint16_t srcBlockStride, \
        uint16_t srcRepeatStride, bool repeatStrideMode, bool strideSizeMode)                           \
    {                                                                                                   \
        WholeReduceSeries(#INTRI, dst, src, repeat, dstRepeatStride, srcBlockStride, srcRepeatStride,   \
            repeatStrideMode, strideSizeMode, 0);                                                       \
    }
#define REGISTER_VEC_WHOLEREDUCE_MODE_ORDER(INTRI, TYPE)                                                \
    void INTRI(TYPE* dst, TYPE* src, uint8_t repeat, uint16_t dstRepeatStride, uint16_t srcBlockStride, \
        uint16_t srcRepeatStride, bool repeatStrideMode, bool strideSizeMode, bool order)               \
    {                                                                                                   \
        WholeReduceSeries(#INTRI, dst, src, repeat, dstRepeatStride, srcBlockStride, srcRepeatStride,   \
            repeatStrideMode, strideSizeMode, order);                                                   \
    }

#define REGISTER_VEC_WHOLEREDUCE_MODE_C220(INTRI, TYPE)                                                           \
    void INTRI(TYPE* dst, TYPE* src, uint8_t repeat, uint16_t dstRepeatStride, uint16_t srcBlockStride,           \
        uint16_t srcRepeatStride, Order_t order)                                                                  \
    {                                                                                                             \
        WholeReduceSeriesC220(#INTRI, dst, src, repeat, dstRepeatStride, srcBlockStride, srcRepeatStride, order); \
        ASCENDC_LOG(ASCENDC_LOG_DEBUG,                                                                            \
            "%s((__ubuf__ %s*)dst, (__ubuf__ %s*)src, repeat=%hhu, dstRepStride=%hu, srcBlkStride=%hu, "          \
            "srcRepStride=%hu);",                                                                                 \
            __func__, #TYPE, #TYPE, repeat, dstRepeatStride, srcBlockStride, srcRepeatStride);                    \
    }

#define REGISTER_VEC_WHOLEREDUCE_MODE_C220_VCADD(INTRI, TYPE)                                                       \
    void INTRI(TYPE* dst, TYPE* src, uint8_t repeat, uint16_t dstRepeatStride, uint16_t srcBlockStride,             \
        uint16_t srcRepeatStride, bool order)                                                                       \
    {                                                                                                               \
        WholeReduceSeries(#INTRI, dst, src, repeat, dstRepeatStride, srcBlockStride, srcRepeatStride, 0, 0, order); \
    }

REGISTER_VEC_WHOLEREDUCE(vcmax, half);
REGISTER_VEC_WHOLEREDUCE(vcmin, half);
REGISTER_VEC_WHOLEREDUCE(vcadd, half);
REGISTER_VEC_WHOLEREDUCE(vcadd, float);

REGISTER_VEC_WHOLEREDUCE_MODE(vcmax, half);
REGISTER_VEC_WHOLEREDUCE_MODE(vcmin, half);
REGISTER_VEC_WHOLEREDUCE_MODE(vcadd, half);
REGISTER_VEC_WHOLEREDUCE_MODE(vcadd, float);

REGISTER_VEC_WHOLEREDUCE_MODE_ORDER(vcmax, half);
REGISTER_VEC_WHOLEREDUCE_MODE_ORDER(vcmax, float);
REGISTER_VEC_WHOLEREDUCE_MODE_ORDER(vcmin, half);
REGISTER_VEC_WHOLEREDUCE_MODE_ORDER(vcmin, float);

REGISTER_VEC_WHOLEREDUCE_MODE_C220(vcmax, half);
REGISTER_VEC_WHOLEREDUCE_MODE_C220(vcmax, float);
REGISTER_VEC_WHOLEREDUCE_MODE_C220(vcmin, half);
REGISTER_VEC_WHOLEREDUCE_MODE_C220(vcmin, float);
REGISTER_VEC_WHOLEREDUCE_MODE_C220_VCADD(vcadd, half);
REGISTER_VEC_WHOLEREDUCE_MODE_C220_VCADD(vcadd, float);
} // namespace AscendC
