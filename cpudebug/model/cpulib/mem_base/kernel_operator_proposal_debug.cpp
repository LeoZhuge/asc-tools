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
 * \file kernel_operator_proposal_debug.cpp
 * \brief
 */
#include "kernel_utils.h"
#include "kernel_tensor.h"
#include "kernel_struct_proposal.h"
#include "encoding/instr_encoding.h"
#include "model/model_factory.h"
#include "ascendc_log.h"

namespace AscendC {
namespace {
const std::set<int32_t> SORT_VALID_BIT = { 3, 7, 15 };
#if defined (__NPU_ARCH__) && __NPU_ARCH__ != 3102
int32_t CountBit1(uint32_t num)
{
    int32_t count = 0;
    while (num != 0) {
        count += (num & 0x1);
        num = (num >> 1);
    }
    return count;
}
#endif

__aicore__ inline void CheckMrgSort4Param(const MrgSort4Info& intriParams)
{
    (void)intriParams;
    for (int32_t i = 0; i < MRG_SORT_ELEMENT_LEN; ++i) {
        ASSERT(MAX_SORT_ELE_LEN >= intriParams.elementLengths[i]);
        ASSERT(intriParams.elementLengths[i] >= AscendC::MIN_SORT_ELE_LEN);
    }
    ASSERT(SORT_VALID_BIT.find(intriParams.validBit) != SORT_VALID_BIT.end());
    ASSERT(MAX_REPEAT_TIMES >= intriParams.repeatTimes);
    ASSERT(intriParams.repeatTimes >= MIN_SORT_REPEAT_TIMES);
}

__aicore__ inline void CheckRpSort16Param(const int32_t repeat)
{
    (void)repeat;
    ASSERT(MAX_REPEAT_TIMES >= repeat);
    ASSERT(repeat >= MIN_REPEAT_TIMES);
}
} // namespace
enum class SIMD_INSTR_DATA_TYPE {
    B8 = 0b000,
    B16 = 0b001,
    B32 = 0b010,
    S8 = 0b011,
    S32 = 0b100,
    F16 = 0b101,
    F32 = 0b111,
};
/* **************************************** MrgSort4 ****************************************** */
#if defined (__NPU_ARCH__) && ((__NPU_ARCH__ == 1001) || (__NPU_ARCH__ == 2002))
template <typename T> void MrgSort4ModelProcess(MrgSort4Info& params, T* dst, T** src, uint64_t dataType)
{
    uint64_t readMemAddr = 0x0;
    uint64_t dstLen = 0;
    int32_t usedTensorNum = CountBit1(params.validBit);
    uint64_t proposalSize = sizeof(T) * ONE_BYTE_BIT_SIZE;

    std::vector<uint64_t> srcList { 0, 0, 0, 0 };

    for (int32_t i = 0; i < usedTensorNum; i++) {
        srcList[i] = params.elementLengths[i] * proposalSize;
        dstLen += srcList[i];
    }
    dstLen *= params.repeatTimes;

    std::vector<uint64_t> writeMemAddr { dstLen, 0, 0, 0 };
    for (uint32_t i = 1; i < writeMemAddr.size(); i++) {
        writeMemAddr[i] = writeMemAddr[i - 1] + srcList[i - 1];
    }
    ASCENDC_LOG(ASCENDC_LOG_DEBUG,
        "dstLen=%lu, readMemAddr=0x%lX, writeMemAddr0=0x%lX, writeMemAddr1=0x%lX, writeMemAddr2=0x%lX, writeMemAddr3=0x%lX",
        dstLen, readMemAddr, writeMemAddr[0], writeMemAddr[1], writeMemAddr[2], writeMemAddr[3]);

    encoding::MrgSort4Encoding encoding(dataType, proposalSize, writeMemAddr, params);

    GPRRegPairList gprRegPairList {
        { static_cast<uint64_t>(encoding.xd), readMemAddr },
        { static_cast<uint64_t>(encoding.xn), encoding.xnValue },
        { static_cast<uint64_t>(encoding.xt), encoding.xtValue },
    };

    ModelFactory& modelFactory = ModelFactory::Instance();
    modelFactory.SetSubCoreId(1);
    modelFactory.SetGPRRegisters(gprRegPairList);

    // judge repeat mode is valid
    if (!params.ifExhaustedSuspension && params.validBit == 0x0F &&
        params.elementLengths[0] == params.elementLengths[1] && params.elementLengths[0] == params.elementLengths[2] &&
        params.elementLengths[0] == params.elementLengths[3] &&
        srcList[0] == (src[1] - src[0]) * sizeof(T) // input list addr continous
    ) {
        modelFactory.SetInput(writeMemAddr[0], PVMemScope::UB, src[0],
            srcList[0] * srcList.size() * params.repeatTimes);
        modelFactory.SetInput(readMemAddr, PVMemScope::UB, dst, dstLen);
        modelFactory.Run(encoding.instrValue);
        modelFactory.GetOutput(readMemAddr, PVMemScope::UB, dst, dstLen);
    } else { // only once
        ASCENDC_LOG(ASCENDC_LOG_DEBUG, "repeat mode is not valid");
        for (int32_t i = 0; i < usedTensorNum; i++) {
            modelFactory.SetInput(writeMemAddr[i], PVMemScope::UB, src[i], srcList[i]);
        }
        modelFactory.SetInput(readMemAddr, PVMemScope::UB, dst, dstLen);
        modelFactory.Run(encoding.instrValue);
        modelFactory.GetOutput(readMemAddr, PVMemScope::UB, dst, dstLen);
    }
}
template <typename T> void MrgSort4Compute(const std::string& dstType, T* dst, T** src, uint64_t config)
{
    MrgSort4Info params;
    params.repeatTimes = ((config >> 0) & 0xFF);           // config[7:0]: repeat time
    params.elementLengths[0] = ((config >> 8) & 0xFFF);    // config[19:8]: number of region proposals in input list 0
    params.elementLengths[1] = ((config >> 20) & 0xFFF);   // config[31:20]: number of region proposals in input list 1
    params.elementLengths[2] = ((config >> 32) & 0xFFF);   // config[43:32]: number of region proposals in input list 2
    params.elementLengths[3] = ((config >> 44) & 0xFFF);   // config[55:44]: number of region proposals in input list 3
    params.ifExhaustedSuspension = ((config >> 59) & 0x1); // config[59]: 1-enable input list exhausted suspension
    params.validBit =
        ((config >> 60) & 0xF); // config[63:60]: 4-bit mask signal ,to indicate which of the 4 input list is valid
    CheckMrgSort4Param(params);

    uint64_t dataType = 0;
    if (dstType == "half") {
        dataType = static_cast<uint64_t>(SIMD_INSTR_DATA_TYPE::F16);
    } else if (dstType == "float") {
        dataType = static_cast<uint64_t>(SIMD_INSTR_DATA_TYPE::F32);
    }
    ASCENDC_LOG(ASCENDC_LOG_DEBUG,
        "vmrgsort4, dataType=%lu, repeat=%hhu, "
        "params.elementLengths[0]=%hu, params.elementLengths[1]=%hu, params.elementLengths[2]=%hu, "
        "params.elementLengths[3]=%hu, params.ifExhaustedSuspension=%hu, params.validBit=%hu",
        dataType, params.repeatTimes, params.elementLengths[0],
        params.elementLengths[1], params.elementLengths[2], params.elementLengths[3], params.ifExhaustedSuspension,
        params.validBit);

    MrgSort4ModelProcess(params, dst, src, dataType);
}
#define REGISTER_MRGSORT4(INTRI, TYPE)                 \
    void INTRI(TYPE* dst, TYPE** src, uint64_t config) \
    {                                                  \
        MrgSort4Compute(#TYPE, dst, src, config);      \
    }

REGISTER_MRGSORT4(vmrgsort4, half);
REGISTER_MRGSORT4(vmrgsort4, float);
#endif

#if defined (__NPU_ARCH__) && ((__NPU_ARCH__ == 2201) || (__NPU_ARCH__ == 3002) || \
    (__NPU_ARCH__ == 3101) || (__NPU_ARCH__ == 5102))
/* **************************************** MrgSort ****************************************** */
template <typename T> void MrgSortModelProcess(MrgSort4Info& params, T* dst, T** src0, uint64_t dataType)
{
    uint64_t readMemAddr = 0x0;
    uint64_t dstLen = 0;
    uint64_t proposalSize = ONE_BYTE_BIT_SIZE;
    int32_t usedTensorNum = CountBit1(params.validBit);

    std::vector<uint64_t> srcList { 0, 0, 0, 0 };
    for (int32_t i = 0; i < usedTensorNum; i++) {
        srcList[i] = params.elementLengths[i] * proposalSize; // unit is 8bytes
        dstLen += srcList[i];
    }
    dstLen *= params.repeatTimes;

    std::vector<uint64_t> writeMemAddr { dstLen, 0, 0, 0 };
    for (uint32_t i = 1; i < writeMemAddr.size(); i++) {
        writeMemAddr[i] = writeMemAddr[i - 1] + srcList[i - 1];
    }

    encoding::MrgSortEncoding encoding(dataType, proposalSize, writeMemAddr, params);

    GPRRegPairList gprRegPairList {
        { static_cast<uint64_t>(encoding.xd), readMemAddr },
        { static_cast<uint64_t>(encoding.xn), encoding.xnValue },
        { static_cast<uint64_t>(encoding.xm), encoding.xmValue },
        { static_cast<uint64_t>(encoding.xt), encoding.xtValue },
    };

    ModelFactory& modelFactory = ModelFactory::Instance();
#if defined(__NPU_ARCH__) && (__NPU_ARCH__ == 5102)
    modelFactory.SetSubCoreId(0);
#else
    modelFactory.SetSubCoreId(1);
#endif
    modelFactory.SetGPRRegisters(gprRegPairList);

    // judge repeat mode is valid
    if (!params.ifExhaustedSuspension && params.validBit == 0x0F &&
        params.elementLengths[0] == params.elementLengths[1] && params.elementLengths[0] == params.elementLengths[2] &&
        params.elementLengths[0] == params.elementLengths[3] &&
        srcList[0] == (src0[1] - src0[0]) * sizeof(T) // input list addr continous
    ) {
        modelFactory.SetInput(writeMemAddr[0], PVMemScope::UB, src0[0],
            srcList[0] * srcList.size() * params.repeatTimes);
        modelFactory.SetInput(readMemAddr, PVMemScope::UB, dst, dstLen);
        modelFactory.Run(encoding.instrValue);
        modelFactory.GetOutput(readMemAddr, PVMemScope::UB, dst, dstLen);
    } else { // only once
        ASCENDC_LOG(ASCENDC_LOG_DEBUG, "repeat mode is not valid");
        for (int32_t i = 0; i < usedTensorNum; i++) {
            modelFactory.SetInput(writeMemAddr[i], PVMemScope::UB, src0[i], srcList[i]);
        }
        modelFactory.SetInput(readMemAddr, PVMemScope::UB, dst, dstLen);
        modelFactory.Run(encoding.instrValue);
        modelFactory.GetOutput(readMemAddr, PVMemScope::UB, dst, dstLen);
    }
}
template <typename T> void MrgSortCompute(const std::string& dstType, T* dst, T** src0, uint64_t src1, uint64_t config)
{
    MrgSort4Info params;
    params.repeatTimes = ((config >> 0) & 0xFF); // config[7:0]: repeat time
    params.validBit = ((config >> 8) & 0xF);     // config[11:8]: 4-bit mask signal
    params.ifExhaustedSuspension = ((config >> 12) & 0x1); // config[12]: 1-enable input list exhausted suspension

    params.elementLengths[0] = ((src1)&0xFFFF); // src1[15:0]: number ofstructures in input list 0
    params.elementLengths[1] = ((src1 >> 16) & 0xFFFF); // src1[31:16]: number of structures in input list 1
    params.elementLengths[2] = ((src1 >> 32) & 0xFFFF); // src1[47:32]: number of structures in input list 2
    params.elementLengths[3] = ((src1 >> 48) & 0xFFFF); // src1[63:48]: number of structures in input list 3
    CheckMrgSort4Param(params);

    uint64_t dataType = 0;
    if (dstType == "half") {
        dataType = static_cast<uint64_t>(SIMD_INSTR_DATA_TYPE::F16);
    } else if (dstType == "float") {
        dataType = static_cast<uint64_t>(SIMD_INSTR_DATA_TYPE::F32);
    }

    ASCENDC_LOG(ASCENDC_LOG_DEBUG,
        "vmrgsort4, dataType=%lu, repeat=%hhu, "
        "params.elementLengths[0]=%hu, params.elementLengths[1]=%hu, params.elementLengths[2]=%hu, "
        "params.elementLengths[3]=%hu, params.ifExhaustedSuspension=%hu, params.validBit=%hu",
        dataType, params.repeatTimes, params.elementLengths[0],
        params.elementLengths[1], params.elementLengths[2], params.elementLengths[3], params.ifExhaustedSuspension,
        params.validBit);

    MrgSortModelProcess(params, dst, src0, dataType);
}

#define REGISTER_MRGSORT(INTRI, TYPE)                                  \
    void INTRI(TYPE* dst, TYPE** src0, uint64_t src1, uint64_t config) \
    {                                                                  \
        MrgSortCompute(#TYPE, dst, src0, src1, config);                \
    }
REGISTER_MRGSORT(vmrgsort4, half);
REGISTER_MRGSORT(vmrgsort4, float);
#endif

/* **************************************** Proposal ****************************************** */
#if defined (__NPU_ARCH__) && ((__NPU_ARCH__ != 3102) && (__NPU_ARCH__ != 3101) && (__NPU_ARCH__ != 5102))
const std::map<std::string, uint32_t> CONV_PROPOSAL_XM_MAP {
    { "vextract", 0b10100 },
    { "vconcat", 0b10101 },
    { "vbitsort", 0b10010 },
};
template <typename T>
__aicore__ inline void GetProposalLen(std::string funcName, uint8_t repeat, int32_t& srcLen, int32_t& dstLen)
{
    if (funcName == "vconcat") {
        srcLen = repeat * 16 * sizeof(T);
        dstLen = repeat * 8 * 16 * sizeof(T);
    } else if (funcName == "vextract") {
        srcLen = repeat * 8 * 16 * sizeof(T);
        dstLen = repeat * 16 * sizeof(T);
    } else if (funcName == "vbitsort") {
        srcLen = repeat * 8 * 16 * sizeof(T);
        dstLen = srcLen;
    }
}

template <typename T>
void ProposalCompute(const std::string& funcName, const std::string& type, T* dst, T* src, uint32_t repeat,
    uint32_t modeNumber)
{
    CheckRpSort16Param(repeat);

    uint64_t dataType = 0;
    if (type == "half") {
        dataType = static_cast<uint64_t>(SIMD_INSTR_DATA_TYPE::F16);
    } else if (type == "float") {
        dataType = static_cast<uint64_t>(SIMD_INSTR_DATA_TYPE::F32);
    }

    encoding::ProposalEncoding encoding(CONV_PROPOSAL_XM_MAP.at(funcName), dataType, repeat, modeNumber);

    int32_t srcLen = 0;
    int32_t dstLen = 0;
    GetProposalLen<T>(funcName, repeat, srcLen, dstLen);
    uint64_t writeMemAddr = dstLen;
    uint64_t readMemAddr = 0;

    GPRRegPairList gprRegPairList {
        { static_cast<uint64_t>(encoding.xd), readMemAddr },
        { static_cast<uint64_t>(encoding.xn), writeMemAddr },
        { static_cast<uint64_t>(encoding.xt), encoding.xtValue },
    };

    ASCENDC_LOG(ASCENDC_LOG_DEBUG,
        "%s, dstLen=%d, srcLen=%d, dataType=%lu, "
        "xmInstr=0x%X, repeat=%u, modeNumber=%u",
        funcName.c_str(), dstLen, srcLen, dataType,
        CONV_PROPOSAL_XM_MAP.at(funcName), repeat, modeNumber);

    ModelFactory& modelFactory = ModelFactory::Instance();
    modelFactory.SetSubCoreId(1);
    modelFactory.SetGPRRegisters(gprRegPairList);
    modelFactory.SetInput(writeMemAddr, PVMemScope::UB, src, srcLen);
    modelFactory.SetInput(readMemAddr, PVMemScope::UB, dst, dstLen);
    modelFactory.Run(encoding.instrValue);
    modelFactory.GetOutput(readMemAddr, PVMemScope::UB, dst, dstLen);
}
#define REGISTER_VEC_PROPOSAL(INTRI, TYPE)                               \
    void INTRI(TYPE* dst, TYPE* src, uint8_t repeat, uint8_t modeNumber) \
    {                                                                    \
        ProposalCompute(#INTRI, #TYPE, dst, src, repeat, modeNumber);    \
    }

#define REGISTER_VEC_PROPOSAL_VBS16(INTRI, TYPE)             \
    void INTRI(TYPE* dst, TYPE* src, unsigned long repeat)   \
    {                                                        \
        ProposalCompute(#INTRI, #TYPE, dst, src, repeat, 0); \
    }

REGISTER_VEC_PROPOSAL(vconcat, half);
REGISTER_VEC_PROPOSAL(vconcat, float);

REGISTER_VEC_PROPOSAL(vextract, half);
REGISTER_VEC_PROPOSAL(vextract, float);

REGISTER_VEC_PROPOSAL_VBS16(vbitsort, half);
REGISTER_VEC_PROPOSAL_VBS16(vbitsort, float);
#endif

#if defined (__NPU_ARCH__) && ((__NPU_ARCH__ == 2201) || (__NPU_ARCH__ == 3002) || \
    (__NPU_ARCH__ == 3101) || (__NPU_ARCH__ == 5102))
template <typename T>
void ProposalComputeVBS32(const std::string& funcName, const std::string& type, T* dst, T* src0, uint32_t* src1,
    uint32_t repeat)
{
    CheckRpSort16Param(repeat);

    uint64_t dataType = 0;
    if (type == "half") {
        dataType = static_cast<uint64_t>(SIMD_INSTR_DATA_TYPE::F16);
    } else if (type == "float") {
        dataType = static_cast<uint64_t>(SIMD_INSTR_DATA_TYPE::F32);
    }

    int32_t src0Len = sizeof(T) * DEFAULT_C0_SIZE * repeat;
    int32_t src1Len = sizeof(uint32_t) * DEFAULT_C0_SIZE * repeat;
    int32_t dstLen = ONE_BYTE_BIT_SIZE * DEFAULT_C0_SIZE * repeat; // 8Bytes * elements

    uint64_t readMemAddr = 0;
    uint64_t writeMemAddr1 = dstLen;
    uint64_t writeMemAddr2 = dstLen + src0Len;

    encoding::VBS32Encoding encoding(dataType, repeat);

    GPRRegPairList gprRegPairList {
        { static_cast<uint64_t>(encoding.xd), readMemAddr },
        { static_cast<uint64_t>(encoding.xn), writeMemAddr1 },
        { static_cast<uint64_t>(encoding.xm), writeMemAddr2 },
        { static_cast<uint64_t>(encoding.xt), encoding.xtValue },
    };

    ASCENDC_LOG(ASCENDC_LOG_DEBUG,
        "%s, dstLen=%d, src0Len=%d, src1Len=%d, dataType=%lu, "
        "readMemAddr=0x%lX, writeMemAddr1=0x%lX, writeMemAddr2=0x%lX, repeat=%u",
        funcName.c_str(), dstLen, src0Len, src1Len, dataType, readMemAddr, writeMemAddr1, writeMemAddr2,
        repeat);

    ModelFactory& modelFactory = ModelFactory::Instance();
#if defined(__NPU_ARCH__) && (__NPU_ARCH__ == 5102)
    modelFactory.SetSubCoreId(0);
#else
    modelFactory.SetSubCoreId(1);
#endif
    modelFactory.SetGPRRegisters(gprRegPairList);
    modelFactory.SetInput(writeMemAddr1, PVMemScope::UB, src0, src0Len);
    modelFactory.SetInput(writeMemAddr2, PVMemScope::UB, src1, src1Len);
    modelFactory.SetInput(readMemAddr, PVMemScope::UB, dst, dstLen);
    modelFactory.Run(encoding.instrValue);
    modelFactory.GetOutput(readMemAddr, PVMemScope::UB, dst, dstLen);
}

#if defined (__NPU_ARCH__) && ((__NPU_ARCH__ == 3101) || (__NPU_ARCH__ == 5102))
#define REGISTER_VEC_PROPOSAL_VBS32(INTRI, TYPE)                       \
    void INTRI(TYPE *dst, TYPE *src0, uint32_t *src1, uint64_t config) \
    {                                                                  \
        uint8_t repeat = config >> 56;                                 \
        ProposalComputeVBS32(#INTRI, #TYPE, dst, src0, src1, repeat);  \
    }

REGISTER_VEC_PROPOSAL_VBS32(vbs, half);
REGISTER_VEC_PROPOSAL_VBS32(vbs, float);
#else
#define REGISTER_VEC_PROPOSAL_VBS32(INTRI, TYPE)                            \
    void INTRI(TYPE *dst, TYPE *src0, uint32_t *src1, unsigned long repeat) \
    {                                                                       \
        ProposalComputeVBS32(#INTRI, #TYPE, dst, src0, src1, repeat);       \
    }
 
REGISTER_VEC_PROPOSAL_VBS32(vbitsort, half);
REGISTER_VEC_PROPOSAL_VBS32(vbitsort, float);
#endif
#endif
} // namespace AscendC