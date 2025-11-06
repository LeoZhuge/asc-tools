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
 * \file kernel_operator_reg_base_vec_load_store.cpp
 * \brief
 */
#include <bitset>
#include <functional>
#include <map>
#include "kernel_utils.h"
#include "encoding/instr_encoding.h"
#include "model/model_factory.h"
#include "ascendc_log.h"
#include "kernel_common.h"

namespace AscendC {
constexpr uint32_t RANDOM_B16_INDEX0 = 12;
constexpr uint32_t RANDOM_B16_INDEX1 = 20;
constexpr uint32_t RANDOM_B32_INDEX0 = 70;
constexpr uint32_t UINT16_BYTES = 2;
constexpr uint32_t UINT16_BITS = 16;
constexpr uint32_t RANDOM_SREG_ID0 = 72;
constexpr uint32_t RANDOM_SREG_ID1 = 76;
#if defined (__NPU_ARCH__) && (__NPU_ARCH__ == 3103)
constexpr uint32_t VL_8 = 128;
constexpr uint32_t VL_16 = 64;
constexpr uint32_t VL_32 = 32;
#else
constexpr uint32_t VL_8 = 256;
constexpr uint32_t VL_16 = 128;
constexpr uint32_t VL_32 = 64;
#endif

namespace {
uint64_t GetStoreValidLength(const std::vector<uint8_t>& pregBuffer, Literal dist, uint32_t stride)
{
    if (dist == ONEPT_B8) {
        return sizeof(uint8_t);
    }
    if (dist == ONEPT_B16) {
        return sizeof(uint16_t);
    }
    if (dist == ONEPT_B32) {
        return sizeof(uint32_t);
    }
    // Find last non-zero value. Ignore the last zero values as mask when get memory from model
    auto iter = std::find_if(pregBuffer.rbegin(), pregBuffer.rend(), [](uint8_t i) { return i != 0; });
    int32_t validPregLength = std::distance(iter, pregBuffer.rend());

    int32_t validBytes = validPregLength * ONE_BYTE_BIT_SIZE;
    if (dist == PK_B16 || dist == PK_B32 || dist == PK_B64) {
        validBytes = validBytes / HALF_FACTOR;
    }

    int32_t validBlock = (validBytes + ONE_BLK_SIZE - 1) / ONE_BLK_SIZE;
    int32_t validLength = validBlock * ONE_BLK_SIZE + (validBlock - 1) * (stride - 1) * ONE_BLK_SIZE;
    return validLength;
}

uint64_t GetStoreValidLength(const std::vector<uint8_t> &pregBuffer, int32_t dist, uint32_t stride)
{
    if (dist == 0b0011) {
        return sizeof(uint8_t);
    }
    if (dist == 0b0100) {
        return sizeof(uint16_t);
    }
    if (dist == 0b0101) {
        return sizeof(uint32_t);
    }
    // Find last non-zero value. Ignore the last zero values as mask when get memory from model
    auto iter = std::find_if(pregBuffer.rbegin(), pregBuffer.rend(), [](uint8_t i) { return i != 0; });
    int32_t validPregLength = std::distance(iter, pregBuffer.rend());

    int32_t validBytes = validPregLength * ONE_BYTE_BIT_SIZE;
    if (dist == 0b0110 || dist == 0b0111 || dist == 0b1010) {
        validBytes = validBytes / HALF_FACTOR;
    }

    int32_t validBlock = (validBytes + ONE_BLK_SIZE - 1) / ONE_BLK_SIZE;
    int32_t validLength = validBlock * ONE_BLK_SIZE + (validBlock - 1) * (stride - 1) * ONE_BLK_SIZE;
    return validLength;
}
}

// void impl, it is useless for pv sim
void mem_bar(Literal memType)
{
    (void)(memType);
}

vector_bool PltCompute(const std::string& intrName, uint32_t& scalar, Literal post, uint32_t vlt)
{
    (void)(post);
    ModelFactory& modelFactory = ModelFactory::Instance();
    std::string dtype = intrName.substr(4);
    vector_bool dstIndex = modelFactory.GetNewPregIndex();
    std::vector<uint8_t>& dstBuffer = modelFactory.GetPreg(dstIndex);

    uint32_t pdIndex = 0;
    uint32_t snIndex = RANDOM_B32_INDEX0;
    encoding::VecPltEncoding encoding(dtype, pdIndex, snIndex);
#if defined (__NPU_ARCH__) && ((__NPU_ARCH__ == 3003) || (__NPU_ARCH__ == 3103) || (__NPU_ARCH__ == 3113))
    uint64_t scalarVal = static_cast<uint64_t>(scalar);
#endif
    ArchiRegPairList sRegLists = {
#if defined (__NPU_ARCH__) && ((__NPU_ARCH__ == 3003) || (__NPU_ARCH__ == 3103) || (__NPU_ARCH__ == 3113))
        {snIndex, reinterpret_cast<uint8_t *>(&scalarVal)},
#else
        {snIndex, reinterpret_cast<uint8_t*>(&scalar)},
#endif
    };
    modelFactory.SetArchiRegisters(RecRegType::SREG, sRegLists);
#if defined(__NPU_ARCH__) && (__NPU_ARCH__ == 5102)
    modelFactory.SetSPRRegister("TASK_CFG_0", 1);
#endif
    modelFactory.Run({encoding.instrValue}, 1);
    ArchiRegPairList resRegLists = {
        {pdIndex, reinterpret_cast<uint8_t*>(dstBuffer.data())},
    };
    modelFactory.GetArchiRegisters(RecRegType::PREG, resRegLists);
    scalar = scalar < vlt ? 0 : scalar - vlt;
    return dstIndex;
}

#define REGISTER_PLT(INTRI, VL_T)                                       \
    vector_bool INTRI(uint32_t& scalar, Literal post)                   \
    {                                                                   \
        ASCENDC_LOG(ASCENDC_LOG_DEBUG,                                  \
            "(vector_bool)preg = %s((uint32_t& )scalar);", __func__);   \
        return PltCompute(#INTRI, scalar, post, VL_T);                  \
    }

#define REGISTER_PLT_B64(INTRI)                                                                  \
    vector_bool INTRI(uint32_t &scalar, Literal post)                                            \
    {                                                                                            \
        ASCENDC_LOG(ASCENDC_LOG_DEBUG, "(vector_bool)preg = %s((uint32_t& )scalar);", __func__); \
        const std::string &intrName = "plt_b32";                                                 \
        return PltCompute(intrName, scalar, post, VL_32);                                        \
    }

REGISTER_PLT(plt_b8, VL_8);
REGISTER_PLT(plt_b16, VL_16);
REGISTER_PLT(plt_b32, VL_32);
REGISTER_PLT_B64(plt_2xvl_b64);

template <typename T, typename Dist>
void PldCompute(const std::string& intrName, const std::string& dataType,
    T& dstIndex, uint32_t *&base, int32_t offset, Dist dist, int32_t post)
{
    ModelFactory& modelFactory = ModelFactory::Instance();
    std::string dtype = dataType.substr(7);
    uint32_t ubAddr = static_cast<uint32_t>(reinterpret_cast<uint8_t*>(base) -
        ConstDefiner::Instance().hardwareCpuBufferMap.at(Hardware::UB));
    dstIndex = modelFactory.GetNewPregIndex();
    std::vector<uint8_t>& dstBuffer = modelFactory.GetPreg(dstIndex);
    uint32_t smIndex = RANDOM_B16_INDEX0;
    uint32_t snIndex = RANDOM_B16_INDEX1;
    uint32_t pdIndex = 0;
    encoding::VecPldsEncoding encoding(intrName, dtype, pdIndex,
        snIndex, smIndex, dist, post);

#if defined (__NPU_ARCH__) && ((__NPU_ARCH__ == 3003) || (__NPU_ARCH__ == 3103) || (__NPU_ARCH__ == 3113))
    uint64_t ubAddrVal = static_cast<uint64_t>(ubAddr);
    uint64_t offsetVal = static_cast<uint64_t>(offset);
    uint16_t ubAddrTmp = *(reinterpret_cast<uint16_t *>(&ubAddr) + 1);
    uint64_t ubAddrValNext = static_cast<uint64_t>(ubAddrTmp);
    uint16_t offsetInTmp = *(reinterpret_cast<uint16_t *>(&offset) + 1);
    uint64_t offsetInValNext = static_cast<uint64_t>(offsetInTmp);
#endif
    ArchiRegPairList sRegLists = {
#if defined (__NPU_ARCH__) && ((__NPU_ARCH__ == 3003) || (__NPU_ARCH__ == 3103) || (__NPU_ARCH__ == 3113))
        {snIndex, reinterpret_cast<uint8_t *>(&ubAddrVal)},
        {snIndex + 1, reinterpret_cast<uint8_t *>(&ubAddrValNext)},
        {smIndex, reinterpret_cast<uint8_t *>(&offsetVal)},
        {smIndex + 1, reinterpret_cast<uint8_t *>(&offsetInValNext)},
#else
        {snIndex, reinterpret_cast<uint8_t*>(&ubAddr)},
        {snIndex + 1, reinterpret_cast<uint8_t*>(&ubAddr) + UINT16_BYTES},
        {smIndex, reinterpret_cast<uint8_t*>(&offset)},
        {smIndex + 1, reinterpret_cast<uint8_t*>(&offset) + UINT16_BYTES},
#endif
    };
    modelFactory.SetArchiRegisters(RecRegType::SREG, sRegLists);
    uint8_t* startAddr = reinterpret_cast<uint8_t*>(base) + offset;
    if (post == static_cast<int32_t>(Post::POST_UPDATE_VALUE)) {
        startAddr = reinterpret_cast<uint8_t *>(base);
        modelFactory.SetInput(ubAddr, PVMemScope::UB, startAddr, ONE_BLK_SIZE);
    } else {
        modelFactory.SetInput(ubAddr + offset, PVMemScope::UB, startAddr, ONE_BLK_SIZE);
    }
    modelFactory.Run({encoding.instrValue}, 1);
    ArchiRegPairList resRegLists = {
        {pdIndex, reinterpret_cast<uint8_t*>(dstBuffer.data())},
    };
    modelFactory.GetArchiRegisters(RecRegType::PREG, resRegLists);
    if (post == static_cast<int32_t>(Post::POST_UPDATE_VALUE)) {
        base += offset / sizeof(uint32_t);
    }
}

#define REGISTER_PLDS(INTRI, TYPE)                                              \
    void INTRI(TYPE& dst, uint32_t* base, int32_t offset, Literal dist)         \
    {                                                                           \
        ASCENDC_LOG(ASCENDC_LOG_DEBUG,                                          \
            "%s((%s)dst, (uint32_t* )base, int32_t offset);",                   \
            __func__, #TYPE);                                                   \
        PldCompute<TYPE>(#INTRI, #TYPE, dst, base, offset, dist, 0);                                       \
    }                                                                                                      \
    void INTRI(TYPE &dst, uint32_t *base, int32_t offset, int32_t dist)                                    \
    {                                                                                                      \
        PldCompute<TYPE>(#INTRI, #TYPE, dst, base, offset, dist, 0);                                       \
    }                                                                                                      \
    void INTRI(TYPE &dst, uint32_t *&base, int32_t offset, int32_t dist, int32_t post)                     \
    {                                                                                                      \
        PldCompute<TYPE>(#INTRI, #TYPE, dst, base, offset, dist, post);                                    \
    }

REGISTER_PLDS(plds, vector_bool);

vector_address VagCpuSim(uint16_t size, uint16_t index0, uint32_t stride0, uint16_t index1, uint32_t stride1,
    uint16_t index2, uint32_t stride2, uint16_t index3, uint32_t stride3)
{
    vector_address areg;
    areg.value = index0 * stride0 + index1 * stride1 + index2 * stride2 + index3 * stride3;
    areg.value *= size;
    return areg;
}
vector_address VagCpuSim(uint16_t size, uint16_t index0, uint32_t stride0, uint16_t index1, uint32_t stride1,
    uint16_t index2, uint32_t stride2)
{
    return VagCpuSim(size, index0, stride0, index1, stride1, index2, stride2, 0, 0);
}
vector_address VagCpuSim(uint16_t size, uint16_t index0, uint32_t stride0, uint16_t index1, uint32_t stride1)
{
    return VagCpuSim(size, index0, stride0, index1, stride1, 0, 0);
}
vector_address VagCpuSim(uint16_t size, uint16_t index0, uint32_t stride0)
{
    return VagCpuSim(size, index0, stride0, 0, 0);
}

template <typename Dist>
void PldCompute(const std::string &intrName, const std::string &dataType, vector_bool &dstIndex, uint32_t *&base, vector_address offset,
                Dist dist, int32_t post)
{
    ModelFactory &modelFactory = ModelFactory::Instance();
    uint32_t ubAddr = static_cast<uint32_t>(reinterpret_cast<uint8_t *>(base) -
                                            ConstDefiner::Instance().hardwareCpuBufferMap.at(Hardware::UB));
    std::string dtype = dataType.substr(7);

    dstIndex = modelFactory.GetNewPregIndex();
    std::vector<uint8_t> &dstBuffer = modelFactory.GetPreg(dstIndex);

    uint32_t pdIndex = 0;
    uint32_t smIndex = RANDOM_B16_INDEX0;
    uint32_t snIndex = RANDOM_B16_INDEX1;
    encoding::VecPldsEncoding encoding(intrName, dtype, pdIndex, snIndex, smIndex, dist, post);
    int32_t offsetIn = offset.value;

#if defined (__NPU_ARCH__) && ((__NPU_ARCH__ == 3003) || (__NPU_ARCH__ == 3103) || (__NPU_ARCH__ == 3113))
    uint64_t ubAddrVal = static_cast<uint64_t>(ubAddr);
    uint64_t offsetInVal = static_cast<uint64_t>(offsetIn);
    uint16_t ubAddrTmp = *(reinterpret_cast<uint16_t *>(&ubAddr) + 1);
    uint64_t ubAddrValNext = static_cast<uint64_t>(ubAddrTmp);
    uint16_t offsetInTmp = *(reinterpret_cast<uint16_t *>(&offsetIn) + 1);
    uint64_t offsetInValNext = static_cast<uint64_t>(offsetInTmp);
#endif
    ArchiRegPairList sRegLists = {
#if defined (__NPU_ARCH__) && ((__NPU_ARCH__ == 3003) || (__NPU_ARCH__ == 3103) || (__NPU_ARCH__ == 3113))
        {snIndex, reinterpret_cast<uint8_t *>(&ubAddrVal)},
        {snIndex + 1, reinterpret_cast<uint8_t *>(&ubAddrValNext)},
        {smIndex, reinterpret_cast<uint8_t *>(&offsetInVal) },
        {smIndex + 1, reinterpret_cast<uint8_t *>(&offsetInValNext)},
#else
        {snIndex, reinterpret_cast<uint8_t *>(&ubAddr)},
        {snIndex + 1, reinterpret_cast<uint8_t *>(&ubAddr) + UINT16_BYTES},
        {smIndex, reinterpret_cast<uint8_t *>(&offsetIn)},
        {smIndex + 1, reinterpret_cast<uint8_t *>(&offsetIn) + UINT16_BYTES},
#endif
    };
    modelFactory.SetArchiRegisters(RecRegType::SREG, sRegLists);
    uint8_t *startAddr = reinterpret_cast<uint8_t *>(base) + offsetIn;
    modelFactory.SetInput(ubAddr + offsetIn, PVMemScope::UB, startAddr, ONE_BLK_SIZE);
    modelFactory.Run({ encoding.instrValue }, 1);
    ArchiRegPairList resRegLists = {
        {pdIndex, reinterpret_cast<uint8_t *>(dstBuffer.data())},
    };
    modelFactory.GetArchiRegisters(RecRegType::PREG, resRegLists);
}

#define REGISTER_PLD(INTRI, TYPE)                                                                          \
    void INTRI(vector_bool &dst, uint32_t *base, vector_address offset, int32_t dist)                      \
    {                                                                                                      \
        PldCompute(#INTRI, #TYPE, dst, base, offset, dist, 0);                                             \
    }

REGISTER_PLD(pld, vector_bool);

template <typename Dist>
vector_bool PregCompute(const std::string& intrName, Dist dist, const int index)
{
    ModelFactory& modelFactory = ModelFactory::Instance();
    std::string dtype = intrName.substr(index);
    vector_bool dstIndex = modelFactory.GetNewPregIndex();
    std::vector<uint8_t>& dstBuffer = modelFactory.GetPreg(dstIndex);

    uint32_t pdIndex = 0;
    encoding::VecPsetEncoding encoding(dtype, pdIndex, dist);
    modelFactory.Run({encoding.instrValue}, 1);

    ArchiRegPairList resRegLists = {
        {pdIndex, reinterpret_cast<uint8_t*>(dstBuffer.data())},
    };
    modelFactory.GetArchiRegisters(RecRegType::PREG, resRegLists);
    return dstIndex;
}

template <typename Dist>
vector_bool PgeCompute(const std::string& intrName, Dist dist)
{
    constexpr int strOffset = 4;
    return PregCompute(intrName, dist, strOffset);
}

#define REGISTER_PGE(INTRI)                                 \
    vector_bool INTRI(Literal dist)                         \
    {                                                       \
        ASCENDC_LOG(ASCENDC_LOG_DEBUG,                      \
            "(vector_bool)preg = %s((uint32_t& )scalar);",  \
            __func__);                                      \
        return PgeCompute(#INTRI, dist);                    \
    }

REGISTER_PGE(pge_b8);
REGISTER_PGE(pge_b16);
REGISTER_PGE(pge_b32);

template <typename Dist>
vector_bool PsetCompute(const std::string& intrName, Dist dist)
{
    constexpr int strOffset = 5;
    return PregCompute(intrName, dist, strOffset);
}

#define REGISTER_PSET(INTRI)                                 \
    vector_bool INTRI(Literal dist)                          \
    {                                                        \
        ASCENDC_LOG(ASCENDC_LOG_DEBUG,                       \
            "(vector_bool)preg = %s((uint32_t& )scalar);",   \
            __func__);                                       \
        return PsetCompute(#INTRI, dist);                    \
    }                                                        \
    vector_bool INTRI(int32_t dist)                                                              \
    {                                                                                            \
        ASCENDC_LOG(ASCENDC_LOG_DEBUG, "(vector_bool)preg = %s((uint32_t& )scalar);", __func__); \
        return PsetCompute(#INTRI, dist);                                                        \
    }

REGISTER_PSET(pset_b8);
REGISTER_PSET(pset_b16);
REGISTER_PSET(pset_b32);

#if defined (__NPU_ARCH__) && ((__NPU_ARCH__ == 3101) || (__NPU_ARCH__ == 5102))

template <typename T>
void MovvpCompute(const std::string &dataType, vector_bool &dstIndex, T& srcIndex, int16_t part)
{
    ModelFactory &modelFactory = ModelFactory::Instance();
    std::string dtype = dataType.substr(7);

    uint32_t pdIndex = 0;
    uint32_t vnIndex = 1;
    std::vector<uint8_t> &dstBuffer = modelFactory.GetPreg(dstIndex);
    encoding::MovvpEncoding encoding(dtype, pdIndex, vnIndex, part);
    
    ArchiRegPairList resRegLists = {
        { pdIndex, reinterpret_cast<uint8_t *>(dstBuffer.data()) },
    };
    modelFactory.SetArchiRegisters(RecRegType::PREG, resRegLists);

    ArchiRegPairList srcRegLists = {
        { vnIndex, reinterpret_cast<uint8_t *>(srcIndex.data()) },
    };
    modelFactory.SetArchiRegisters(RecRegType::VREG, srcRegLists);

    modelFactory.Run({ encoding.instrValue }, 1);
    modelFactory.GetArchiRegisters(RecRegType::PREG, resRegLists);

    return;
}

#define REGISTER_MOVVP(INTRI, TYPE)                        \
    void INTRI(vector_bool &dst, TYPE src, int16_t part)   \
    {                                                      \
        ASCENDC_LOG(ASCENDC_LOG_DEBUG, "%s();", __func__); \
        MovvpCompute(#TYPE, dst, src, part);               \
    }

REGISTER_MOVVP(movvp, vector_u16);
REGISTER_MOVVP(movvp, vector_u32);

#endif

vector_bool MovpCompute(const std::string& intrName)
{
    ModelFactory& modelFactory = ModelFactory::Instance();
    std::string dtype = intrName.substr(5);

    encoding::MoveMaskEncoding encoding0(0);
    GPRRegPairList gprRegPairList0 {
        { static_cast<uint64_t>(encoding0.xn), modelFactory.GetMaskLow() },
    };
    modelFactory.SetGPRRegisters(gprRegPairList0);
    modelFactory.Run(encoding0.instrValue);

    encoding::MoveMaskEncoding encoding1(1);
    GPRRegPairList gprRegPairList1 {
        { static_cast<uint64_t>(encoding1.xn), modelFactory.GetMaskHigh() },
    };
    modelFactory.SetGPRRegisters(gprRegPairList1);
    modelFactory.Run(encoding1.instrValue);

    vector_bool dstIndex = modelFactory.GetNewPregIndex();
    std::vector<uint8_t>& dstBuffer = modelFactory.GetPreg(dstIndex);
    uint32_t pdIndex = 0;
    encoding::MovpEncoding encoding(dtype, pdIndex);
    modelFactory.Run({encoding.instrValue}, 1);

    ArchiRegPairList resRegLists = {
        {pdIndex, reinterpret_cast<uint8_t*>(dstBuffer.data())},
    };
    modelFactory.GetArchiRegisters(RecRegType::PREG, resRegLists);
    return dstIndex;
}

#define REGISTER_MOVP(INTRI)                                                    \
    vector_bool INTRI()                                                         \
    {                                                                           \
        ASCENDC_LOG(ASCENDC_LOG_DEBUG,                                          \
            "%s();",                                                            \
            __func__);                                                          \
        return MovpCompute(#INTRI);                                             \
    }                                                                           \

REGISTER_MOVP(movp_b16);
REGISTER_MOVP(movp_b32);

template <typename T, typename Dist>
void PstCompute(const std::string& intrName, const std::string& dataType,
    T srcIndex, uint32_t*& base, int32_t offset, Dist dist, int32_t post)
{
    ModelFactory& modelFactory = ModelFactory::Instance();
    constexpr int strOffset = 7;
    std::string dtype = dataType.substr(strOffset);
    uint32_t ubAddr = static_cast<uint32_t>(reinterpret_cast<uint8_t*>(base) -
        ConstDefiner::Instance().hardwareCpuBufferMap.at(Hardware::UB));
    std::vector<uint8_t>& srcBuffer = modelFactory.GetPreg(srcIndex);

    uint32_t pdIndex = 1;
    uint32_t smIndex = RANDOM_B16_INDEX0;
    uint32_t snIndex = RANDOM_B16_INDEX1;
    encoding::VecPstsEncoding encoding(intrName, dtype, pdIndex,
        snIndex, smIndex, static_cast<uint8_t>(dist), post);
    ArchiRegPairList pRegLists = {
        {pdIndex, reinterpret_cast<uint8_t*>(srcBuffer.data())},
    };

#if defined (__NPU_ARCH__) && ((__NPU_ARCH__ == 3003) || (__NPU_ARCH__ == 3103) || (__NPU_ARCH__ == 3113))
    uint64_t ubAddrVal = static_cast<uint64_t>(ubAddr);
    uint64_t offsetVal = static_cast<uint64_t>(offset);
    uint16_t ubAddrTmp = *(reinterpret_cast<uint16_t *>(&ubAddr) + 1);
    uint64_t ubAddrValNext = static_cast<uint64_t>(ubAddrTmp);
    uint16_t offsetTmp = *(reinterpret_cast<uint16_t *>(&offset) + 1);
    uint64_t offsetValNext = static_cast<uint64_t>(offsetTmp);
#endif
    ArchiRegPairList sRegLists = {
#if defined (__NPU_ARCH__) && ((__NPU_ARCH__ == 3003) || (__NPU_ARCH__ == 3103) || (__NPU_ARCH__ == 3113))
        {snIndex, reinterpret_cast<uint8_t *>(&ubAddrVal)},
        {snIndex + 1, reinterpret_cast<uint8_t *>(&ubAddrValNext)},
        {smIndex, reinterpret_cast<uint8_t *>(&offsetVal)},
        {smIndex + 1, reinterpret_cast<uint8_t *>(&offsetValNext)},
#else
        {snIndex, reinterpret_cast<uint8_t*>(&ubAddr)},
        {snIndex + 1, reinterpret_cast<uint8_t*>(&ubAddr) + UINT16_BYTES},
        {smIndex, reinterpret_cast<uint8_t*>(&offset)},
        {smIndex + 1, reinterpret_cast<uint8_t*>(&offset) + UINT16_BYTES},
#endif
    };
    modelFactory.SetArchiRegisters(RecRegType::SREG, sRegLists);
    modelFactory.SetArchiRegisters(RecRegType::PREG, pRegLists);
    modelFactory.Run({encoding.instrValue}, 1);
    uint8_t* startAddr = reinterpret_cast<uint8_t*>(base) + offset;
    if (post == static_cast<int32_t>(Post::POST_UPDATE_VALUE)) {
        startAddr = reinterpret_cast<uint8_t *>(base);
        modelFactory.GetOutput(ubAddr, PVMemScope::UB, startAddr, ONE_BLK_SIZE);
    } else {
        modelFactory.GetOutput(ubAddr + offset, PVMemScope::UB, startAddr, ONE_BLK_SIZE);
    }
    if (post == static_cast<int32_t>(Post::POST_UPDATE_VALUE)) {
        base += offset / sizeof(uint32_t);
    }
}

#define REGISTER_PSTS(INTRI, TYPE)                                              \
    void INTRI(TYPE src, uint32_t* base, int32_t offset, Literal dist)          \
    {                                                                           \
        ASCENDC_LOG(ASCENDC_LOG_DEBUG,                                          \
            "%s((%s)src, (uint32_t* )base, int32_t offset);",                   \
            __func__, #TYPE);                                                   \
        PstCompute<TYPE>(#INTRI, #TYPE, src, base, offset, dist, 0);            \
    }                                                                           \
    void INTRI(TYPE src, uint32_t *base, int32_t offset, int32_t dist)                                     \
    {                                                                                                      \
        PstCompute<TYPE>(#INTRI, #TYPE, src, base, offset, dist, 0);                                       \
    }                                                                                                      \
    void INTRI(TYPE src, uint32_t *&base, int32_t offset, int32_t dist, int32_t post)                      \
    {                                                                                                      \
        PstCompute<TYPE>(#INTRI, #TYPE, src, base, offset, dist, post);                                    \
    }

REGISTER_PSTS(psts, vector_bool);

template <typename Dist>
void PstCompute(const std::string &intrName, const std::string &dataType, vector_bool srcIndex, uint32_t *&base, vector_address offset, Dist dist, int32_t post)
{
    ModelFactory &modelFactory = ModelFactory::Instance();
    std::string dtype = dataType.substr(7);
    uint32_t ubAddr = static_cast<uint32_t>(reinterpret_cast<uint8_t *>(base) -
                                            ConstDefiner::Instance().hardwareCpuBufferMap.at(Hardware::UB));
    std::vector<uint8_t> &srcBuffer = modelFactory.GetPreg(srcIndex);

    uint32_t pdIndex = 1;
    uint32_t smIndex = RANDOM_B16_INDEX0;
    uint32_t snIndex = RANDOM_B16_INDEX1;
    encoding::VecPstsEncoding encoding(intrName, dtype, pdIndex, snIndex, smIndex, static_cast<uint8_t>(dist), post);
    int32_t offsetIn = offset.value;

#if defined (__NPU_ARCH__) && ((__NPU_ARCH__ == 3003) || (__NPU_ARCH__ == 3103) || (__NPU_ARCH__ == 3113))
    uint64_t ubAddrVal = static_cast<uint64_t>(ubAddr);
    uint64_t offsetInVal = static_cast<uint64_t>(offsetIn);
    uint16_t ubAddrTmp = *(reinterpret_cast<uint16_t *>(&ubAddr) + 1);
    uint64_t ubAddrValNext = static_cast<uint64_t>(ubAddrTmp);
    uint16_t offsetInTmp = *(reinterpret_cast<uint16_t *>(&offsetIn) + 1);
    uint64_t offsetInValNext = static_cast<uint64_t>(offsetInTmp);
#endif
    ArchiRegPairList sRegLists = {
#if defined (__NPU_ARCH__) && ((__NPU_ARCH__ == 3003) || (__NPU_ARCH__ == 3103) || (__NPU_ARCH__ == 3113))
        {snIndex, reinterpret_cast<uint8_t *>(&ubAddrVal)},
        {snIndex + 1, reinterpret_cast<uint8_t *>(&ubAddrValNext)},
        {smIndex, reinterpret_cast<uint8_t *>(&offsetInVal) },
        {smIndex + 1, reinterpret_cast<uint8_t *>(&offsetInValNext)},
#else
        {snIndex, reinterpret_cast<uint8_t *>(&ubAddr)},
        {snIndex + 1, reinterpret_cast<uint8_t *>(&ubAddr) + UINT16_BYTES},
        {smIndex, reinterpret_cast<uint8_t *>(&offsetIn)},
        {smIndex + 1, reinterpret_cast<uint8_t *>(&offsetIn) + UINT16_BYTES},
#endif
    };
    ArchiRegPairList pRegLists = {
        { pdIndex, reinterpret_cast<uint8_t *>(srcBuffer.data()) },
    };
    modelFactory.SetArchiRegisters(RecRegType::SREG, sRegLists);
    modelFactory.SetArchiRegisters(RecRegType::PREG, pRegLists);
    modelFactory.Run({ encoding.instrValue }, 1);

    uint8_t *startAddr = reinterpret_cast<uint8_t *>(base) + offsetIn;
    modelFactory.GetOutput(ubAddr + offsetIn, PVMemScope::UB, startAddr, ONE_BLK_SIZE);
}

#define REGISTER_PST(INTRI, TYPE)                                                                           \
    void INTRI(vector_bool src, uint32_t *base, vector_address offset, int32_t dist)                        \
    {                                                                                                       \
        PstCompute(#INTRI, #TYPE, src, base, offset, dist, 0);                                              \
    }
REGISTER_PST(pst, vector_bool);

#if defined (__NPU_ARCH__) && ((__NPU_ARCH__ == 3101) || (__NPU_ARCH__ == 5102))
template <typename T>
void PstuCompute(const std::string &dataType, vector_align &alignData, vector_bool src, T *&base)
{
    ModelFactory &modelFactory = ModelFactory::Instance();
    uint32_t currentDtypeSize = sizeof(T);
    uint32_t offset = GetVecLen() / (8 * currentDtypeSize * currentDtypeSize);
    std::string dtype = dataType.substr(7);
    uint32_t dstAddr = static_cast<uint32_t>(
        reinterpret_cast<uint8_t *>(base) - ConstDefiner::Instance().hardwareCpuBufferMap.at(Hardware::UB));
    uint8_t snIndex = RANDOM_SREG_ID0;  // ID72
    uint8_t udIndex = 0;
    uint8_t pdIndex = 1;

    encoding::VecPstuEncoding encoding(dtype, pdIndex, snIndex, udIndex);

    std::vector<uint8_t> &srcBuffer = modelFactory.GetPreg(src);

    ArchiRegPairList pRegLists = {
        {pdIndex, reinterpret_cast<uint8_t *>(srcBuffer.data())},
    };

    ArchiRegPairList sRegLists = {
        {RANDOM_SREG_ID0, reinterpret_cast<uint8_t *>(&dstAddr)},
    };

    ArchiRegPairList uRegLists = {
        {0, reinterpret_cast<uint8_t *>(alignData.data())},
    };

    std::vector<uint8_t> &fstreg = modelFactory.GetFstreg();

    ArchiRegPairList fstRegLists = {
        {0, reinterpret_cast<uint8_t *>(fstreg.data())},
    };

    uint8_t fst = *(reinterpret_cast<uint8_t *>(fstreg.data()));
    uint32_t validUregSize = (fst >> 1) % ONE_BLK_SIZE;
    modelFactory.SetArchiRegisters(RecRegType::PREG, pRegLists);
    modelFactory.SetArchiRegisters(RecRegType::SREG, sRegLists);
    modelFactory.SetArchiRegisters(RecRegType::USTREG, uRegLists);
    modelFactory.SetArchiRegisters(RecRegType::FSTREG, fstRegLists);
    modelFactory.SetInput(dstAddr - validUregSize, PVMemScope::UB,
                        reinterpret_cast<uint8_t *>(base - validUregSize / currentDtypeSize), validUregSize + ONE_BLK_SIZE);
    modelFactory.Run({encoding.instrValue}, 1);
    modelFactory.GetOutput(dstAddr - validUregSize, PVMemScope::UB,
                        reinterpret_cast<uint8_t *>(base - validUregSize / currentDtypeSize), validUregSize + ONE_BLK_SIZE);
    modelFactory.GetArchiRegisters(RecRegType::FSTREG, fstRegLists);
    modelFactory.GetArchiRegisters(RecRegType::USTREG, uRegLists);

    base += offset;
}

#define REGISTER_PSTU(INTRI, DATA_TYPE, TYPE)                              \
    void INTRI(vector_align &alignData, vector_bool src, DATA_TYPE *&base) \
    {                                                                      \
        PstuCompute<DATA_TYPE>(#TYPE, alignData, src, base);               \
    }
REGISTER_PSTU(pstu, uint32_t, vector_u32);
REGISTER_PSTU(pstu, uint16_t, vector_u16);

#endif

template <typename T, typename T1, typename Dist>
void VldsCompute(T& dst, T1*& base, int32_t offset, Dist dist, int32_t post)
{
    // ccec/interface: in unit of element
    // isa/chip: in unit of Byte
    offset *= sizeof(T1);
    ModelFactory& modelFactory = ModelFactory::Instance();
    uint32_t ubAddr = static_cast<uint32_t>(reinterpret_cast<uint8_t*>(base) -
        ConstDefiner::Instance().hardwareCpuBufferMap.at(Hardware::UB));
    uint32_t vdIndex = 0;
    uint32_t snIndex = RANDOM_B16_INDEX0;
    uint32_t smIndex = RANDOM_B16_INDEX1;
    encoding::VecVldsEncoding encoding(vdIndex, snIndex, smIndex, dist, post);
 
    ArchiRegPairList vRegLists = {
        {vdIndex, reinterpret_cast<uint8_t*>(dst.data())},
    };
#if defined (__NPU_ARCH__) && ((__NPU_ARCH__ == 3003) || (__NPU_ARCH__ == 3103) || (__NPU_ARCH__ == 3113))
    uint64_t ubAddrVal = static_cast<uint64_t>(ubAddr);
    uint64_t offsetVal = static_cast<uint64_t>(offset);
    uint16_t ubAddrTmp = *(reinterpret_cast<uint16_t *>(&ubAddr) + 1);
    uint64_t ubAddrValNext = static_cast<uint64_t>(ubAddrTmp);
    uint16_t offsetInTmp = *(reinterpret_cast<uint16_t *>(&offset) + 1);
    uint64_t offsetInValNext = static_cast<uint64_t>(offsetInTmp);
#endif
    ArchiRegPairList sRegLists = {
#if defined (__NPU_ARCH__) && ((__NPU_ARCH__ == 3003) || (__NPU_ARCH__ == 3103) || (__NPU_ARCH__ == 3113))
        {snIndex, reinterpret_cast<uint8_t *>(&ubAddrVal)},
        {snIndex + 1, reinterpret_cast<uint8_t *>(&ubAddrValNext)},
        {smIndex, reinterpret_cast<uint8_t *>(&offsetVal)},
        {smIndex + 1, reinterpret_cast<uint8_t *>(&offsetInValNext)},
#else
        {snIndex, reinterpret_cast<uint8_t*>(&ubAddr)},
        {snIndex + 1, reinterpret_cast<uint8_t*>(&ubAddr) + UINT16_BYTES},
        {smIndex, reinterpret_cast<uint8_t*>(&offset)},
        {smIndex + 1, reinterpret_cast<uint8_t*>(&offset) + UINT16_BYTES},
#endif
    };
    modelFactory.SetArchiRegisters(RecRegType::VREG, vRegLists);
    modelFactory.SetArchiRegisters(RecRegType::SREG, sRegLists);
    uint8_t* startAddr = reinterpret_cast<uint8_t*>(base) + offset;
    if (post == 1) {
        startAddr = reinterpret_cast<uint8_t *>(base);
        modelFactory.SetInput(ubAddr, PVMemScope::UB, startAddr, DEFAULT_BLOCK_SIZE);
    } else {
        modelFactory.SetInput(ubAddr + offset, PVMemScope::UB, startAddr, DEFAULT_BLOCK_SIZE);
    }
    modelFactory.Run({encoding.instrValue}, 1);
    ArchiRegPairList resRegLists = {
        {vdIndex, reinterpret_cast<uint8_t*>(dst.data())},
    };
    modelFactory.GetArchiRegisters(RecRegType::VREG, resRegLists);
    if (post == 1) {
        base += offset / sizeof(T1);
    }
}

template <typename T, typename T1>
void VldsCompute(T &dst0, T &dst1, T1 *&base, int32_t offset, int32_t dist, int32_t post)
{
    // ccec/interface: in unit of element
    // isa/chip: in unit of Byte
    offset *= sizeof(T1);
    ModelFactory &modelFactory = ModelFactory::Instance();
    uint32_t ubAddr = static_cast<uint32_t>(
        reinterpret_cast<uint8_t *>(base) - ConstDefiner::Instance().hardwareCpuBufferMap.at(Hardware::UB));
    constexpr uint32_t vdIndex0 = 0;
    constexpr uint32_t vdIndex1 = 1;
    constexpr uint32_t snIndex = RANDOM_B16_INDEX0;
    constexpr uint32_t smIndex = RANDOM_B16_INDEX1;

    encoding::VecVldsEncoding encoding(vdIndex0, snIndex, smIndex, dist, post);

    ArchiRegPairList vRegLists = {
        {vdIndex0, reinterpret_cast<uint8_t *>(dst0.data())},
        {vdIndex1, reinterpret_cast<uint8_t *>(dst1.data())},
    };
#if defined (__NPU_ARCH__) && ((__NPU_ARCH__ == 3003) || (__NPU_ARCH__ == 3103) || (__NPU_ARCH__ == 3113))
    uint64_t ubAddrVal = static_cast<uint64_t>(ubAddr);
    uint64_t offsetVal = static_cast<uint64_t>(offset);
    uint16_t ubAddrTmp = *(reinterpret_cast<uint16_t *>(&ubAddr) + 1);
    uint64_t ubAddrValNext = static_cast<uint64_t>(ubAddrTmp);
    uint16_t offsetInTmp = *(reinterpret_cast<uint16_t *>(&offset) + 1);
    uint64_t offsetInValNext = static_cast<uint64_t>(offsetInTmp);
#endif
    ArchiRegPairList sRegLists = {
#if defined (__NPU_ARCH__) && ((__NPU_ARCH__ == 3003) || (__NPU_ARCH__ == 3103) || (__NPU_ARCH__ == 3113))
        {snIndex, reinterpret_cast<uint8_t *>(&ubAddrVal)},
        {snIndex + 1, reinterpret_cast<uint8_t *>(&ubAddrValNext)},
        {smIndex, reinterpret_cast<uint8_t *>(&offsetVal)},
        {smIndex + 1, reinterpret_cast<uint8_t *>(&offsetInValNext)},
#else
        {snIndex, reinterpret_cast<uint8_t*>(&ubAddr)},
        {snIndex + 1, reinterpret_cast<uint8_t*>(&ubAddr) + UINT16_BYTES},
        {smIndex, reinterpret_cast<uint8_t*>(&offset)},
        {smIndex + 1, reinterpret_cast<uint8_t*>(&offset) + UINT16_BYTES},
#endif
    };
    modelFactory.SetArchiRegisters(RecRegType::VREG, vRegLists);
    modelFactory.SetArchiRegisters(RecRegType::SREG, sRegLists);
    uint8_t *startAddr = reinterpret_cast<uint8_t *>(base) + offset;
    if (post == 1) {
        startAddr = reinterpret_cast<uint8_t *>(base);
        modelFactory.SetInput(ubAddr, PVMemScope::UB, startAddr, DEFAULT_BLOCK_SIZE * 2);
    } else {
        modelFactory.SetInput(ubAddr + offset, PVMemScope::UB, startAddr, DEFAULT_BLOCK_SIZE * 2);
    }
    modelFactory.Run({encoding.instrValue}, 1);
    ArchiRegPairList resRegLists = {
        {vdIndex0, reinterpret_cast<uint8_t *>(dst0.data())},
        {vdIndex1, reinterpret_cast<uint8_t *>(dst1.data())},
    };
    modelFactory.GetArchiRegisters(RecRegType::VREG, resRegLists);
    if (post == 1) {
        base += offset / sizeof(T1);
    }
}

#define REGISTER_VEC_VLDS(INTRI, TYPE, TYPE1)                           \
    void INTRI(TYPE& dst, TYPE1* base, int32_t offset, Literal dist)    \
    {                                                                   \
        ASCENDC_LOG(ASCENDC_LOG_DEBUG,                                  \
            "%s((%s)dst, (%s*)base, int32_t offset);",                  \
            __func__, #TYPE, #TYPE1);                                   \
        VldsCompute<TYPE, TYPE1>(dst, base, offset, dist, 0);              \
    }                                                                   \
    void INTRI(TYPE &dst, TYPE1 *base, int32_t offset, int32_t dist)                             \
    {                                                                                            \
        VldsCompute<TYPE, TYPE1>(dst, base, offset, dist, 0);                                    \
    }                                                                                            \
    void INTRI(TYPE &dst, TYPE1 *&base, int32_t offset, int32_t dist, int32_t post)              \
    {                                                                                            \
        VldsCompute<TYPE, TYPE1>(dst, base, offset, dist, post);                                 \
    }                                                                                            \
    void INTRI(TYPE &dst0, TYPE &dst1, TYPE1 *base, int32_t offset, int32_t dist)                \
    {                                                                                            \
        VldsCompute<TYPE, TYPE1>(dst0, dst1, base, offset, dist, 0);                             \
    }                                                                                            \
    void INTRI(TYPE &dst0, TYPE &dst1, TYPE1 *&base, int32_t offset, int32_t dist, int32_t post) \
    {                                                                                            \
        VldsCompute<TYPE, TYPE1>(dst0, dst1, base, offset, dist, post);                          \
    }

REGISTER_VEC_VLDS(vlds, vector_s8, int8_t);
REGISTER_VEC_VLDS(vlds, vector_u8, uint8_t);
REGISTER_VEC_VLDS(vlds, vector_s16, int16_t);
REGISTER_VEC_VLDS(vlds, vector_u16, uint16_t);
REGISTER_VEC_VLDS(vlds, vector_s32, int32_t);
REGISTER_VEC_VLDS(vlds, vector_u32, uint32_t);
REGISTER_VEC_VLDS(vlds, vector_s64, int64_t);
REGISTER_VEC_VLDS(vlds, vector_u64, uint64_t);
REGISTER_VEC_VLDS(vlds, vector_bf16, bfloat16_t);
REGISTER_VEC_VLDS(vlds, vector_f16, half);
REGISTER_VEC_VLDS(vlds, vector_f32, float);

template <typename T, typename T1, typename Dist, typename PostType>
void VstsCompute(T data, T1 *&base, int32_t offset, Dist dist, vector_bool pregIndex, PostType post)
{
    // ccec/interface: in unit of element
    // isa/chip: in unit of Byte
    offset *= sizeof(T1);
    ModelFactory& modelFactory = ModelFactory::Instance();
    uint32_t ubAddr = static_cast<uint32_t>(reinterpret_cast<uint8_t*>(base) -
        ConstDefiner::Instance().hardwareCpuBufferMap.at(Hardware::UB));
    uint32_t vdIndex = 0;
    uint32_t snIndex = RANDOM_B16_INDEX0;
    uint32_t smIndex = RANDOM_B16_INDEX1;
    uint32_t pgIndex = 0;
    std::vector<uint8_t>& pregBuffer = modelFactory.GetPreg(pregIndex);
    encoding::VecVstsEncoding encoding(vdIndex, snIndex, smIndex, dist, pgIndex, post);
 
    ArchiRegPairList vRegLists = {
        {vdIndex, reinterpret_cast<uint8_t*>(data.data())}
    };
#if defined (__NPU_ARCH__) && ((__NPU_ARCH__ == 3003) || (__NPU_ARCH__ == 3103) || (__NPU_ARCH__ == 3113))
    uint64_t ubAddrVal = static_cast<uint64_t>(ubAddr);
    uint64_t offsetVal = static_cast<uint64_t>(offset);
    uint16_t ubAddrTmp = *(reinterpret_cast<uint16_t *>(&ubAddr) + 1);
    uint64_t ubAddrValNext = static_cast<uint64_t>(ubAddrTmp);
    uint16_t offsetInTmp = *(reinterpret_cast<uint16_t *>(&offset) + 1);
    uint64_t offsetInValNext = static_cast<uint64_t>(offsetInTmp);
#endif
    ArchiRegPairList sRegLists = {
#if defined (__NPU_ARCH__) && ((__NPU_ARCH__ == 3003) || (__NPU_ARCH__ == 3103) || (__NPU_ARCH__ == 3113))
        {snIndex, reinterpret_cast<uint8_t *>(&ubAddrVal)},
        {snIndex + 1, reinterpret_cast<uint8_t *>(&ubAddrValNext)},
        {smIndex, reinterpret_cast<uint8_t *>(&offsetVal)},
        {smIndex + 1, reinterpret_cast<uint8_t *>(&offsetInValNext)},
#else
        {snIndex, reinterpret_cast<uint8_t*>(&ubAddr)},
        {snIndex + 1, reinterpret_cast<uint8_t*>(&ubAddr) + UINT16_BYTES},
        {smIndex, reinterpret_cast<uint8_t*>(&offset)},
        {smIndex + 1, reinterpret_cast<uint8_t*>(&offset) + UINT16_BYTES},
#endif
    };
    ArchiRegPairList pRegLists = {
        {pgIndex, reinterpret_cast<uint8_t*>(pregBuffer.data())},
    };
 
    modelFactory.SetArchiRegisters(RecRegType::VREG, vRegLists);
    modelFactory.SetArchiRegisters(RecRegType::SREG, sRegLists);
    modelFactory.SetArchiRegisters(RecRegType::PREG, pRegLists);
    bool postUpdate = false;
    if constexpr (std::is_same_v<PostType, Literal>) {
        if (post == POST_UPDATE) {
            postUpdate = true;
        }
    } else {
        if (static_cast<int32_t>(post) == static_cast<int32_t>(Post::POST_UPDATE_VALUE)) {
            postUpdate = true;
        }
    }
    uint8_t *startAddr = reinterpret_cast<uint8_t *>(base) + offset;
    uint64_t validLength = GetStoreValidLength(pregBuffer, dist, 1);
    if (postUpdate) {
        startAddr = reinterpret_cast<uint8_t *>(base);
        modelFactory.SetInput(ubAddr, PVMemScope::UB, startAddr, validLength);
    } else {
        modelFactory.SetInput(ubAddr + offset, PVMemScope::UB, startAddr, validLength);
    }

    modelFactory.Run({encoding.instrValue}, 1);
    if (postUpdate) {
        startAddr = reinterpret_cast<uint8_t *>(base);
        modelFactory.GetOutput(ubAddr, PVMemScope::UB, startAddr, validLength);
    } else {
        modelFactory.GetOutput(ubAddr + offset, PVMemScope::UB, startAddr, validLength);
    }
    if (postUpdate) {
        base += offset / sizeof(T1);
    }
}

template <typename T, typename T1>
void VstsCompute(T src0, T src1, T1 *&base, int32_t offset, int32_t dist, vector_bool pregIndex, int32_t post)
{
    // ccec/interface: in unit of element
    // isa/chip: in unit of Byte
    offset *= sizeof(T1);
    ModelFactory &modelFactory = ModelFactory::Instance();
    uint32_t ubAddr = static_cast<uint32_t>(reinterpret_cast<uint8_t *>(base) -
                                            ConstDefiner::Instance().hardwareCpuBufferMap.at(Hardware::UB));
    constexpr uint32_t vdIndex = 0;
    constexpr uint32_t snIndex = RANDOM_B16_INDEX0;
    constexpr uint32_t smIndex = RANDOM_B16_INDEX1;
    constexpr uint32_t pgIndex = 0;
    std::vector<uint8_t> &pregBuffer = modelFactory.GetPreg(pregIndex);
    encoding::VecVstsEncoding encoding(vdIndex, snIndex, smIndex, dist, pgIndex, post);

    ArchiRegPairList vRegLists = {
        {vdIndex, reinterpret_cast<uint8_t *>(src0.data())}, {vdIndex + 1, reinterpret_cast<uint8_t *>(src1.data())}};
#if defined (__NPU_ARCH__) && ((__NPU_ARCH__ == 3003) || (__NPU_ARCH__ == 3103) || (__NPU_ARCH__ == 3113))
    uint64_t ubAddrVal = static_cast<uint64_t>(ubAddr);
    uint64_t offsetVal = static_cast<uint64_t>(offset);
    uint16_t ubAddrTmp = *(reinterpret_cast<uint16_t *>(&ubAddr) + 1);
    uint64_t ubAddrValNext = static_cast<uint64_t>(ubAddrTmp);
    uint16_t offsetInTmp = *(reinterpret_cast<uint16_t *>(&offset) + 1);
    uint64_t offsetInValNext = static_cast<uint64_t>(offsetInTmp);
#endif
    ArchiRegPairList sRegLists = {
#if defined (__NPU_ARCH__) && ((__NPU_ARCH__ == 3003) || (__NPU_ARCH__ == 3103) || (__NPU_ARCH__ == 3113))
        {snIndex, reinterpret_cast<uint8_t *>(&ubAddrVal)},
        {snIndex + 1, reinterpret_cast<uint8_t *>(&ubAddrValNext)},
        {smIndex, reinterpret_cast<uint8_t *>(&offsetVal)},
        {smIndex + 1, reinterpret_cast<uint8_t *>(&offsetInValNext)},
#else
        {snIndex, reinterpret_cast<uint8_t*>(&ubAddr)},
        {snIndex + 1, reinterpret_cast<uint8_t*>(&ubAddr) + UINT16_BYTES},
        {smIndex, reinterpret_cast<uint8_t*>(&offset)},
        {smIndex + 1, reinterpret_cast<uint8_t*>(&offset) + UINT16_BYTES},
#endif
    };
    ArchiRegPairList pRegLists = {
        { pgIndex, reinterpret_cast<uint8_t *>(pregBuffer.data()) },
    };

    modelFactory.SetArchiRegisters(RecRegType::VREG, vRegLists);
    modelFactory.SetArchiRegisters(RecRegType::SREG, sRegLists);
    modelFactory.SetArchiRegisters(RecRegType::PREG, pRegLists);

    bool postUpdate = false;
    if (static_cast<int32_t>(post) == static_cast<int32_t>(Post::POST_UPDATE_VALUE)) {
        postUpdate = true;
    }
    uint8_t *startAddr = reinterpret_cast<uint8_t *>(base) + offset;
    uint64_t validLength = VECTOR_REG_WIDTH * 2;
    if (postUpdate) {
        startAddr = reinterpret_cast<uint8_t *>(base);
        modelFactory.SetInput(ubAddr, PVMemScope::UB, startAddr, validLength);
    } else {
        modelFactory.SetInput(ubAddr + offset, PVMemScope::UB, startAddr, validLength);
    }
    modelFactory.Run({ encoding.instrValue }, 1);

    if (postUpdate) {
        startAddr = reinterpret_cast<uint8_t *>(base);
        modelFactory.GetOutput(ubAddr, PVMemScope::UB, startAddr, validLength);
    } else {
        modelFactory.GetOutput(ubAddr + offset, PVMemScope::UB, startAddr, validLength);
    }

    if (postUpdate) {
        base += offset / sizeof(T1);
    }
}

#define REGISTER_VEC_VSTS(INTRI, TYPE, TYPE1)                                           \
    void INTRI(TYPE dst, TYPE1* base, int32_t offset, Literal dist, vector_bool preg)   \
    {                                                                                   \
        ASCENDC_LOG(ASCENDC_LOG_DEBUG,                                                  \
            "%s((%s)dst, (%s*)base, int32_t offset, vector_bool preg);",                \
            __func__, #TYPE, #TYPE1);                                                   \
        VstsCompute<TYPE, TYPE1>(dst, base, offset, dist, preg, 0);                     \
    }                                                                                   \
    void INTRI(TYPE dst, TYPE1 *base, int32_t offset, int32_t dist, vector_bool preg)                                 \
    {                                                                                                                 \
        ASCENDC_LOG(                                                                                                  \
            ASCENDC_LOG_DEBUG, "%s((%s)dst, (%s*)base, int32_t offset, vector_bool preg);", __func__, #TYPE, #TYPE1); \
        VstsCompute<TYPE, TYPE1>(dst, base, offset, dist, preg, 0);                                                   \
    }                                                                                                                 \
    void INTRI(TYPE dst, TYPE1 *&base, int32_t offset, Literal dist, vector_bool preg, Literal post)                  \
    {                                                                                                                 \
        ASCENDC_LOG(                                                                                                  \
            ASCENDC_LOG_DEBUG, "%s((%s)dst, (%s*)base, int32_t offset, vector_bool preg);", __func__, #TYPE, #TYPE1); \
        VstsCompute<TYPE, TYPE1>(dst, base, offset, dist, preg, post);                                                \
    }                                                                                                                 \
    void INTRI(TYPE dst, TYPE1 *&base, int32_t offset, int32_t dist, vector_bool preg, int32_t post)                  \
    {                                                                                                                 \
        ASCENDC_LOG(                                                                                                  \
            ASCENDC_LOG_DEBUG, "%s((%s)dst, (%s*)base, int32_t offset, vector_bool preg);", __func__, #TYPE, #TYPE1); \
        VstsCompute<TYPE, TYPE1>(dst, base, offset, dist, preg, post);                                                \
    }                                                                                                                 \
    void INTRI(TYPE src0, TYPE src1, TYPE1 *base, int32_t offset, int32_t dist, vector_bool preg)                     \
    {                                                                                                                 \
        VstsCompute<TYPE, TYPE1>(src0, src1, base, offset, dist, preg, 0);                                            \
    }

REGISTER_VEC_VSTS(vsts, vector_s8, int8_t);
REGISTER_VEC_VSTS(vsts, vector_u8, uint8_t);
REGISTER_VEC_VSTS(vsts, vector_s16, int16_t);
REGISTER_VEC_VSTS(vsts, vector_u16, uint16_t);
REGISTER_VEC_VSTS(vsts, vector_s32, int32_t);
REGISTER_VEC_VSTS(vsts, vector_u32, uint32_t);
REGISTER_VEC_VSTS(vsts, vector_s64, int64_t);
REGISTER_VEC_VSTS(vsts, vector_u64, uint64_t);
REGISTER_VEC_VSTS(vsts, vector_bf16, bfloat16_t);
REGISTER_VEC_VSTS(vsts, vector_f16, half);
REGISTER_VEC_VSTS(vsts, vector_f32, float);

template <typename T, typename T1>
void VsldbCompute(T& dst, T1*& base, int32_t config, vector_bool pregIndex, int32_t post)
{
    ModelFactory& modelFactory = ModelFactory::Instance();
    uint32_t ubAddr = static_cast<uint32_t>(reinterpret_cast<uint8_t*>(base) -
        ConstDefiner::Instance().hardwareCpuBufferMap.at(Hardware::UB));
    uint32_t vdIndex = 0;
    uint8_t pgIndex = 0;
    uint32_t snIndex = RANDOM_B16_INDEX0;
    uint32_t smIndex = RANDOM_B16_INDEX1;

    std::vector<uint8_t>& pregBuffer = modelFactory.GetPreg(pregIndex);
    uint32_t blockStride = static_cast<uint32_t>(config) >> UINT16_BITS;
    uint32_t repeatStride = static_cast<uint32_t>(config) & 0xffff;
    uint64_t validlength = repeatStride * ONE_BLK_SIZE;
    validlength += GetStoreValidLength(pregBuffer, NORM, blockStride);
    encoding::VecVsldbEncoding encoding(vdIndex, snIndex, smIndex, pgIndex, post);
 
    ArchiRegPairList vRegLists = {
        {vdIndex, reinterpret_cast<uint8_t*>(dst.data())},
    };
    ArchiRegPairList pRegLists = {
        {pgIndex, reinterpret_cast<uint8_t*>(pregBuffer.data())},
    };
    ArchiRegPairList sRegLists = {
        {snIndex, reinterpret_cast<uint8_t*>(&ubAddr)},
        {snIndex + 1, reinterpret_cast<uint8_t*>(&ubAddr) + UINT16_BYTES},
        {smIndex, reinterpret_cast<uint8_t*>(&config)},
        {smIndex + 1, reinterpret_cast<uint8_t*>(&config) + UINT16_BYTES},
    };
    modelFactory.SetArchiRegisters(RecRegType::VREG, vRegLists);
    modelFactory.SetArchiRegisters(RecRegType::SREG, sRegLists);
    modelFactory.SetArchiRegisters(RecRegType::PREG, pRegLists);
    modelFactory.SetInput(ubAddr, PVMemScope::UB, reinterpret_cast<uint8_t*>(base), validlength);
    modelFactory.Run({encoding.instrValue}, 1);
    ArchiRegPairList resRegLists = {
        {vdIndex, reinterpret_cast<uint8_t*>(dst.data())},
    };
    modelFactory.GetArchiRegisters(RecRegType::VREG, resRegLists);
    if (static_cast<int32_t>(post) == static_cast<int32_t>(Post::POST_UPDATE_VALUE)) {
        base += repeatStride * ONE_BLK_SIZE / sizeof(T1);
    }
}
 
#define REGISTER_VEC_VSLDB(INTRI, TYPE, TYPE1)                                \
    void INTRI(TYPE& dst, TYPE1* base, int32_t config, vector_bool preg)      \
    {                                                                         \
        ASCENDC_LOG(ASCENDC_LOG_DEBUG,                                        \
            "%s((%s)dst, (%s*)base, int32_t config, vector_bool preg);",      \
            __func__, #TYPE, #TYPE1);                                         \
        VsldbCompute<TYPE, TYPE1>(dst, base, config, preg, 0);                   \
    }                                                                         \
    void INTRI(TYPE &dst, TYPE1 *&base, int32_t config, vector_bool preg, int32_t post) \
    {                                                                                   \
        VsldbCompute<TYPE, TYPE1>(dst, base, config, preg, post);                       \
    }

REGISTER_VEC_VSLDB(vsldb, vector_s8, int8_t);
REGISTER_VEC_VSLDB(vsldb, vector_u8, uint8_t);
REGISTER_VEC_VSLDB(vsldb, vector_s16, int16_t);
REGISTER_VEC_VSLDB(vsldb, vector_u16, uint16_t);
REGISTER_VEC_VSLDB(vsldb, vector_s32, int32_t);
REGISTER_VEC_VSLDB(vsldb, vector_u32, uint32_t);
REGISTER_VEC_VSLDB(vsldb, vector_s64, int64_t);
REGISTER_VEC_VSLDB(vsldb, vector_bf16, bfloat16_t);
REGISTER_VEC_VSLDB(vsldb, vector_f16, half);
REGISTER_VEC_VSLDB(vsldb, vector_f32, float);

template <typename T, typename T1>
void VsstbCompute(const std::string& dataType, T data, T1*& base, int32_t config, vector_bool pregIndex, int32_t post)
{
    ModelFactory& modelFactory = ModelFactory::Instance();
    constexpr int strOffset = 7;
    std::string dtype = dataType.substr(strOffset);
    uint32_t ubAddr = static_cast<uint32_t>(reinterpret_cast<uint8_t*>(base) -
        ConstDefiner::Instance().hardwareCpuBufferMap.at(Hardware::UB));
    uint32_t vdIndex = 0;
    uint32_t snIndex = RANDOM_B16_INDEX0;
    uint32_t smIndex = RANDOM_B16_INDEX1;
    uint32_t pgIndex = 0;
    std::vector<uint8_t>& pregBuffer = modelFactory.GetPreg(pregIndex);
    uint32_t blockStride = static_cast<uint32_t>(config) >> UINT16_BITS;
    uint32_t repeatStride = static_cast<uint32_t>(config) & 0xffff;
    encoding::VecVsstbEncoding encoding(dtype, vdIndex, snIndex, smIndex, pgIndex, post);
 
    ArchiRegPairList sRegLists = {
        {snIndex, reinterpret_cast<uint8_t*>(&ubAddr)},
        {snIndex + 1, reinterpret_cast<uint8_t*>(&ubAddr) + UINT16_BYTES},
        {smIndex, reinterpret_cast<uint8_t*>(&config)},
        {smIndex + 1, reinterpret_cast<uint8_t*>(&config) + UINT16_BYTES},
    };
    ArchiRegPairList pRegLists = {
        {pgIndex, reinterpret_cast<uint8_t*>(pregBuffer.data())},
    };
    ArchiRegPairList vRegLists = {
        {vdIndex, reinterpret_cast<uint8_t*>(data.data())}
    };
    modelFactory.SetArchiRegisters(RecRegType::VREG, vRegLists);
    modelFactory.SetArchiRegisters(RecRegType::SREG, sRegLists);
    modelFactory.SetArchiRegisters(RecRegType::PREG, pRegLists);
    uint32_t validlength = repeatStride * ONE_BLK_SIZE;
    validlength += GetStoreValidLength(pregBuffer, NORM, blockStride);
    modelFactory.SetInput(ubAddr, PVMemScope::UB, reinterpret_cast<uint8_t *>(base), validlength);
    modelFactory.Run({encoding.instrValue}, 1);

    modelFactory.GetOutput(ubAddr, PVMemScope::UB, reinterpret_cast<uint8_t*>(base), validlength);
    if (static_cast<int32_t>(post) == static_cast<int32_t>(Post::POST_UPDATE_VALUE)) {
        base += repeatStride * ONE_BLK_SIZE / sizeof(T1);
    }
}

#define REGISTER_VEC_VSSTB(INTRI, TYPE, TYPE1)                                          \
    void INTRI(TYPE data, TYPE1* base, int32_t config, vector_bool preg)                \
    {                                                                                   \
        ASCENDC_LOG(ASCENDC_LOG_DEBUG,                                                  \
            "%s((%s)data, (%s*)base, int32_t config, vector_bool preg);",               \
            __func__, #TYPE, #TYPE1);                                                   \
        VsstbCompute<TYPE, TYPE1>(#TYPE, data, base, config, preg, 0);                     \
    }                                                                                   \
    void INTRI(TYPE data, TYPE1 *&base, int32_t config, vector_bool preg, int32_t post)                               \
    {                                                                                                                 \
        ASCENDC_LOG(ASCENDC_LOG_DEBUG, "%s((%s)data, (%s*)base, int32_t config, vector_bool preg);", __func__, #TYPE, \
                    #TYPE1);                                                                                          \
        VsstbCompute<TYPE, TYPE1>(#TYPE, data, base, config, preg, post);                                             \
    }

REGISTER_VEC_VSSTB(vsstb, vector_s8, int8_t);
REGISTER_VEC_VSSTB(vsstb, vector_u8, uint8_t);
REGISTER_VEC_VSSTB(vsstb, vector_s16, int16_t);
REGISTER_VEC_VSSTB(vsstb, vector_u16, uint16_t);
REGISTER_VEC_VSSTB(vsstb, vector_s32, int32_t);
REGISTER_VEC_VSSTB(vsstb, vector_u32, uint32_t);
REGISTER_VEC_VSSTB(vsstb, vector_bf16, bfloat16_t);
REGISTER_VEC_VSSTB(vsstb, vector_f16, half);
REGISTER_VEC_VSSTB(vsstb, vector_f32, float);


template <typename T, typename T1, typename Dist>
void VldCompute(T &dst, T1 *&base, vector_address offset, Dist dist, int32_t post)
{
    ModelFactory &modelFactory = ModelFactory::Instance();
    uint32_t ubAddr = static_cast<uint32_t>(reinterpret_cast<uint8_t *>(base) -
                                            ConstDefiner::Instance().hardwareCpuBufferMap.at(Hardware::UB));
    uint32_t vdIndex = 0;
    uint32_t snIndex = RANDOM_B16_INDEX0;
    uint32_t smIndex = RANDOM_B16_INDEX1;

    encoding::VecVldsEncoding encoding(vdIndex, snIndex, smIndex, dist, post);

    ArchiRegPairList vRegLists = {
        { vdIndex, reinterpret_cast<uint8_t *>(dst.data()) },
    };
    int32_t offsetIn = offset.value;
#if defined (__NPU_ARCH__) && ((__NPU_ARCH__ == 3003) || (__NPU_ARCH__ == 3103) || (__NPU_ARCH__ == 3113))
    uint64_t ubAddrVal = static_cast<uint64_t>(ubAddr);
    uint64_t offsetInVal = static_cast<uint64_t>(offsetIn);
    uint16_t ubAddrTmp = *(reinterpret_cast<uint16_t *>(&ubAddr) + 1);
    uint64_t ubAddrValNext = static_cast<uint64_t>(ubAddrTmp);
    uint16_t offsetInTmp = *(reinterpret_cast<uint16_t *>(&offsetIn) + 1);
    uint64_t offsetInValNext = static_cast<uint64_t>(offsetInTmp);
#endif
    ArchiRegPairList sRegLists = {
#if defined (__NPU_ARCH__) && ((__NPU_ARCH__ == 3003) || (__NPU_ARCH__ == 3103) || (__NPU_ARCH__ == 3113))
        {snIndex, reinterpret_cast<uint8_t *>(&ubAddrVal)},
        {snIndex + 1, reinterpret_cast<uint8_t *>(&ubAddrValNext)},
        {smIndex, reinterpret_cast<uint8_t *>(&offsetInVal) },
        {smIndex + 1, reinterpret_cast<uint8_t *>(&offsetInValNext)},
#else
        {snIndex, reinterpret_cast<uint8_t *>(&ubAddr)},
        {snIndex + 1, reinterpret_cast<uint8_t *>(&ubAddr) + UINT16_BYTES},
        {smIndex, reinterpret_cast<uint8_t *>(&offsetIn)},
        {smIndex + 1, reinterpret_cast<uint8_t *>(&offsetIn) + UINT16_BYTES},
#endif
    };
    modelFactory.SetArchiRegisters(RecRegType::VREG, vRegLists);
    modelFactory.SetArchiRegisters(RecRegType::SREG, sRegLists);
    uint8_t *startAddr = reinterpret_cast<uint8_t *>(base) + offsetIn;
    modelFactory.SetInput(ubAddr + offsetIn, PVMemScope::UB, startAddr, DEFAULT_BLOCK_SIZE);
    modelFactory.Run({ encoding.instrValue }, 1);
    ArchiRegPairList resRegLists = {
        { vdIndex, reinterpret_cast<uint8_t *>(dst.data()) },
    };
    modelFactory.GetArchiRegisters(RecRegType::VREG, resRegLists);
}

template <typename T, typename T1>
void VldCompute(T &dst0, T &dst1, T1 *&base, vector_address offset, int32_t dist, int32_t post)
{
    // ccec/interface: in unit of element
    // isa/chip: in unit of Byte
    ModelFactory &modelFactory = ModelFactory::Instance();
    uint32_t ubAddr = static_cast<uint32_t>(
        reinterpret_cast<uint8_t *>(base) - ConstDefiner::Instance().hardwareCpuBufferMap.at(Hardware::UB));
    constexpr uint32_t vdIndex0 = 0;
    constexpr uint32_t vdIndex1 = 1;
    constexpr uint32_t snIndex = RANDOM_B16_INDEX0;
    constexpr uint32_t smIndex = RANDOM_B16_INDEX1;

    encoding::VecVldsEncoding encoding(vdIndex0, snIndex, smIndex, dist, post);

    ArchiRegPairList vRegLists = {
        {vdIndex0, reinterpret_cast<uint8_t *>(dst0.data())},
        {vdIndex1, reinterpret_cast<uint8_t *>(dst1.data())},
    };
    int32_t offsetIn = offset.value;
#if defined (__NPU_ARCH__) && ((__NPU_ARCH__ == 3003) || (__NPU_ARCH__ == 3103) || (__NPU_ARCH__ == 3113))
    uint64_t ubAddrVal = static_cast<uint64_t>(ubAddr);
    uint64_t offsetInVal = static_cast<uint64_t>(offsetIn);
    uint16_t ubAddrTmp = *(reinterpret_cast<uint16_t *>(&ubAddr) + 1);
    uint64_t ubAddrValNext = static_cast<uint64_t>(ubAddrTmp);
    uint16_t offsetInTmp = *(reinterpret_cast<uint16_t *>(&offsetIn) + 1);
    uint64_t offsetInValNext = static_cast<uint64_t>(offsetInTmp);
#endif
    ArchiRegPairList sRegLists = {
#if defined (__NPU_ARCH__) && ((__NPU_ARCH__ == 3003) || (__NPU_ARCH__ == 3103) || (__NPU_ARCH__ == 3113))
        {snIndex, reinterpret_cast<uint8_t *>(&ubAddrVal)},
        {snIndex + 1, reinterpret_cast<uint8_t *>(&ubAddrValNext)},
        {smIndex, reinterpret_cast<uint8_t *>(&offsetInVal) },
        {smIndex + 1, reinterpret_cast<uint8_t *>(&offsetInValNext)},
#else
        {snIndex, reinterpret_cast<uint8_t *>(&ubAddr)},
        {snIndex + 1, reinterpret_cast<uint8_t *>(&ubAddr) + UINT16_BYTES},
        {smIndex, reinterpret_cast<uint8_t *>(&offsetIn)},
        {smIndex + 1, reinterpret_cast<uint8_t *>(&offsetIn) + UINT16_BYTES},
#endif
    };
    modelFactory.SetArchiRegisters(RecRegType::VREG, vRegLists);
    modelFactory.SetArchiRegisters(RecRegType::SREG, sRegLists);
    uint8_t *startAddr = reinterpret_cast<uint8_t *>(base) + offsetIn;
    modelFactory.SetInput(ubAddr + offsetIn, PVMemScope::UB, startAddr, DEFAULT_BLOCK_SIZE * 2);

    modelFactory.Run({encoding.instrValue}, 1);
    ArchiRegPairList resRegLists = {
        {vdIndex0, reinterpret_cast<uint8_t *>(dst0.data())},
        {vdIndex1, reinterpret_cast<uint8_t *>(dst1.data())},
    };
    modelFactory.GetArchiRegisters(RecRegType::VREG, resRegLists);
}

#define REGISTER_VEC_VLD(INTRI, TYPE, TYPE1)                                                     \
    void INTRI(TYPE &dst, TYPE1 *base, vector_address offset, int32_t dist)                      \
    {                                                                                            \
        VldCompute<TYPE, TYPE1>(dst, base, offset, dist, 0);                                     \
    }                                                                                            \
    void INTRI(TYPE &dst0, TYPE &dst1, TYPE1 *base, vector_address offset, int32_t dist)         \
    {                                                                                            \
        VldCompute<TYPE, TYPE1>(dst0, dst1, base, offset, dist, 0);                              \
    }

REGISTER_VEC_VLD(vld, vector_s8, int8_t);
REGISTER_VEC_VLD(vld, vector_u8, uint8_t);
REGISTER_VEC_VLD(vld, vector_s16, int16_t);
REGISTER_VEC_VLD(vld, vector_u16, uint16_t);
REGISTER_VEC_VLD(vld, vector_s32, int32_t);
REGISTER_VEC_VLD(vld, vector_u32, uint32_t);
REGISTER_VEC_VLD(vld, vector_bf16, bfloat16_t);
REGISTER_VEC_VLD(vld, vector_f16, half);
REGISTER_VEC_VLD(vld, vector_f32, float);
REGISTER_VEC_VLD(vld, vector_s64, int64_t);
REGISTER_VEC_VLD(vld, vector_u64, uint64_t);

template <typename T, typename T1, typename Dist, typename PostType>
void VstCompute(T data, T1 *&base, vector_address offset, Dist dist, vector_bool pregIndex, PostType post)
{
    // ccec/interface: in unit of element
    // isa/chip: in unit of Byte
    ModelFactory &modelFactory = ModelFactory::Instance();
    uint32_t ubAddr = static_cast<uint32_t>(reinterpret_cast<uint8_t *>(base) -
                                            ConstDefiner::Instance().hardwareCpuBufferMap.at(Hardware::UB));
    uint32_t vdIndex = 0;
    uint32_t snIndex = RANDOM_B16_INDEX0;
    uint32_t smIndex = RANDOM_B16_INDEX1;
    uint32_t pgIndex = 0;
    std::vector<uint8_t> &pregBuffer = modelFactory.GetPreg(pregIndex);
    encoding::VecVstsEncoding encoding(vdIndex, snIndex, smIndex, dist, pgIndex, post);

    int32_t offsetIn = offset.value;

    ArchiRegPairList vRegLists = { { vdIndex, reinterpret_cast<uint8_t *>(data.data()) } };
#if defined (__NPU_ARCH__) && ((__NPU_ARCH__ == 3003) || (__NPU_ARCH__ == 3103) || (__NPU_ARCH__ == 3113))
    uint64_t ubAddrVal = static_cast<uint64_t>(ubAddr);
    uint64_t offsetInVal = static_cast<uint64_t>(offsetIn);
    uint16_t ubAddrTmp = *(reinterpret_cast<uint16_t *>(&ubAddr) + 1);
    uint64_t ubAddrValNext = static_cast<uint64_t>(ubAddrTmp);
    uint16_t offsetInTmp = *(reinterpret_cast<uint16_t *>(&offsetIn) + 1);
    uint64_t offsetInValNext = static_cast<uint64_t>(offsetInTmp);
#endif
    ArchiRegPairList sRegLists = {
#if defined (__NPU_ARCH__) && ((__NPU_ARCH__ == 3003) || (__NPU_ARCH__ == 3103) || (__NPU_ARCH__ == 3113))
        {snIndex, reinterpret_cast<uint8_t *>(&ubAddrVal)},
        {snIndex + 1, reinterpret_cast<uint8_t *>(&ubAddrValNext)},
        {smIndex, reinterpret_cast<uint8_t *>(&offsetInVal) },
        {smIndex + 1, reinterpret_cast<uint8_t *>(&offsetInValNext)},
#else
        {snIndex, reinterpret_cast<uint8_t *>(&ubAddr)},
        {snIndex + 1, reinterpret_cast<uint8_t *>(&ubAddr) + UINT16_BYTES},
        {smIndex, reinterpret_cast<uint8_t *>(&offsetIn)},
        {smIndex + 1, reinterpret_cast<uint8_t *>(&offsetIn) + UINT16_BYTES},
#endif
    };
    ArchiRegPairList pRegLists = {
        { pgIndex, reinterpret_cast<uint8_t *>(pregBuffer.data()) },
    };

    modelFactory.SetArchiRegisters(RecRegType::VREG, vRegLists);
    modelFactory.SetArchiRegisters(RecRegType::SREG, sRegLists);
    modelFactory.SetArchiRegisters(RecRegType::PREG, pRegLists);

    uint8_t *startAddr = reinterpret_cast<uint8_t *>(base) + offsetIn;
    uint64_t validLength = GetStoreValidLength(pregBuffer, dist, 1);
    modelFactory.SetInput(ubAddr + offsetIn, PVMemScope::UB, startAddr, validLength);

    modelFactory.Run({ encoding.instrValue }, 1);

    modelFactory.GetOutput(ubAddr + offsetIn, PVMemScope::UB, startAddr, validLength);
}

template <typename T, typename T1>
void VstCompute(T src0, T src1, T1 *&base, vector_address offset, int32_t dist, vector_bool pregIndex, int32_t post)
{
    // ccec/interface: in unit of element
    // isa/chip: in unit of Byte
    ModelFactory &modelFactory = ModelFactory::Instance();
    uint32_t ubAddr = static_cast<uint32_t>(reinterpret_cast<uint8_t *>(base) -
                                            ConstDefiner::Instance().hardwareCpuBufferMap.at(Hardware::UB));
    constexpr uint32_t vdIndex = 0;
    constexpr uint32_t snIndex = RANDOM_B16_INDEX0;
    constexpr uint32_t smIndex = RANDOM_B16_INDEX1;
    constexpr uint32_t pgIndex = 0;
    std::vector<uint8_t> &pregBuffer = modelFactory.GetPreg(pregIndex);
    encoding::VecVstsEncoding encoding(vdIndex, snIndex, smIndex, dist, pgIndex, post);

    ArchiRegPairList vRegLists = {
        {vdIndex, reinterpret_cast<uint8_t *>(src0.data())},
        {vdIndex + 1, reinterpret_cast<uint8_t *>(src1.data())}};

    int32_t offsetIn = offset.value;

#if defined (__NPU_ARCH__) && ((__NPU_ARCH__ == 3003) || (__NPU_ARCH__ == 3103) || (__NPU_ARCH__ == 3113))
    uint64_t ubAddrVal = static_cast<uint64_t>(ubAddr);
    uint64_t offsetInVal = static_cast<uint64_t>(offsetIn);
    uint16_t ubAddrTmp = *(reinterpret_cast<uint16_t *>(&ubAddr) + 1);
    uint64_t ubAddrValNext = static_cast<uint64_t>(ubAddrTmp);
    uint16_t offsetInTmp = *(reinterpret_cast<uint16_t *>(&offsetIn) + 1);
    uint64_t offsetInValNext = static_cast<uint64_t>(offsetInTmp);
#endif
    ArchiRegPairList sRegLists = {
#if defined (__NPU_ARCH__) && ((__NPU_ARCH__ == 3003) || (__NPU_ARCH__ == 3103) || (__NPU_ARCH__ == 3113))
        {snIndex, reinterpret_cast<uint8_t *>(&ubAddrVal)},
        {snIndex + 1, reinterpret_cast<uint8_t *>(&ubAddrValNext)},
        {smIndex, reinterpret_cast<uint8_t *>(&offsetInVal) },
        {smIndex + 1, reinterpret_cast<uint8_t *>(&offsetInValNext)},
#else
        {snIndex, reinterpret_cast<uint8_t *>(&ubAddr)},
        {snIndex + 1, reinterpret_cast<uint8_t *>(&ubAddr) + UINT16_BYTES},
        {smIndex, reinterpret_cast<uint8_t *>(&offsetIn)},
        {smIndex + 1, reinterpret_cast<uint8_t *>(&offsetIn) + UINT16_BYTES},
#endif
    };
    ArchiRegPairList pRegLists = {
        { pgIndex, reinterpret_cast<uint8_t *>(pregBuffer.data()) },
    };

    modelFactory.SetArchiRegisters(RecRegType::VREG, vRegLists);
    modelFactory.SetArchiRegisters(RecRegType::SREG, sRegLists);
    modelFactory.SetArchiRegisters(RecRegType::PREG, pRegLists);

    uint8_t *startAddr = reinterpret_cast<uint8_t *>(base) + offsetIn;
    uint64_t validLength = VECTOR_REG_WIDTH * 2;
    modelFactory.SetInput(ubAddr + offsetIn, PVMemScope::UB, startAddr, validLength);
    modelFactory.Run({ encoding.instrValue }, 1);

    modelFactory.GetOutput(ubAddr + offsetIn, PVMemScope::UB, startAddr, validLength);
}

#define REGISTER_VEC_VST(INTRI, TYPE, TYPE1)                                                                          \
    void INTRI(TYPE dst, TYPE1 *base, vector_address offset, int32_t dist, vector_bool preg)                          \
    {                                                                                                                 \
        ASCENDC_LOG(                                                                                                  \
            ASCENDC_LOG_DEBUG, "%s((%s)dst, (%s*)base, int32_t offset, vector_bool preg);", __func__, #TYPE, #TYPE1); \
        VstCompute<TYPE, TYPE1>(dst, base, offset, dist, preg, 0);                                                    \
    }                                                                                                                 \
    void INTRI(TYPE src0, TYPE src1, TYPE1 *base, vector_address offset, int32_t dist, vector_bool preg)              \
    {                                                                                                                 \
        VstCompute<TYPE, TYPE1>(src0, src1, base, offset, dist, preg, 0);                                             \
    }

REGISTER_VEC_VST(vst, vector_s8, int8_t);
REGISTER_VEC_VST(vst, vector_u8, uint8_t);
REGISTER_VEC_VST(vst, vector_s16, int16_t);
REGISTER_VEC_VST(vst, vector_u16, uint16_t);
REGISTER_VEC_VST(vst, vector_s32, int32_t);
REGISTER_VEC_VST(vst, vector_u32, uint32_t);
REGISTER_VEC_VST(vst, vector_bf16, bfloat16_t);
REGISTER_VEC_VST(vst, vector_f16, half);
REGISTER_VEC_VST(vst, vector_f32, float);
REGISTER_VEC_VST(vst, vector_s64, int64_t);
REGISTER_VEC_VST(vst, vector_u64, uint64_t);

template <typename T>
void VldaCompute(const std::string &dataType, vector_align &alignData, T *base, vector_address offset)
{
    (void)dataType;
    ModelFactory &modelFactory = ModelFactory::Instance();
    uint32_t srcAddr = static_cast<uint32_t>(reinterpret_cast<uint8_t *>(base) -
                                             ConstDefiner::Instance().hardwareCpuBufferMap.at(Hardware::UB));
    uint8_t snIndex = RANDOM_SREG_ID0;
    uint8_t udIndex = 0;

    encoding::VecVldasEncoding encoding(snIndex, udIndex);
#if defined (__NPU_ARCH__) && ((__NPU_ARCH__ == 3003) || (__NPU_ARCH__ == 3103) || (__NPU_ARCH__ == 3113))
    uint64_t scalarVal = static_cast<uint64_t>(srcAddr);
#endif
    ArchiRegPairList sRegLists = {
#if defined (__NPU_ARCH__) && ((__NPU_ARCH__ == 3003) || (__NPU_ARCH__ == 3103) || (__NPU_ARCH__ == 3113))
        {snIndex, reinterpret_cast<uint8_t *>(&scalarVal)},
#else
        {snIndex, reinterpret_cast<uint8_t*>(&srcAddr)},
#endif
    };
    ArchiRegPairList uRegLists = {
        { udIndex, reinterpret_cast<uint8_t *>(alignData.data()) },
    };

    modelFactory.SetArchiRegisters(RecRegType::SREG, sRegLists);
    modelFactory.SetArchiRegisters(RecRegType::ULDREG, uRegLists);
    modelFactory.SetInput(srcAddr, PVMemScope::UB, reinterpret_cast<uint8_t *>(base) + offset.value, ONE_BLK_SIZE);
    modelFactory.Run({ encoding.instrValue }, 1);
    modelFactory.GetArchiRegisters(RecRegType::ULDREG, uRegLists);
}

#define REGISTER_VEC_VLDA(INTRI, TYPE)                                                              \
    void INTRI(vector_align &alignData, TYPE *base, vector_address offset)                                                  \
    {                                                                                                \
        ASCENDC_LOG(ASCENDC_LOG_DEBUG, "%s(vector_align& alignData, (%s*&)base);", __func__, #TYPE); \
        VldaCompute<TYPE>(#TYPE, alignData, base, offset);                                                  \
    }

REGISTER_VEC_VLDA(vlda, int8_t);
REGISTER_VEC_VLDA(vlda, uint8_t);
REGISTER_VEC_VLDA(vlda, half);
REGISTER_VEC_VLDA(vlda, int16_t);
REGISTER_VEC_VLDA(vlda, uint16_t);
REGISTER_VEC_VLDA(vlda, bfloat16_t);
REGISTER_VEC_VLDA(vlda, float);
REGISTER_VEC_VLDA(vlda, uint32_t);
REGISTER_VEC_VLDA(vlda, int32_t);
REGISTER_VEC_VLDA(vlda, uint64_t);
REGISTER_VEC_VLDA(vlda, int64_t);

#if defined (__NPU_ARCH__) && ((__NPU_ARCH__ == 3101) || (__NPU_ARCH__ == 5102))
template <typename T, typename T1>
void VlduCompute(const std::string &dataType, T &dst, vector_align &alignData, vector_address& offset, T1 *base, uint32_t inc)
{
    (void)(inc);
    ModelFactory &modelFactory = ModelFactory::Instance();
    std::string dtype = dataType.substr(0);
    uint32_t sOffset = AscendC::GetVecLen();

    uint32_t srcAddr = static_cast<uint32_t>(reinterpret_cast<uint8_t *>(base) -
                                             ConstDefiner::Instance().hardwareCpuBufferMap.at(Hardware::UB));
    uint8_t snIndex = RANDOM_SREG_ID0;
    uint8_t stIndex = RANDOM_SREG_ID1;
    uint8_t udIndex = 0;
    uint8_t vdIndex = 0;

    encoding::VecVldusEncoding encoding(vdIndex, snIndex, stIndex, udIndex);

    ArchiRegPairList sRegLists = {
        { RANDOM_SREG_ID0, reinterpret_cast<uint8_t *>(&srcAddr) },
        { RANDOM_SREG_ID1, reinterpret_cast<uint8_t *>(&sOffset) },
    };
    ArchiRegPairList uRegLists = {
        { udIndex, reinterpret_cast<uint8_t *>(alignData.data()) },
    };
    ArchiRegPairList vRegLists = {
        { vdIndex, reinterpret_cast<uint8_t *>(dst.data()) },
    };
    modelFactory.SetArchiRegisters(RecRegType::SREG, sRegLists);
    modelFactory.SetArchiRegisters(RecRegType::ULDREG, uRegLists);
    modelFactory.SetArchiRegisters(RecRegType::VREG, vRegLists);
    modelFactory.SetInput(srcAddr, PVMemScope::UB, reinterpret_cast<uint8_t *>(base) + offset.value, DEFAULT_BLOCK_SIZE);
    modelFactory.Run({ encoding.instrValue }, 1);
    modelFactory.GetArchiRegisters(RecRegType::VREG, vRegLists);
}

#define REGISTER_VEC_VLDU(INTRI, TYPE, TYPE1)                                                               \
    void INTRI(TYPE &dst, vector_align &alignData, vector_address& offset, TYPE1 *base, uint32_t inc)                 \
    {                                                                                                        \
        ASCENDC_LOG(ASCENDC_LOG_DEBUG, "%s(vector_align& alignData, %s dst, (%s*&)base);", __func__, #TYPE, #TYPE1); \
        VlduCompute<TYPE, TYPE1>(#TYPE1, dst, alignData, offset, base, inc);                                  \
    }

REGISTER_VEC_VLDU(vldu, vector_u8, uint8_t);
REGISTER_VEC_VLDU(vldu, vector_s8, int8_t);
REGISTER_VEC_VLDU(vldu, vector_f16, half);
REGISTER_VEC_VLDU(vldu, vector_u16, uint16_t);
REGISTER_VEC_VLDU(vldu, vector_s16, int16_t);
REGISTER_VEC_VLDU(vldu, vector_bf16, bfloat16_t);
REGISTER_VEC_VLDU(vldu, vector_f32, float);
REGISTER_VEC_VLDU(vldu, vector_s32, int32_t);
REGISTER_VEC_VLDU(vldu, vector_u32, uint32_t);
REGISTER_VEC_VLDU(vldu, vector_s64, int64_t);
REGISTER_VEC_VLDU(vldu, vector_u64, uint64_t);

template <typename T, typename T1, typename T2>
void VstuCompute(vector_align &alignData, vector_address &offset, T src, T1 *base, T2 post)
{
    (void)(post);
    ModelFactory &modelFactory = ModelFactory::Instance();
    uint32_t currentDtypeSize = sizeof(T1);
    uint32_t sOffset = AscendC::GetVecLen();

    uint32_t dstAddr = static_cast<uint32_t>(reinterpret_cast<uint8_t *>(base) -
                                             ConstDefiner::Instance().hardwareCpuBufferMap.at(Hardware::UB));

    uint8_t snIndex = RANDOM_SREG_ID0;  // ID72
    uint8_t smIndex = RANDOM_SREG_ID1;  // ID76

    encoding::VecVstusEncoding encoding(0, snIndex, smIndex, 0);

    ArchiRegPairList vRegLists = { { 0, reinterpret_cast<uint8_t *>(src.data()) } };

    ArchiRegPairList sRegLists = {
        { RANDOM_SREG_ID0, reinterpret_cast<uint8_t *>(&dstAddr) },
        { RANDOM_SREG_ID1, reinterpret_cast<uint8_t *>(&sOffset) },
    };

    ArchiRegPairList uRegLists = {
        { 0, reinterpret_cast<uint8_t *>(alignData.data()) },
    };

    std::vector<uint8_t> &fstreg = modelFactory.GetFstreg();

    ArchiRegPairList fstRegLists = {
        { 0, reinterpret_cast<uint8_t *>(fstreg.data()) },
    };

    uint8_t fst = *(reinterpret_cast<uint8_t *>(fstreg.data()));
    uint32_t validUregSize = (fst >> 1) % ONE_BLK_SIZE;

    modelFactory.SetArchiRegisters(RecRegType::VREG, vRegLists);
    modelFactory.SetArchiRegisters(RecRegType::SREG, sRegLists);
    modelFactory.SetArchiRegisters(RecRegType::USTREG, uRegLists);
    modelFactory.SetArchiRegisters(RecRegType::FSTREG, fstRegLists);
    modelFactory.SetInput(dstAddr - validUregSize, PVMemScope::UB,
                          reinterpret_cast<uint8_t *>(base - validUregSize / currentDtypeSize + offset.value), validUregSize);
    modelFactory.SetInput(dstAddr, PVMemScope::UB, reinterpret_cast<uint8_t *>(base) + offset.value, sOffset);
    modelFactory.Run({ encoding.instrValue }, 1);
    modelFactory.GetOutput(dstAddr - validUregSize, PVMemScope::UB,
                           reinterpret_cast<uint8_t *>(base - validUregSize / currentDtypeSize + offset.value), validUregSize);

    modelFactory.GetArchiRegisters(RecRegType::FSTREG, fstRegLists);
    modelFactory.GetOutput(dstAddr, PVMemScope::UB, reinterpret_cast<uint8_t *>(base) + offset.value, sOffset);

    modelFactory.GetArchiRegisters(RecRegType::USTREG, uRegLists);
}

#define REGISTER_VEC_VSTU(INTRI, TYPE1, TYPE2)                                                                    \
    void INTRI(vector_align &alignData, vector_address& offset, TYPE1 src, TYPE2 *base, int32_t post)             \
    {                                                                                                             \
        ASCENDC_LOG(ASCENDC_LOG_DEBUG,                                                                            \
                    "%s(vector_align& alignData, uint32_t offset, (%s)src, (%s*&)base, Literal post);", __func__, \
                    #TYPE1, #TYPE2);                                                                              \
        VstuCompute<TYPE1, TYPE2>(alignData, offset, src, base, post);                                            \
    }

REGISTER_VEC_VSTU(vstu, vector_u8, uint8_t);
REGISTER_VEC_VSTU(vstu, vector_s8, int8_t);
REGISTER_VEC_VSTU(vstu, vector_f16, half);
REGISTER_VEC_VSTU(vstu, vector_u16, uint16_t);
REGISTER_VEC_VSTU(vstu, vector_s16, int16_t);
REGISTER_VEC_VSTU(vstu, vector_bf16, bfloat16_t);
REGISTER_VEC_VSTU(vstu, vector_f32, float);
REGISTER_VEC_VSTU(vstu, vector_s32, int32_t);
REGISTER_VEC_VSTU(vstu, vector_u32, uint32_t);
REGISTER_VEC_VSTU(vstu, vector_s64, int64_t);
REGISTER_VEC_VSTU(vstu, vector_u64, uint64_t);

template <typename T>
void VstaCompute(vector_align alignData, T *base, vector_address offset, int32_t post)
{
    ModelFactory &modelFactory = ModelFactory::Instance();
    uint32_t currentDtypeSize = sizeof(T);
    uint32_t sOffset = AscendC::GetVecLen();

    uint32_t dstAddr = static_cast<uint32_t>(reinterpret_cast<uint8_t *>(base) -
                                             ConstDefiner::Instance().hardwareCpuBufferMap.at(Hardware::UB));
    uint8_t snIndex = RANDOM_SREG_ID0;  // ID72
    uint8_t smIndex = RANDOM_SREG_ID1;  // ID76

    uint8_t tagP = 0b0;
    if (post == POST_UPDATE) {
        tagP = 0b1;
    }
    encoding::VecVstasEncoding encoding(snIndex, smIndex, 0, tagP);

    ArchiRegPairList sRegLists = {
        { RANDOM_SREG_ID0, reinterpret_cast<uint8_t *>(&dstAddr) },
        { RANDOM_SREG_ID1, reinterpret_cast<uint8_t *>(&sOffset) },
    };

    ArchiRegPairList uRegLists = {
        { 0, reinterpret_cast<uint8_t *>(alignData.data()) },
    };

    std::vector<uint8_t> &fstreg = modelFactory.GetFstreg();

    ArchiRegPairList fstRegLists = {
        { 0, reinterpret_cast<uint8_t *>(fstreg.data()) },
    };

    uint8_t fst = *(reinterpret_cast<uint8_t *>(fstreg.data()));
    uint32_t validUregSize = (fst >> 1) % ONE_BLK_SIZE;
    modelFactory.SetArchiRegisters(RecRegType::SREG, sRegLists);
    modelFactory.SetArchiRegisters(RecRegType::USTREG, uRegLists);
    modelFactory.SetArchiRegisters(RecRegType::FSTREG, fstRegLists);
    modelFactory.Run({ encoding.instrValue }, 1);

    modelFactory.GetOutput(dstAddr - validUregSize, PVMemScope::UB,
                           reinterpret_cast<uint8_t *>(base - validUregSize / currentDtypeSize + offset.value), validUregSize);

    modelFactory.GetArchiRegisters(RecRegType::FSTREG, fstRegLists);
    fst = *(reinterpret_cast<uint8_t *>(fstreg.data()));
}

#define REGISTER_VEC_VSTA(INTRI, TYPE)                                                                  \
    void INTRI(vector_align alignData, TYPE *base, vector_address offset)                               \
    {                                                                                                   \
        VstaCompute<TYPE>(alignData, base, offset, 1);                                                  \
    }

REGISTER_VEC_VSTA(vsta, int8_t);
REGISTER_VEC_VSTA(vsta, uint8_t);
REGISTER_VEC_VSTA(vsta, half);
REGISTER_VEC_VSTA(vsta, int16_t);
REGISTER_VEC_VSTA(vsta, uint16_t);
REGISTER_VEC_VSTA(vsta, bfloat16_t);
REGISTER_VEC_VSTA(vsta, float);
REGISTER_VEC_VSTA(vsta, uint32_t);
REGISTER_VEC_VSTA(vsta, int32_t);
REGISTER_VEC_VSTA(vsta, int64_t);
REGISTER_VEC_VSTA(vsta, uint64_t);
#endif

template <typename T, typename T1, typename T2>
void VstusCompute(vector_align &alignData, uint32_t offset, T &src, T1 *&base, T2 post)
{
    ModelFactory &modelFactory = ModelFactory::Instance();
    uint32_t currentDtypeSize = sizeof(T1);
    uint32_t sOffset = offset * currentDtypeSize;

    uint32_t dstAddr = static_cast<uint32_t>(
        reinterpret_cast<uint8_t *>(base) - ConstDefiner::Instance().hardwareCpuBufferMap.at(Hardware::UB));
    uint32_t dstAddrTail = dstAddr + sOffset;

    uint8_t snIndex = RANDOM_SREG_ID0;  // ID72
    uint8_t smIndex = RANDOM_SREG_ID1;  // ID76

    encoding::VecVstusEncoding encoding(0, snIndex, smIndex, 0);

    ArchiRegPairList vRegLists = {{0, reinterpret_cast<uint8_t *>(src.data())}};

#if defined (__NPU_ARCH__) && ((__NPU_ARCH__ == 3003) || (__NPU_ARCH__ == 3103) || (__NPU_ARCH__ == 3113))
    uint64_t dstAddrVal = static_cast<uint64_t>(dstAddr);
    uint64_t sOffsetVal = static_cast<uint64_t>(sOffset);
#endif
    ArchiRegPairList sRegLists = {
#if defined (__NPU_ARCH__) && ((__NPU_ARCH__ == 3003) || (__NPU_ARCH__ == 3103) || (__NPU_ARCH__ == 3113))
        {RANDOM_SREG_ID0, reinterpret_cast<uint8_t *>(&dstAddrVal) },
        {RANDOM_SREG_ID1, reinterpret_cast<uint8_t *>(&sOffsetVal) },
#else
        {RANDOM_SREG_ID0, reinterpret_cast<uint8_t *>(&dstAddr)},
        {RANDOM_SREG_ID1, reinterpret_cast<uint8_t *>(&sOffset)},
#endif
    };
    ArchiRegPairList uRegLists = {
        {0, reinterpret_cast<uint8_t *>(alignData.data())},
    };

    std::vector<uint8_t> &fstreg = modelFactory.GetFstreg();

#if defined (__NPU_ARCH__) && ((__NPU_ARCH__ == 3003) || (__NPU_ARCH__ == 3103) || (__NPU_ARCH__ == 3113))
    uint64_t fstRegVal = static_cast<uint64_t>(reinterpret_cast<uintptr_t>(fstreg.data()));
#endif
    ArchiRegPairList fstRegLists = {
#if defined (__NPU_ARCH__) && ((__NPU_ARCH__ == 3003) || (__NPU_ARCH__ == 3103) || (__NPU_ARCH__ == 3113))
        {0, reinterpret_cast<uint8_t *>(&fstRegVal)},
#else
        {0, reinterpret_cast<uint8_t *>(fstreg.data())},
#endif
    };

    uint8_t fst = *(reinterpret_cast<uint8_t *>(fstreg.data()));
    uint32_t validUregSize = (fst >> 1) % ONE_BLK_SIZE;

    modelFactory.SetArchiRegisters(RecRegType::VREG, vRegLists);
    modelFactory.SetArchiRegisters(RecRegType::SREG, sRegLists);
    modelFactory.SetArchiRegisters(RecRegType::USTREG, uRegLists);
    modelFactory.SetArchiRegisters(RecRegType::FSTREG, fstRegLists);
    modelFactory.SetInput(dstAddr - validUregSize,
        PVMemScope::UB,
        reinterpret_cast<uint8_t *>(base - validUregSize / currentDtypeSize),
        validUregSize);
    modelFactory.SetInput(dstAddr, PVMemScope::UB, reinterpret_cast<uint8_t *>(base), sOffset);
    modelFactory.Run({encoding.instrValue}, 1);
    modelFactory.GetOutput(dstAddr - validUregSize,
        PVMemScope::UB,
        reinterpret_cast<uint8_t *>(base - validUregSize / currentDtypeSize),
        validUregSize);

    modelFactory.GetArchiRegisters(RecRegType::FSTREG, fstRegLists);
    modelFactory.GetOutput(dstAddr, PVMemScope::UB, reinterpret_cast<uint8_t *>(base), sOffset);

    modelFactory.GetArchiRegisters(RecRegType::USTREG, uRegLists);
    if constexpr (std::is_same_v<T, Literal>) {
        if (post == POST_UPDATE) {
            base += offset;
        }
    } else {
        if (static_cast<int32_t>(post) == static_cast<int32_t>(Post::POST_UPDATE_VALUE)) {
            base += offset;
        }
    }
}

#define REGISTER_VEC_VSTUS(INTRI, TYPE1, TYPE2)                                                 \
    void INTRI(vector_align &alignData, uint32_t offset, TYPE1 src, TYPE2 *&base, Literal post) \
    {                                                                                           \
        VstusCompute<TYPE1, TYPE2>(alignData, offset, src, base, post);                         \
    }                                                                                           \
    void INTRI(vector_align &alignData, uint32_t offset, TYPE1 src, TYPE2 *&base, int32_t post) \
    {                                                                                           \
        VstusCompute<TYPE1, TYPE2>(alignData, offset, src, base, post);                         \
    }

REGISTER_VEC_VSTUS(vstus, vector_u8, uint8_t);
REGISTER_VEC_VSTUS(vstus, vector_s8, int8_t);
REGISTER_VEC_VSTUS(vstus, vector_f16, half);
REGISTER_VEC_VSTUS(vstus, vector_u16, uint16_t);
REGISTER_VEC_VSTUS(vstus, vector_s16, int16_t);
REGISTER_VEC_VSTUS(vstus, vector_bf16, bfloat16_t);
REGISTER_VEC_VSTUS(vstus, vector_f32, float);
REGISTER_VEC_VSTUS(vstus, vector_s32, int32_t);
REGISTER_VEC_VSTUS(vstus, vector_u32, uint32_t);
REGISTER_VEC_VSTUS(vstus, vector_s64, int64_t);
REGISTER_VEC_VSTUS(vstus, vector_u64, uint64_t);

template <typename T>
void VstasCompute(vector_align alignData, T *&base, int32_t offset, Literal post)
{
    ModelFactory &modelFactory = ModelFactory::Instance();
    uint32_t currentDtypeSize = sizeof(T);
    uint32_t sOffset = offset * currentDtypeSize;

    uint32_t dstAddr = static_cast<uint32_t>(
        reinterpret_cast<uint8_t *>(base) - ConstDefiner::Instance().hardwareCpuBufferMap.at(Hardware::UB));
    uint8_t snIndex = RANDOM_SREG_ID0;  // ID72
    uint8_t smIndex = RANDOM_SREG_ID1;  // ID76

    uint8_t tagP = 0b0;
    if (post == POST_UPDATE) {
        tagP = 0b1;
    }
    encoding::VecVstasEncoding encoding(snIndex, smIndex, 0, tagP);

#if defined (__NPU_ARCH__) && ((__NPU_ARCH__ == 3003) || (__NPU_ARCH__ == 3103) || (__NPU_ARCH__ == 3113))
    uint64_t dstAddrVal = static_cast<uint64_t>(dstAddr);
    uint64_t sOffsetVal = static_cast<uint64_t>(sOffset);
#endif
    ArchiRegPairList sRegLists = {
#if defined (__NPU_ARCH__) && ((__NPU_ARCH__ == 3003) || (__NPU_ARCH__ == 3103) || (__NPU_ARCH__ == 3113))
        {RANDOM_SREG_ID0, reinterpret_cast<uint8_t *>(&dstAddrVal) },
        {RANDOM_SREG_ID1, reinterpret_cast<uint8_t *>(&sOffsetVal) },
#else
        {RANDOM_SREG_ID0, reinterpret_cast<uint8_t *>(&dstAddr)},
        {RANDOM_SREG_ID1, reinterpret_cast<uint8_t *>(&sOffset)},
#endif
    };

    ArchiRegPairList uRegLists = {
        {0, reinterpret_cast<uint8_t *>(alignData.data())},
    };

    std::vector<uint8_t> &fstreg = modelFactory.GetFstreg();

#if defined (__NPU_ARCH__) && ((__NPU_ARCH__ == 3003) || (__NPU_ARCH__ == 3103) || (__NPU_ARCH__ == 3113))
    uint64_t fstRegVal = static_cast<uint64_t>(reinterpret_cast<uintptr_t>(fstreg.data()));
#endif
    ArchiRegPairList fstRegLists = {
#if defined (__NPU_ARCH__) && ((__NPU_ARCH__ == 3003) || (__NPU_ARCH__ == 3103) || (__NPU_ARCH__ == 3113))
        {0, reinterpret_cast<uint8_t *>(&fstRegVal)},
#else
        {0, reinterpret_cast<uint8_t *>(fstreg.data())},
#endif
    };

    uint8_t fst = *(reinterpret_cast<uint8_t *>(fstreg.data()));
    uint32_t validUregSize = (fst >> 1) % ONE_BLK_SIZE;
    modelFactory.SetArchiRegisters(RecRegType::SREG, sRegLists);
    modelFactory.SetArchiRegisters(RecRegType::USTREG, uRegLists);
    modelFactory.SetArchiRegisters(RecRegType::FSTREG, fstRegLists);
    modelFactory.SetInput(dstAddr - validUregSize,
        PVMemScope::UB,
        reinterpret_cast<uint8_t *>(base - validUregSize / currentDtypeSize),
        validUregSize + ONE_BLK_SIZE);
    modelFactory.Run({encoding.instrValue}, 1);

    modelFactory.GetOutput(dstAddr - validUregSize,
        PVMemScope::UB,
        reinterpret_cast<uint8_t *>(base - validUregSize / currentDtypeSize),
        validUregSize + ONE_BLK_SIZE);

    modelFactory.GetArchiRegisters(RecRegType::FSTREG, fstRegLists);
    fst = *(reinterpret_cast<uint8_t *>(fstreg.data()));
    if (post == POST_UPDATE) {
        base += offset;
    }
}

#define REGISTER_VEC_VSTAS(INTRI, TYPE)                                           \
    void INTRI(vector_align alignData, TYPE *&base, int32_t offset, Literal post) \
    {                                                                             \
        VstasCompute<TYPE>(alignData, base, offset, post);                        \
    }                                                                             \
    void INTRI(vector_align alignData, TYPE *base, int32_t offset)                \
    {                                                                             \
        VstasCompute<TYPE>(alignData, base, offset, NORM);                        \
    }

REGISTER_VEC_VSTAS(vstas, int8_t);
REGISTER_VEC_VSTAS(vstas, uint8_t);
REGISTER_VEC_VSTAS(vstas, half);
REGISTER_VEC_VSTAS(vstas, int16_t);
REGISTER_VEC_VSTAS(vstas, uint16_t);
REGISTER_VEC_VSTAS(vstas, bfloat16_t);
REGISTER_VEC_VSTAS(vstas, float);
REGISTER_VEC_VSTAS(vstas, uint32_t);
REGISTER_VEC_VSTAS(vstas, int32_t);
REGISTER_VEC_VSTAS(vstas, uint64_t);
REGISTER_VEC_VSTAS(vstas, int64_t);

template <typename T, typename T1>
void VsturCompute(const std::string &dataType, vector_align &alignData, T &src, T1 *base, uint32_t post)
{
    (void)dataType;
    ModelFactory& modelFactory = ModelFactory::Instance();
    uint8_t snIndex = RANDOM_SREG_ID0;
    uint8_t udIndex = 0;
    uint8_t vdIndex = 0;
    uint8_t tagP = 0b0;
    if (post == POST_UPDATE) {
        tagP = 0b1;
    }
    uint64_t firstARVal = 0;
    modelFactory.GetSPRRegister("AR", &firstARVal);
    uint32_t dstAddr = static_cast<uint32_t>(reinterpret_cast<uint8_t*>(base) -
        ConstDefiner::Instance().hardwareCpuBufferMap.at(Hardware::UB));
    encoding::VecVsturEncoding encoding(vdIndex, snIndex, udIndex, tagP);

    ArchiRegPairList uRegLists = {
        { udIndex, reinterpret_cast<uint8_t*>(alignData.data()) },
    };
    ArchiRegPairList vRegLists = { { vdIndex, reinterpret_cast<uint8_t*>(src.data()) } };
    ArchiRegPairList sRegLists = {
        { RANDOM_SREG_ID0, reinterpret_cast<uint8_t*>(&dstAddr) },
    };

    std::vector<uint8_t>& fstreg = modelFactory.GetFstreg();
#if defined (__NPU_ARCH__) && ((__NPU_ARCH__ == 3003) || (__NPU_ARCH__ == 3103) || (__NPU_ARCH__ == 3113))
    uint64_t fstRegVal = static_cast<uint64_t>(reinterpret_cast<uintptr_t>(fstreg.data()));
#endif
    ArchiRegPairList fstRegLists = {
#if defined (__NPU_ARCH__) && ((__NPU_ARCH__ == 3003) || (__NPU_ARCH__ == 3103) || (__NPU_ARCH__ == 3113))
        {0, reinterpret_cast<uint8_t *>(&fstRegVal)},
#else
        {0, reinterpret_cast<uint8_t *>(fstreg.data())},
#endif
    };

    modelFactory.SetArchiRegisters(RecRegType::VREG, vRegLists);
    modelFactory.SetArchiRegisters(RecRegType::SREG, sRegLists);
    modelFactory.SetArchiRegisters(RecRegType::USTREG, uRegLists);
    modelFactory.SetArchiRegisters(RecRegType::FSTREG, fstRegLists);
    modelFactory.Run({ encoding.instrValue }, 1);

    uint64_t secondARVal = 0;
    modelFactory.GetSPRRegister("AR", &secondARVal);
    modelFactory.GetArchiRegisters(RecRegType::USTREG, uRegLists);
    modelFactory.GetArchiRegisters(RecRegType::FSTREG, fstRegLists);
    modelFactory.GetOutput(dstAddr, PVMemScope::UB, reinterpret_cast<uint8_t*>(base), secondARVal);
}

#define REGISTER_VEC_VSTUR(INTRI, TYPE1, TYPE2)                                                                     \
    void INTRI(vector_align &alignData, TYPE1 src, TYPE2 *base, Literal post)                                       \
    {                                                                                                               \
        ASCENDC_LOG(ASCENDC_LOG_DEBUG, "%s(vector_align& alignData, (%s)src, (%s*&)base, Literal post);", __func__, \
                    #TYPE1, #TYPE2);                                                                                \
        VsturCompute<TYPE1, TYPE2>(#TYPE1, alignData, src, base, post);                                             \
    }                                                                                                               \
    void INTRI(vector_align &alignData, TYPE1 src, TYPE2 *base, uint32_t post)                                      \
    {                                                                                                               \
        ASCENDC_LOG(ASCENDC_LOG_DEBUG, "%s(vector_align& alignData, (%s)src, (%s*&)base, Literal post);", __func__, \
                    #TYPE1, #TYPE2);                                                                                \
        VsturCompute<TYPE1, TYPE2>(#TYPE1, alignData, src, base, post);                                             \
    }

REGISTER_VEC_VSTUR(vstur, vector_s8, int8_t);
REGISTER_VEC_VSTUR(vstur, vector_u8, uint8_t);
REGISTER_VEC_VSTUR(vstur, vector_f16, half);
REGISTER_VEC_VSTUR(vstur, vector_u16, uint16_t);
REGISTER_VEC_VSTUR(vstur, vector_s16, int16_t);
REGISTER_VEC_VSTUR(vstur, vector_bf16, bfloat16_t);
REGISTER_VEC_VSTUR(vstur, vector_f32, float);
REGISTER_VEC_VSTUR(vstur, vector_u32, uint32_t);
REGISTER_VEC_VSTUR(vstur, vector_s32, int32_t);

template <typename T>
void VstarCompute(const std::string& dataType, vector_align alignData, T* base)
{
    (void)dataType;
    ModelFactory& modelFactory = ModelFactory::Instance();
    uint32_t dstAddr = static_cast<uint32_t>(reinterpret_cast<uint8_t*>(base) -
        ConstDefiner::Instance().hardwareCpuBufferMap.at(Hardware::UB));
    uint8_t snIndex = RANDOM_SREG_ID0;
    uint8_t udIndex = 0;

    encoding::VecVstarEncoding encoding(snIndex, udIndex);
    ArchiRegPairList sRegLists = {
        { RANDOM_SREG_ID0, reinterpret_cast<uint8_t*>(&dstAddr) },
    };
    ArchiRegPairList uRegLists = {
        { udIndex, reinterpret_cast<uint8_t*>(alignData.data()) },
    };
    std::vector<uint8_t>& fstreg = modelFactory.GetFstreg();
    ArchiRegPairList fstRegLists = {
        { 0, reinterpret_cast<uint8_t*>(fstreg.data()) },
    };
    modelFactory.SetArchiRegisters(RecRegType::SREG, sRegLists);
    modelFactory.SetArchiRegisters(RecRegType::USTREG, uRegLists);
    modelFactory.SetArchiRegisters(RecRegType::FSTREG, fstRegLists);
    modelFactory.Run({ encoding.instrValue }, 1);

    uint64_t secondARVal = 0;
    modelFactory.GetSPRRegister("AR", &secondARVal);
    modelFactory.GetOutput(dstAddr, PVMemScope::UB, reinterpret_cast<uint8_t*>(base), secondARVal);
    modelFactory.GetArchiRegisters(RecRegType::FSTREG, fstRegLists);
}

#define REGISTER_VEC_VSTAR(INTRI, TYPE)                                           \
    void INTRI(vector_align alignData, TYPE* base)                                \
    {                                                                             \
        ASCENDC_LOG(ASCENDC_LOG_DEBUG, "%s(vector_align alignData, (%s*&)base);", \
            __func__, #TYPE);                                                     \
        VstarCompute<TYPE>(#TYPE, alignData, base);                               \
    }

REGISTER_VEC_VSTAR(vstar, int8_t);
REGISTER_VEC_VSTAR(vstar, uint8_t);
REGISTER_VEC_VSTAR(vstar, half);
REGISTER_VEC_VSTAR(vstar, uint16_t);
REGISTER_VEC_VSTAR(vstar, int16_t);
REGISTER_VEC_VSTAR(vstar, float);
REGISTER_VEC_VSTAR(vstar, uint32_t);
REGISTER_VEC_VSTAR(vstar, int32_t);
REGISTER_VEC_VSTAR(vstar, int64_t);
REGISTER_VEC_VSTAR(vstar, bfloat16_t);

template <typename T>
void VldasCompute(const std::string& dataType, vector_align& alignData, T* base)
{
    (void)dataType;
    ModelFactory& modelFactory = ModelFactory::Instance();
    uint32_t srcAddr = static_cast<uint32_t>(reinterpret_cast<uint8_t*>(base) -
        ConstDefiner::Instance().hardwareCpuBufferMap.at(Hardware::UB));
    uint8_t snIndex = RANDOM_SREG_ID0;
    uint8_t udIndex = 0;

    encoding::VecVldasEncoding encoding(snIndex, udIndex);
#if defined (__NPU_ARCH__) && ((__NPU_ARCH__ == 3003) || (__NPU_ARCH__ == 3103) || (__NPU_ARCH__ == 3113))
    uint64_t scalarVal = static_cast<uint64_t>(srcAddr);
#endif
    ArchiRegPairList sRegLists = {
#if defined (__NPU_ARCH__) && ((__NPU_ARCH__ == 3003) || (__NPU_ARCH__ == 3103) || (__NPU_ARCH__ == 3113))
        {snIndex, reinterpret_cast<uint8_t *>(&scalarVal)},
#else
        {snIndex, reinterpret_cast<uint8_t*>(&srcAddr)},
#endif
    };
    ArchiRegPairList uRegLists = {
        { udIndex, reinterpret_cast<uint8_t*>(alignData.data()) },
    };

    modelFactory.SetArchiRegisters(RecRegType::SREG, sRegLists);
    modelFactory.SetArchiRegisters(RecRegType::ULDREG, uRegLists);
    modelFactory.SetInput(srcAddr, PVMemScope::UB, reinterpret_cast<uint8_t*>(base), ONE_BLK_SIZE);
    modelFactory.Run({ encoding.instrValue }, 1);
    modelFactory.GetArchiRegisters(RecRegType::ULDREG, uRegLists);
}

#define REGISTER_VEC_VLDAS(INTRI, TYPE)                                            \
    void INTRI(vector_align& alignData, TYPE* base)                                \
    {                                                                              \
        ASCENDC_LOG(ASCENDC_LOG_DEBUG, "%s(vector_align& alignData, (%s*&)base);", \
            __func__, #TYPE);                                                      \
        VldasCompute<TYPE>(#TYPE, alignData, base);                                \
    }

REGISTER_VEC_VLDAS(vldas, int8_t);
REGISTER_VEC_VLDAS(vldas, uint8_t);
REGISTER_VEC_VLDAS(vldas, half);
REGISTER_VEC_VLDAS(vldas, int16_t);
REGISTER_VEC_VLDAS(vldas, uint16_t);
REGISTER_VEC_VLDAS(vldas, float);
REGISTER_VEC_VLDAS(vldas, uint32_t);
REGISTER_VEC_VLDAS(vldas, int32_t);
REGISTER_VEC_VLDAS(vldas, uint64_t);
REGISTER_VEC_VLDAS(vldas, int64_t);
REGISTER_VEC_VLDAS(vldas, bfloat16_t);

template <typename T, typename T1, typename T2>
void VldusCompute(const std::string& dataType, T& dst, vector_align& alignData,
                  T1*& base, uint32_t offset, T2 post)
{
    ModelFactory& modelFactory = ModelFactory::Instance();
    std::string dtype = dataType.substr(0);
    uint32_t sOffset = offset * sizeof(T1);

    uint32_t srcAddr = static_cast<uint32_t>(reinterpret_cast<uint8_t*>(base) -
        ConstDefiner::Instance().hardwareCpuBufferMap.at(Hardware::UB));
    uint8_t snIndex = RANDOM_SREG_ID0;
    uint8_t stIndex = RANDOM_SREG_ID1;
    uint8_t udIndex = 0;
    uint8_t vdIndex = 0;

    encoding::VecVldusEncoding encoding(vdIndex, snIndex, stIndex, udIndex);

#if defined (__NPU_ARCH__) && ((__NPU_ARCH__ == 3003) || (__NPU_ARCH__ == 3103) || (__NPU_ARCH__ == 3113))
    uint64_t srcAddrVal = static_cast<uint64_t>(srcAddr);
    uint64_t sOffsetVal = static_cast<uint64_t>(sOffset);
#endif
    ArchiRegPairList sRegLists = {
#if defined (__NPU_ARCH__) && ((__NPU_ARCH__ == 3003) || (__NPU_ARCH__ == 3103) || (__NPU_ARCH__ == 3113))
        {RANDOM_SREG_ID0, reinterpret_cast<uint8_t *>(&srcAddrVal) },
        {RANDOM_SREG_ID1, reinterpret_cast<uint8_t *>(&sOffsetVal) },
#else
        {RANDOM_SREG_ID0, reinterpret_cast<uint8_t *>(&srcAddr)},
        {RANDOM_SREG_ID1, reinterpret_cast<uint8_t *>(&sOffset)},
#endif
    };
    ArchiRegPairList uRegLists = {
        { udIndex, reinterpret_cast<uint8_t*>(alignData.data()) },
    };
    ArchiRegPairList vRegLists = {
        { vdIndex, reinterpret_cast<uint8_t*>(dst.data()) },
    };
    modelFactory.SetArchiRegisters(RecRegType::SREG, sRegLists);
    modelFactory.SetArchiRegisters(RecRegType::ULDREG, uRegLists);
    modelFactory.SetArchiRegisters(RecRegType::VREG, vRegLists);
    modelFactory.SetInput(srcAddr, PVMemScope::UB, reinterpret_cast<uint8_t*>(base),
                          DEFAULT_BLOCK_SIZE);
    modelFactory.Run({ encoding.instrValue }, 1);
    modelFactory.GetArchiRegisters(RecRegType::VREG, vRegLists);
    modelFactory.GetArchiRegisters(RecRegType::ULDREG, uRegLists);
    if constexpr (std::is_same_v<T, Literal>) {
        if (post == POST_UPDATE) {
            base += offset;
        }
    } else {
        if (static_cast<int32_t>(post) == static_cast<int32_t>(Post::POST_UPDATE_VALUE)) {
            base += offset;
        }
    }
}

#define REGISTER_VEC_VLDUS(INTRI, TYPE, TYPE1)                                                               \
    void INTRI(TYPE &dst, vector_align &alignData, TYPE1 *&base, uint32_t inc, Literal post)                 \
    {                                                                                                        \
        ASCENDC_LOG(ASCENDC_LOG_DEBUG, "%s(vector_align& alignData, %s dst, (%s*&)base);", __func__, #TYPE, #TYPE1); \
        VldusCompute<TYPE, TYPE1>(#TYPE1, dst, alignData, base, inc, post);                                  \
    }                                                                                                        \
    void INTRI(TYPE &dst, vector_align &alignData, TYPE1 *&base, uint32_t inc, int32_t post)                 \
    {                                                                                                        \
        ASCENDC_LOG(ASCENDC_LOG_DEBUG, "%s(vector_align& alignData, %s dst, (%s*&)base);", __func__, #TYPE, #TYPE1); \
        VldusCompute<TYPE, TYPE1>(#TYPE1, dst, alignData, base, inc, post);                                  \
    }                                                                                                        \
    void INTRI(TYPE &dst, vector_align &alignData, TYPE1 *base)                                              \
    {                                                                                                        \
        ASCENDC_LOG(ASCENDC_LOG_DEBUG, "%s(vector_align& alignData, %s dst, (%s*&)base);", __func__, #TYPE, #TYPE1); \
        VldusCompute<TYPE, TYPE1>(#TYPE1, dst, alignData, base, 0, 0);                                       \
    }

REGISTER_VEC_VLDUS(vldus, vector_u8, uint8_t);
REGISTER_VEC_VLDUS(vldus, vector_s8, int8_t);
REGISTER_VEC_VLDUS(vldus, vector_f16, half);
REGISTER_VEC_VLDUS(vldus, vector_u16, uint16_t);
REGISTER_VEC_VLDUS(vldus, vector_s16, int16_t);
REGISTER_VEC_VLDUS(vldus, vector_bf16, bfloat16_t);
REGISTER_VEC_VLDUS(vldus, vector_f32, float);
REGISTER_VEC_VLDUS(vldus, vector_s32, int32_t);
REGISTER_VEC_VLDUS(vldus, vector_u32, uint32_t);
REGISTER_VEC_VLDUS(vldus, vector_s64, int64_t);
REGISTER_VEC_VLDUS(vldus, vector_u64, uint64_t);

#if defined (__NPU_ARCH__) && (__NPU_ARCH__ != 3102)
template <typename T, typename T1, typename T2>
void Vgather2Compute(const std::string &dataType, T &dst, T1 *base, T2 offset, vector_bool mask)
{
    ModelFactory &modelFactory = ModelFactory::Instance();
    std::string dtype = dataType.substr(7);
    if constexpr (SupportType<T1, int8_t, uint8_t>()) {
        dtype = "b8";
    }

    uint32_t srcAddr = static_cast<uint32_t>(reinterpret_cast<uint8_t*>(base) -
        ConstDefiner::Instance().hardwareCpuBufferMap.at(Hardware::UB));
    uint8_t snIndex = RANDOM_SREG_ID0;
    uint8_t vnIndex = 0;
    uint8_t vdIndex = 1;
    uint8_t pgIndex = 0;
    std::vector<uint8_t> &pregBuffer = modelFactory.GetPreg(mask);
    encoding::VecVgather2Encoding encoding(dtype, pgIndex, vnIndex, snIndex, vdIndex);
    uint64_t totalLen = TOTAL_UB_SIZE - srcAddr;
    totalLen = (sizeof(T1) <= sizeof(uint16_t) && totalLen > 0xffff) ? 0xffff : totalLen;

#if defined (__NPU_ARCH__) && ((__NPU_ARCH__ == 3003) || (__NPU_ARCH__ == 3103) || (__NPU_ARCH__ == 3113))
    uint64_t scalarVal = static_cast<uint64_t>(srcAddr);
#endif
    ArchiRegPairList sRegLists = {
#if defined (__NPU_ARCH__) && ((__NPU_ARCH__ == 3003) || (__NPU_ARCH__ == 3103) || (__NPU_ARCH__ == 3113))
        {snIndex, reinterpret_cast<uint8_t *>(&scalarVal)},
#else
        {snIndex, reinterpret_cast<uint8_t*>(&srcAddr)},
#endif
    };
    ArchiRegPairList vRegLists = {
        { vnIndex, reinterpret_cast<uint8_t *>(offset.data()) },
        { vdIndex, reinterpret_cast<uint8_t *>(dst.data()) },
    };
    ArchiRegPairList pRegLists = {
        { pgIndex, reinterpret_cast<uint8_t *>(pregBuffer.data()) },
    };
    modelFactory.SetArchiRegisters(RecRegType::SREG, sRegLists);
    modelFactory.SetArchiRegisters(RecRegType::VREG, vRegLists);
    modelFactory.SetArchiRegisters(RecRegType::PREG, pRegLists);
    modelFactory.SetInput(srcAddr, PVMemScope::UB, reinterpret_cast<uint8_t *>(base), totalLen);
    modelFactory.Run({ encoding.instrValue }, 1);
    modelFactory.GetArchiRegisters(RecRegType::VREG, vRegLists);
}

#define REGISTER_VEC_VGATHER2(INTRI, TYPE, TYPE1, TYPE2)                                                              \
    void INTRI(TYPE &dst, __ubuf__ TYPE1 *base, TYPE2 offset, vector_bool mask)                                       \
    {                                                                                                                 \
        ASCENDC_LOG(ASCENDC_LOG_DEBUG, "%s(%s dst, %s *base, %s offset, vector_bool mask);", #INTRI, #TYPE,           \
                    #TYPE1, #TYPE2);                                                                                  \
        Vgather2Compute<TYPE, TYPE1, TYPE2>(#TYPE, dst, base, offset, mask);                                          \
    }

REGISTER_VEC_VGATHER2(vgather2, vector_s16, int8_t, vector_u16);
REGISTER_VEC_VGATHER2(vgather2, vector_u16, uint8_t, vector_u16);
REGISTER_VEC_VGATHER2(vgather2, vector_s16, int16_t, vector_u16);
REGISTER_VEC_VGATHER2(vgather2, vector_u16, uint16_t, vector_u16);
REGISTER_VEC_VGATHER2(vgather2, vector_s32, int32_t, vector_u32);
REGISTER_VEC_VGATHER2(vgather2, vector_u32, uint32_t, vector_u32);
REGISTER_VEC_VGATHER2(vgather2, vector_f16, half, vector_u16);
REGISTER_VEC_VGATHER2(vgather2, vector_f32, float, vector_u32);
REGISTER_VEC_VGATHER2(vgather2, vector_bf16, bfloat16_t, vector_u16);

#if defined (__NPU_ARCH__) && ((__NPU_ARCH__ == 3003) || (__NPU_ARCH__ == 3103) || (__NPU_ARCH__ == 3113))
template <typename T, typename T1, typename T2>
void VgatherbCompute(T &dst, T1 *base, T2 offset)
{
    ModelFactory &modelFactory = ModelFactory::Instance();

    uint32_t srcAddr = static_cast<uint32_t>(reinterpret_cast<uint8_t *>(base) -
                                             ConstDefiner::Instance().hardwareCpuBufferMap.at(Hardware::UB));

    uint64_t srcAddrNew =  static_cast<uint64_t>(srcAddr);
    uint8_t snIndex = RANDOM_SREG_ID0;
    uint8_t vnIndex = 0;
    uint8_t vdIndex = 1;
    uint8_t pgIndex = 0;

    encoding::VecVgatherbEncoding encoding(vnIndex, snIndex, vdIndex);
    uint64_t totalLen = TOTAL_UB_SIZE - srcAddr;
    totalLen = (sizeof(T1) <= sizeof(uint16_t) && totalLen > 0xffff) ? 0xffff : totalLen;

    ArchiRegPairList sRegLists = {
        { snIndex, reinterpret_cast<uint8_t *>(&srcAddrNew) },
    };
    ArchiRegPairList vRegLists = {
        { vnIndex, reinterpret_cast<uint8_t *>(offset.data()) },
        { vdIndex, reinterpret_cast<uint8_t *>(dst.data()) },
    };

    modelFactory.SetArchiRegisters(RecRegType::SREG, sRegLists);
    modelFactory.SetArchiRegisters(RecRegType::VREG, vRegLists);
    modelFactory.SetInput(srcAddr, PVMemScope::UB, reinterpret_cast<uint8_t *>(base), totalLen);
    modelFactory.Run({ encoding.instrValue }, 1);
    modelFactory.GetArchiRegisters(RecRegType::VREG, vRegLists);
}

template <typename T, typename T1, typename T2>
void VgatherbComputeWithMask(T &dst, T1 *base, T2 offset, vector_bool mask)
{
    ModelFactory &modelFactory = ModelFactory::Instance();

    uint32_t srcAddr = static_cast<uint32_t>(reinterpret_cast<uint8_t *>(base) -
                                             ConstDefiner::Instance().hardwareCpuBufferMap.at(Hardware::UB));

    uint64_t srcAddrNew =  static_cast<uint64_t>(srcAddr);
    uint8_t snIndex = RANDOM_SREG_ID0;
    uint8_t vnIndex = 0;
    uint8_t vdIndex = 1;
    uint8_t pgIndex = 0;
    std::vector<uint8_t> &pregBuffer = modelFactory.GetPreg(mask);
    encoding::VecVgatherbEncoding encoding(vnIndex, snIndex, vdIndex);
    uint64_t totalLen = TOTAL_UB_SIZE - srcAddr;
    totalLen = (sizeof(T1) <= sizeof(uint16_t) && totalLen > 0xffff) ? 0xffff : totalLen;

    ArchiRegPairList sRegLists = {
        { snIndex, reinterpret_cast<uint8_t *>(&srcAddrNew) },
    };
    ArchiRegPairList vRegLists = {
        { vnIndex, reinterpret_cast<uint8_t *>(offset.data()) },
        { vdIndex, reinterpret_cast<uint8_t *>(dst.data()) },
    };
    ArchiRegPairList pRegLists = {
        { pgIndex, reinterpret_cast<uint8_t *>(pregBuffer.data()) },
    };

    modelFactory.SetArchiRegisters(RecRegType::SREG, sRegLists);
    modelFactory.SetArchiRegisters(RecRegType::VREG, vRegLists);
    modelFactory.SetArchiRegisters(RecRegType::PREG, pRegLists);
    modelFactory.SetInput(srcAddr, PVMemScope::UB, reinterpret_cast<uint8_t *>(base), totalLen);
    modelFactory.Run({ encoding.instrValue }, 1);
    modelFactory.GetArchiRegisters(RecRegType::VREG, vRegLists);
}

#define REGISTER_VEC_VGATHERB(INTRI, TYPE, TYPE1, TYPE2)                                                              \
    void INTRI(TYPE &dst, __ubuf__ TYPE1 *base, TYPE2 offset)                                                         \
    {                                                                                                                 \
        ASCENDC_LOG(ASCENDC_LOG_DEBUG, "%s(%s dst, %s *base, %s offset);", __func__, #INTRI, #TYPE,                   \
                    #TYPE1, #TYPE2);                                                                                  \
        VgatherbCompute<TYPE, TYPE1, TYPE2>(dst, base, offset);                                                       \
    }                                                                                                                 \
    void INTRI(TYPE &dst, __ubuf__ TYPE1 *base, TYPE2 offset, vector_bool mask)                                       \
    {                                                                                                                 \
        ASCENDC_LOG(ASCENDC_LOG_DEBUG, "%s(%s dst, %s *base, %s offset, vector_bool mask);", __func__, #INTRI, #TYPE, \
                    #TYPE1, #TYPE2);                                                                                  \
        VgatherbComputeWithMask<TYPE, TYPE1, TYPE2>(dst, base, offset, mask);                                                 \
    }

REGISTER_VEC_VGATHERB(vgatherb, vector_s8, int8_t, vector_u32);
REGISTER_VEC_VGATHERB(vgatherb, vector_u8, uint8_t, vector_u32);
REGISTER_VEC_VGATHERB(vgatherb, vector_s16, int16_t, vector_u32);
REGISTER_VEC_VGATHERB(vgatherb, vector_u16, uint16_t, vector_u32);
REGISTER_VEC_VGATHERB(vgatherb, vector_s32, int32_t, vector_u32);
REGISTER_VEC_VGATHERB(vgatherb, vector_u32, uint32_t, vector_u32);
REGISTER_VEC_VGATHERB(vgatherb, vector_f16, half, vector_u32);
REGISTER_VEC_VGATHERB(vgatherb, vector_f32, float, vector_u32);
REGISTER_VEC_VGATHERB(vgatherb, vector_bf16, bfloat16_t, vector_u32);
REGISTER_VEC_VGATHERB(vgatherb, vector_u64, uint64_t, vector_u32);
REGISTER_VEC_VGATHERB(vgatherb, vector_s64, int64_t, vector_u32);
#else
#if defined (__NPU_ARCH__) && ((__NPU_ARCH__ == 3101) || (__NPU_ARCH__ == 5102))
template <typename T, typename T1, typename T2>
void VgatherbCompute(T &dst, T1 *base, T2 offset, vector_bool mask)
{
    ModelFactory &modelFactory = ModelFactory::Instance();

    uint32_t srcAddr = static_cast<uint32_t>(reinterpret_cast<uint8_t *>(base) -
                                             ConstDefiner::Instance().hardwareCpuBufferMap.at(Hardware::UB));
    uint8_t snIndex = RANDOM_SREG_ID0;
    uint8_t vnIndex = 0;
    uint8_t vdIndex = 1;
    uint8_t pgIndex = 0;
    std::vector<uint8_t> &pregBuffer = modelFactory.GetPreg(mask);

    encoding::VecVgatherbEncoding encoding(pgIndex, vnIndex, snIndex, vdIndex);

    ArchiRegPairList sRegLists = {
        { snIndex, reinterpret_cast<uint8_t *>(&srcAddr) },
    };
    ArchiRegPairList vRegLists = {
        { vnIndex, reinterpret_cast<uint8_t *>(offset.data()) },
        { vdIndex, reinterpret_cast<uint8_t *>(dst.data()) },
    };
    ArchiRegPairList pRegLists = {
        { pgIndex, reinterpret_cast<uint8_t *>(pregBuffer.data()) },
    };
    modelFactory.SetArchiRegisters(RecRegType::SREG, sRegLists);
    modelFactory.SetArchiRegisters(RecRegType::VREG, vRegLists);
    modelFactory.SetArchiRegisters(RecRegType::PREG, pRegLists);
    modelFactory.SetInput(srcAddr, PVMemScope::UB, reinterpret_cast<uint8_t *>(base), TOTAL_UB_SIZE);
    modelFactory.Run({ encoding.instrValue }, 1);
    modelFactory.GetArchiRegisters(RecRegType::VREG, vRegLists);
}

#define REGISTER_VEC_VGATHERB_WITH_MASK(INTRI, TYPE, TYPE1, TYPE2)                                                    \
    void INTRI(TYPE &dst, __ubuf__ TYPE1 *base, TYPE2 offset, vector_bool mask)                                       \
    {                                                                                                                 \
        ASCENDC_LOG(ASCENDC_LOG_DEBUG, "%s(%s dst, %s *base, %s offset, vector_bool mask);", #INTRI, #TYPE,           \
                    #TYPE1, #TYPE2);                                                                                  \
        VgatherbCompute<TYPE, TYPE1, TYPE2>(dst, base, offset, mask);                                                 \
    }

REGISTER_VEC_VGATHERB_WITH_MASK(vgatherb, vector_s8, int8_t, vector_u32);
REGISTER_VEC_VGATHERB_WITH_MASK(vgatherb, vector_u8, uint8_t, vector_u32);
REGISTER_VEC_VGATHERB_WITH_MASK(vgatherb, vector_s16, int16_t, vector_u32);
REGISTER_VEC_VGATHERB_WITH_MASK(vgatherb, vector_u16, uint16_t, vector_u32);
REGISTER_VEC_VGATHERB_WITH_MASK(vgatherb, vector_s32, int32_t, vector_u32);
REGISTER_VEC_VGATHERB_WITH_MASK(vgatherb, vector_u32, uint32_t, vector_u32);
REGISTER_VEC_VGATHERB_WITH_MASK(vgatherb, vector_f16, half, vector_u32);
REGISTER_VEC_VGATHERB_WITH_MASK(vgatherb, vector_f32, float, vector_u32);
REGISTER_VEC_VGATHERB_WITH_MASK(vgatherb, vector_bf16, bfloat16_t, vector_u32);
REGISTER_VEC_VGATHERB_WITH_MASK(vgatherb, vector_u64, uint64_t, vector_u32);
REGISTER_VEC_VGATHERB_WITH_MASK(vgatherb, vector_s64, int64_t, vector_u32);

#else
template <typename T, typename T1, typename T2>
void VgatherbCompute(const std::string &dataType, T &dst, T1 *base, T2 offset)
{
    ModelFactory &modelFactory = ModelFactory::Instance();
    std::string dtype = dataType.substr(7);
 
    uint32_t srcAddr = static_cast<uint32_t>(reinterpret_cast<uint8_t*>(base) -
        ConstDefiner::Instance().hardwareCpuBufferMap.at(Hardware::UB));
    uint8_t snIndex = RANDOM_SREG_ID0;
    uint8_t vnIndex = 0;
    uint8_t vdIndex = 1;
    encoding::VecVgatherBEncoding encoding(vnIndex, snIndex, vdIndex);
    uint64_t totalLen = TOTAL_UB_SIZE - srcAddr;
    totalLen = (sizeof(T1) <= sizeof(uint16_t) && totalLen > 0xffff) ? 0xffff : totalLen;
 
    ArchiRegPairList sRegLists = {
        { snIndex, reinterpret_cast<uint8_t *>(&srcAddr) },
    };
    ArchiRegPairList vRegLists = {
        { vnIndex, reinterpret_cast<uint8_t *>(offset.data()) },
        { vdIndex, reinterpret_cast<uint8_t *>(dst.data()) },
    };
    modelFactory.SetArchiRegisters(RecRegType::SREG, sRegLists);
    modelFactory.SetArchiRegisters(RecRegType::VREG, vRegLists);
    modelFactory.SetInput(srcAddr, PVMemScope::UB, reinterpret_cast<uint8_t *>(base), totalLen);
    modelFactory.Run({ encoding.instrValue }, 1);
    modelFactory.GetArchiRegisters(RecRegType::VREG, vRegLists);
}
 
#define REGISTER_VEC_VGATHERB(INTRI, TYPE, TYPE1, TYPE2)                                                              \
    void INTRI(TYPE &dst, __ubuf__ TYPE1 *base, TYPE2 offset)                                                         \
    {                                                                                                                 \
        ASCENDC_LOG(ASCENDC_LOG_DEBUG, "%s(%s dst, %s *base, %s offset);", #INTRI, #TYPE,                             \
                    #TYPE1, #TYPE2);                                                                                  \
        VgatherbCompute<TYPE, TYPE1, TYPE2>(#TYPE, dst, base, offset);                                                \
    }
 
REGISTER_VEC_VGATHERB(vgatherb, vector_s8, int8_t, vector_u32);
REGISTER_VEC_VGATHERB(vgatherb, vector_u8, uint8_t, vector_u32);
REGISTER_VEC_VGATHERB(vgatherb, vector_s16, int16_t, vector_u32);
REGISTER_VEC_VGATHERB(vgatherb, vector_u16, uint16_t, vector_u32);
REGISTER_VEC_VGATHERB(vgatherb, vector_s32, int32_t, vector_u32);
REGISTER_VEC_VGATHERB(vgatherb, vector_u32, uint32_t, vector_u32);
REGISTER_VEC_VGATHERB(vgatherb, vector_f16, half, vector_u32);
REGISTER_VEC_VGATHERB(vgatherb, vector_f32, float, vector_u32);
REGISTER_VEC_VGATHERB(vgatherb, vector_bf16, bfloat16_t, vector_u32);
REGISTER_VEC_VGATHERB(vgatherb, vector_s64, int64_t, vector_u32);
#endif
#endif

template <typename T, typename T1, typename T2>
void VscatterCompute(const std::string &dataType, T &srcData, T1 *dstBase, T2 index, vector_bool mask)
{
    ModelFactory &modelFactory = ModelFactory::Instance();
    std::string dtype = dataType.substr(7);

    if constexpr (std::is_same_v<T1, int8_t> || std::is_same_v<T1, uint8_t>) {
        dtype = "b8";
    }

    uint32_t dstAddr = static_cast<uint32_t>(reinterpret_cast<uint8_t*>(dstBase) -
        ConstDefiner::Instance().hardwareCpuBufferMap.at(Hardware::UB));
    uint8_t snIndex = RANDOM_B16_INDEX0;
    uint8_t vnIndex = 0;
    uint8_t vdIndex = 1;
    uint8_t pgIndex = 1;
    std::vector<uint8_t> &pregBuffer = modelFactory.GetPreg(mask);

    encoding::VecVscatterEncoding encoding(dtype, pgIndex, vnIndex, snIndex, vdIndex);
    uint64_t totalLen = TOTAL_UB_SIZE - dstAddr;
    totalLen = (sizeof(T1) <= sizeof(uint16_t) && totalLen > 0xffff) ? 0xffff : totalLen;
    // VSCATTER Sn is a 32-bit unsigned value, when sreg snIndex <=63 is b16.
    // uint32_t Sn : 6 -> high 1 bit: s64, low 5 bit: even number * 2, * 2 + 1
    // eg: s65: 100001 = 64+1   s2,s3: 000001 = 1*2, 1*2+1
    ArchiRegPairList sRegLists = {
        { snIndex * 2, reinterpret_cast<uint8_t *>(&dstAddr) },
        { snIndex * 2 + 1, reinterpret_cast<uint8_t*>(&dstAddr) + UINT16_BYTES},
    };
    ArchiRegPairList vRegLists = {
        { vnIndex, reinterpret_cast<uint8_t *>(index.data()) },
        { vdIndex, reinterpret_cast<uint8_t *>(srcData.data()) },
    };
    ArchiRegPairList pRegLists = {
        { pgIndex, reinterpret_cast<uint8_t *>(pregBuffer.data()) },
    };
    modelFactory.SetArchiRegisters(RecRegType::SREG, sRegLists);
    modelFactory.SetArchiRegisters(RecRegType::VREG, vRegLists);
    modelFactory.SetArchiRegisters(RecRegType::PREG, pRegLists);
    modelFactory.SetInput(dstAddr, PVMemScope::UB, dstBase, totalLen);
    modelFactory.Run({ encoding.instrValue }, 1);
    modelFactory.GetOutput(dstAddr, PVMemScope::UB, dstBase, totalLen);
}

#define REGISTER_VEC_VSCATTER(INTRI, TYPE, TYPE1, TYPE2)                                                              \
    void INTRI(TYPE &data, __ubuf__ TYPE1 *base, TYPE2 index, vector_bool mask)                                       \
    {                                                                                                                 \
        ASCENDC_LOG(ASCENDC_LOG_DEBUG, "%s(%s data, %s *base, %s index, vector_bool mask);", #INTRI, #TYPE,           \
                    #TYPE1, #TYPE2);                                                                                  \
        VscatterCompute<TYPE, TYPE1, TYPE2>(#TYPE, data, base, index, mask);                                          \
    }

REGISTER_VEC_VSCATTER(vscatter, vector_s8, int8_t, vector_u16);
REGISTER_VEC_VSCATTER(vscatter, vector_u8, uint8_t, vector_u16);
REGISTER_VEC_VSCATTER(vscatter, vector_s16, int16_t, vector_u16);
REGISTER_VEC_VSCATTER(vscatter, vector_u16, uint16_t, vector_u16);
REGISTER_VEC_VSCATTER(vscatter, vector_s32, int32_t, vector_u32);
REGISTER_VEC_VSCATTER(vscatter, vector_u32, uint32_t, vector_u32);
REGISTER_VEC_VSCATTER(vscatter, vector_f16, half, vector_u16);
REGISTER_VEC_VSCATTER(vscatter, vector_f32, float, vector_u32);
REGISTER_VEC_VSCATTER(vscatter, vector_bf16, bfloat16_t, vector_u16);
#endif
} // namespace AscendC
