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
 * \file mc62cm12aa_pv_factory.cpp
 * \brief
 */
#include "kernel_utils.h"
#include "ascendc_log.h"
#include "mc62cm12aa_pv_factory.h"

namespace AscendC {
ModelFactory::ModelFactory()
{
    subCoreId_ = 0;
    coreId_ = 0;
    std::string logPath = "./simlog/";
    pv_init(0, 0, 0, logPath.c_str(), coreId_);
}

ModelFactory::~ModelFactory() {};

std::vector<uint8_t>& ModelFactory::GetPreg(uint16_t index)
{
    return preg[index];
}
std::vector<uint8_t>& ModelFactory::GetFstreg()
{
    return fstreg;
}

uint16_t ModelFactory::GetNewPregIndex()
{
    return pregCnt++;
}

void ModelFactory::SetSprPadding(uint64_t sprPadding)
{
    sprPadding_ = sprPadding;
}

uint64_t ModelFactory::GetSprPadding() const
{
    return sprPadding_;
}

uint64_t ModelFactory::GetSprFMatrix() const
{
    return sprFMatrix_;
}

void ModelFactory::SetSprFMatrix(uint64_t sprFMatrix)
{
    sprFMatrix_ = sprFMatrix;
}

uint64_t ModelFactory::GetSprFMatrixB() const
{
    return sprFMatrixB_;
}

void ModelFactory::SetSprFMatrixB(uint64_t sprFMatrixB)
{
    sprFMatrixB_ = sprFMatrixB;
}

void ModelFactory::SetSprDeqScale(uint64_t sprDeqScale)
{
    sprDeqScale_ = sprDeqScale;
}

uint64_t ModelFactory::GetSprDeqScale() const
{
    return sprDeqScale_;
}

void ModelFactory::SetSprQuantPre(uint64_t sprQuantPre)
{
    sprQuantPre_ = sprQuantPre;
}

uint64_t ModelFactory::GetSprQuantPre() const
{
    return sprQuantPre_;
}

void ModelFactory::SetSprFpc(uint64_t sprFpc)
{
    sprFpc_ = sprFpc;
}

uint64_t ModelFactory::GetSprFpc() const
{
    return sprFpc_;
}

// ND_PARA is an alias of LOOP3_PARA
void ModelFactory::SetSprNdPara(uint64_t sprNdPara)
{
    sprLoop3Para_ = sprNdPara;
}

uint64_t ModelFactory::GetSprNdPara() const
{
    return sprLoop3Para_;
}

void ModelFactory::SetSprLoop3Para(uint64_t sprLoop3Para)
{
    sprLoop3Para_ = sprLoop3Para;
}

uint64_t ModelFactory::GetSprLoop3Para() const
{
    return sprLoop3Para_;
}

void ModelFactory::SetSprChannelPara(uint64_t sprChannelPara)
{
    sprChannelPara_ = sprChannelPara;
}

uint64_t ModelFactory::GetSprChannelPara() const
{
    return sprChannelPara_;
}

void ModelFactory::SetMaskLow(uint64_t maskLow)
{
    maskLow_ = maskLow;
}

uint64_t ModelFactory::GetMaskLow() const
{
    return maskLow_;
}

void ModelFactory::SetMaskHigh(uint64_t maskHigh)
{
    maskHigh_ = maskHigh;
}

uint64_t ModelFactory::GetMaskHigh() const
{
    return maskHigh_;
}

void ModelFactory::SetCmpMaskLow(uint64_t maskLow)
{
    cmpMaskLow_ = maskLow;
}

uint64_t ModelFactory::GetCmpMaskLow() const
{
    return cmpMaskLow_;
}

void ModelFactory::SetCmpMaskHigh(uint64_t maskHigh)
{
    cmpMaskHigh_ = maskHigh;
}

uint64_t ModelFactory::GetCmpMaskHigh() const
{
    return cmpMaskHigh_;
}

void ModelFactory::SetMte2SrcPara(uint64_t sprMte2SrcPara)
{
    sprMte2SrcPara_ = static_cast<int32_t>(sprMte2SrcPara);
}

void ModelFactory::SetMte2QTable0(uint64_t config)
{
    sprMte2Qtable0_ = static_cast<int32_t>(config);
}

void ModelFactory::SetMte2QTable1(uint64_t config)
{
    sprMte2Qtable1_ = static_cast<int32_t>(config);
}

int32_t ModelFactory::GetMte2SrcPara() const
{
    return sprMte2SrcPara_;
}

uint64_t ModelFactory::GetMte2QTable0() const
{
    return sprMte2Qtable0_;
}

uint64_t ModelFactory::GetMte2QTable1() const
{
    return sprMte2Qtable1_;
}

void ModelFactory::SetL3dRpt(uint64_t l3dRpt)
{
    l3dRpt_ = l3dRpt;
}
uint64_t ModelFactory::GetL3dRpt() const
{
    return l3dRpt_;
}

void ModelFactory::SetMte2NZPara(uint64_t config)
{
    sprMte2NZPara_ = config;
}

uint64_t ModelFactory::GetMte2NZPara() const
{
    return sprMte2NZPara_;
}

void ModelFactory::SetVARegGmAddr(uint32_t vaIndex, uint64_t array[8])
{
    ASSERT(vaIndex < VA_REG_NUM);
    for (int32_t i = 0; i < ADDR_NUM_EVERY_VA; i++) {
        vaRegGmAddr[vaIndex][i] = array[i];
    }
}

void ModelFactory::GetVARegGmAddr(uint32_t vaIndex, uint64_t (&array)[8])
{
    ASSERT(vaIndex < VA_REG_NUM);
    for (int32_t i = 0; i < ADDR_NUM_EVERY_VA; i++) {
        array[i] = vaRegGmAddr[vaIndex][i];
    }
}

void ModelFactory::SetVARegUbAddr(uint32_t vaIndex, uint64_t array[8])
{
    ASSERT(vaIndex < VA_REG_NUM);
    for (int32_t i = 0; i < ADDR_NUM_EVERY_VA; i++) {
        vaRegUbAddr[vaIndex][i] = array[i];
    }
}

void ModelFactory::GetVARegUbAddr(uint32_t vaIndex, uint64_t (&array)[8])
{
    ASSERT(vaIndex < VA_REG_NUM);
    for (int32_t i = 0; i < ADDR_NUM_EVERY_VA; i++) {
        array[i] = vaRegUbAddr[vaIndex][i];
    }
}

void ModelFactory::SetGatherSrcTensor(uint64_t src, const uint32_t length)
{
    gatherSrcAddr_ = src;
    gatherSrclength_ = length;
}

uint64_t ModelFactory::GetGatherSrcAddr() const
{
    return gatherSrcAddr_;
}

uint32_t ModelFactory::GetGatherSrcLength() const
{
    return gatherSrclength_;
}

void ModelFactory::SetSubCoreId(uint32_t subCoreId)
{
    subCoreId_ = subCoreId;
}

int32_t ModelFactory::SetGPRRegister(uint64_t registerName, uint64_t value) const
{
    bool ret =
        pv_reg_write(0, static_cast<uint32_t>(registerName), reinterpret_cast<uint8_t*>(&value), subCoreId_, coreId_);
    return static_cast<int32_t>(!ret);
}

int32_t ModelFactory::SetGPRRegisters(const GPRRegPairList& regPairList) const
{
    int32_t ret = 0;
    for (const auto& regPair : regPairList) {
        ret = SetGPRRegister(regPair.first, regPair.second);
        if (ret != 0) {
            ASCENDC_LOG(ASCENDC_LOG_ERROR, "pv_write_gpr_register X(%ld) error, code: %d", regPair.first, ret);
            return ret;
        }
    }
    return ret;
}

int32_t ModelFactory::SetSPRRegister(const char* registerName, uint64_t value) const
{
    std::string regisName(registerName);
    auto iter = GlobalPvParams::Instance().sprMap.find(regisName);
    if (iter == GlobalPvParams::Instance().sprMap.end()) {
        return 1;
    }
    uint32_t regId = iter->second;
    bool ret = pv_reg_write(1, regId, reinterpret_cast<uint8_t*>(&value), subCoreId_, coreId_);

    return static_cast<int32_t>(!ret);
}

int32_t ModelFactory::SetSPRRegisters(const SPRRegPairList& regPairList) const
{
    int32_t ret = 0;
    for (const auto& regPair : regPairList) {
        ret = SetSPRRegister(regPair.first.c_str(), regPair.second);
        if (ret != 0) {
            ASCENDC_LOG(ASCENDC_LOG_ERROR, "pv_write_spr_register %s error, code: %d", regPair.first.c_str(), ret);
            return ret;
        }
    }
    return ret;
}

int32_t ModelFactory::GetSPRRegister(const char* registerName, uint64_t* value) const
{
    std::string regisName(registerName);
    auto iter = GlobalPvParams::Instance().sprMap.find(regisName);
    if (iter == GlobalPvParams::Instance().sprMap.end()) {
        return 1;
    }
    uint32_t regId = iter->second;
    bool ret = pv_reg_read(1, regId, reinterpret_cast<uint8_t*>(value), subCoreId_, coreId_);
    return static_cast<int32_t>(!ret);
}

int32_t ModelFactory::GetArchiRegister(RecRegType regType, uint32_t index, uint8_t* value) const
{
    bool ret = pv_reg_read(static_cast<uint32_t>(regType), index, value, subCoreId_, coreId_);
    return static_cast<int32_t>(!ret);
}

int32_t ModelFactory::GetArchiRegisters(RecRegType regType, const ArchiRegPairList& regPairList) const
{
    int32_t ret = 0;
    for (const auto& regPair : regPairList) {
        ret = GetArchiRegister(regType, regPair.first, regPair.second);
        if (ret != 0) {
            ASCENDC_LOG(ASCENDC_LOG_ERROR, "pv_read_register %d error, reg type: %d",
                regPair.first, static_cast<uint32_t>(regType));
            return ret;
        }
    }
    return ret;
}

int32_t ModelFactory::SetArchiRegister(RecRegType regType, uint32_t index, uint8_t* value) const
{
    bool ret = pv_reg_write(static_cast<uint32_t>(regType), index, value, subCoreId_, coreId_);
    return static_cast<int32_t>(!ret);
}

int32_t ModelFactory::SetArchiRegisters(RecRegType regType, const ArchiRegPairList& regPairList) const
{
    int32_t ret = 0;
    for (const auto& regPair : regPairList) {
        ret = SetArchiRegister(regType, regPair.first, regPair.second);
        if (ret != 0) {
            ASCENDC_LOG(ASCENDC_LOG_ERROR, "pv_write_register %d error, reg type: %d",
                regPair.first, static_cast<uint32_t>(regType));
            return ret;
        }
    }
    return ret;
}

int32_t ModelFactory::SetInput(uint64_t writeMemAddr, PVMemScope srcScope, void* src, uint64_t srcLen) const
{
    return SetInput(writeMemAddr, srcScope, src, srcLen, subCoreId_);
}

int32_t ModelFactory::SetInput(uint64_t writeMemAddr, PVMemScope srcScope, void *src, uint64_t srcLen,
    uint32_t subCoreId) const
{
    if (srcLen == 0) {
        return 1;
    }
    bool ret = pv_mem_write(static_cast<uint32_t>(srcScope), writeMemAddr, srcLen, static_cast<uint8_t *>(src),
        subCoreId, coreId_);
    if (!ret) {
        ASCENDC_LOG(ASCENDC_LOG_ERROR,
            "pv_write_memory error, mem_addr: %lu, mem_scope: %d, src_addr: %p, src_len: %lu, code: %d", writeMemAddr,
            static_cast<uint32_t>(srcScope), src, srcLen, static_cast<int32_t>(ret));
        return static_cast<int32_t>(ret);
    }
    return static_cast<int32_t>(ret);
}

int32_t ModelFactory::Run(uint32_t instrValue) const
{
    SetSPRRegister("TASK_CFG_0", 1);
    uint32_t instrNum = 0;
    uint32_t endInstrEncoding = END_INSTR_ENCODING;
    bool ret = pv_mem_write(static_cast<uint32_t>(PVMemScope::OUT), INSTR_START_ADDR + INSTR_BYTE_SIZE * instrNum++,
        INSTR_BYTE_SIZE, reinterpret_cast<uint8_t*>(&instrValue), subCoreId_, coreId_);
    ret = pv_mem_write(static_cast<uint32_t>(PVMemScope::OUT), INSTR_START_ADDR + INSTR_BYTE_SIZE * instrNum++,
        INSTR_BYTE_SIZE, reinterpret_cast<uint8_t*>(&endInstrEncoding), subCoreId_, coreId_);
    if (!ret) {
        ASCENDC_LOG(ASCENDC_LOG_ERROR, "pv_write_instr error, %u", instrValue);
        return static_cast<int32_t>(ret);
    }
    pv_launch_sub_core(INSTR_START_ADDR, "", subCoreId_, coreId_);
    set_read_record();
    uint32_t res = pv_step(11, subCoreId_, coreId_);
    if (res != 0) {
        ASCENDC_LOG(ASCENDC_LOG_ERROR, "pv_step error, instr_value: %u, code: %d", instrValue, res);
        return res;
    }
    return static_cast<int32_t>(res);
}

int32_t ModelFactory::RunWithPipeId(uint32_t instrValue, uint32_t pipeID) const
{
    SetSPRRegister("TASK_CFG_0", 1);
    uint32_t instrNum = 0;
    uint32_t endInstrEncoding = END_INSTR_ENCODING;
    bool ret = pv_mem_write(static_cast<uint32_t>(PVMemScope::OUT), INSTR_START_ADDR + INSTR_BYTE_SIZE * instrNum++,
        INSTR_BYTE_SIZE, reinterpret_cast<uint8_t *>(&instrValue), subCoreId_, coreId_);
    ret = pv_mem_write(static_cast<uint32_t>(PVMemScope::OUT), INSTR_START_ADDR + INSTR_BYTE_SIZE * instrNum++,
        INSTR_BYTE_SIZE, reinterpret_cast<uint8_t *>(&endInstrEncoding), subCoreId_, coreId_);
    if (!ret) {
        ASCENDC_LOG(ASCENDC_LOG_ERROR, "pv_write_instr error, %u", instrValue);
        return static_cast<int32_t>(ret);
    }
    pv_launch_sub_core(INSTR_START_ADDR, "", subCoreId_, coreId_);
    set_read_record();
    uint32_t res = pv_step(pipeID, subCoreId_, coreId_);
    if (res != 0) {
        ASCENDC_LOG(ASCENDC_LOG_ERROR, "pv_step error, instr_value: %u, code: %d", instrValue, res);
        return res;
    }
    return static_cast<int32_t>(res);
}

int32_t ModelFactory::Run(std::vector<uint32_t> instrValues, uint32_t instrLen) const
{
    SetSPRRegister("TASK_CFG_0", 1);
    uint32_t instrNum = 0;
    uint32_t endInstrEncoding = END_INSTR_ENCODING;
    uint32_t sendInstrEncoding = SEND_INSTR_ENCODING;
    uint32_t instr1 = VFI_INSTR1;
    uint32_t instr2 = 0x4;
    constexpr uint32_t tmpEncoding = (0xAF << 21);
    constexpr uint32_t instrLenOffset = 5;
    instr2 += ((instrLen + 1) << instrLenOffset);
    instr2 += tmpEncoding;
    // VFI
    bool ret = pv_mem_write(static_cast<uint32_t>(PVMemScope::OUT), INSTR_START_ADDR,
        INSTR_BYTE_SIZE, reinterpret_cast<uint8_t*>(&instr1), subCoreId_, coreId_);
    instrNum++;
    ret = pv_mem_write(static_cast<uint32_t>(PVMemScope::OUT), INSTR_START_ADDR + INSTR_BYTE_SIZE * instrNum,
        INSTR_BYTE_SIZE, reinterpret_cast<uint8_t*>(&instr2), subCoreId_, coreId_);
    instrNum++;
    // END
    ret = pv_mem_write(static_cast<uint32_t>(PVMemScope::OUT), INSTR_START_ADDR + INSTR_BYTE_SIZE * instrNum,
        INSTR_BYTE_SIZE, reinterpret_cast<uint8_t*>(&endInstrEncoding), subCoreId_, coreId_);
    instrNum++;
    // Valid instr
    for (uint32_t i = 0; i < instrValues.size(); ++i) {
        ret = pv_mem_write(static_cast<uint32_t>(PVMemScope::OUT), INSTR_START_ADDR + INSTR_BYTE_SIZE * (instrNum + i),
            INSTR_BYTE_SIZE, reinterpret_cast<uint8_t*>(&instrValues[i]), subCoreId_, coreId_);
    }
    // SEND
    ret = pv_mem_write(static_cast<uint32_t>(PVMemScope::OUT),
        INSTR_START_ADDR + INSTR_BYTE_SIZE * (instrLen + instrNum),
        INSTR_BYTE_SIZE, reinterpret_cast<uint8_t*>(&sendInstrEncoding), subCoreId_, coreId_);
    if (!ret) {
        ASCENDC_LOG(ASCENDC_LOG_ERROR, "pv_write_instr error, %u", instrValues[0]);
        return static_cast<int32_t>(ret);
    }
    pv_launch_sub_core(INSTR_START_ADDR, "", subCoreId_, coreId_);
    set_read_record();
    uint32_t res = pv_step(11, subCoreId_, coreId_);
    if (res != 0) {
        ASCENDC_LOG(ASCENDC_LOG_ERROR, "pv_step error, instr_value: %u, code: %d", instrValues[0], res);
        return res;
    }
    return static_cast<int32_t>(res);
}

int32_t ModelFactory::GetOutput(uint64_t readMemAddr, PVMemScope dstScope, void *dst, uint64_t dstLen) const
{
    return GetOutput(readMemAddr, dstScope, dst, dstLen, subCoreId_);
}

int32_t ModelFactory::GetOutput(uint64_t readMemAddr, PVMemScope dstScope, void *dst, uint64_t dstLen,
    uint32_t subCoreId) const
{
    if (dstLen == 0) {
        return 1;
    }
    bool ret = pv_mem_read(static_cast<uint32_t>(dstScope), readMemAddr, dstLen, static_cast<uint8_t *>(dst), subCoreId,
        coreId_);
    if (!ret) {
        ASCENDC_LOG(ASCENDC_LOG_ERROR,
            "pv_read_memory error, mem_addr: %lu, mem_scope: %u, src_addr: %p, src_len: %lu, code: %d", readMemAddr,
            static_cast<uint32_t>(dstScope), dst, dstLen, static_cast<int32_t>(ret));
        return static_cast<int32_t>(ret);
    }
    return static_cast<int32_t>(ret);
}

uint16_t ModelFactory::GetMaskLen() const
{
    uint16_t maskLen = 0;
    if (maskHigh_ == 0) {
        // get last element index in mask_low_idx
        for (uint32_t i = 0; i < MAX_HALF_MASK_LEN; ++i) {
            if ((maskLow_ & (CONST_MASK_VALUE >> i)) != 0) {
                maskLen = MAX_HALF_MASK_LEN - static_cast<uint16_t>(i);
                break;
            }
        }
    } else {
        // get last element index in mask_high_idx, then add 64
        for (uint32_t i = 0; i < MAX_HALF_MASK_LEN; ++i) {
            if ((maskHigh_ & (CONST_MASK_VALUE >> i)) != 0) {
                maskLen = MAX_HALF_MASK_LEN + MAX_HALF_MASK_LEN - static_cast<uint16_t>(i);
                break;
            }
        }
    }
    return maskLen;
}

uint64_t ModelFactory::GetMaskMode() const
{
    // return 0 --- normal mode
    // return 1 --- counter mode
    uint64_t ctrlValue = 0;
    GetSPRRegister("CTRL", &ctrlValue);
    uint64_t initValue = 1;
    const uint32_t maskModePos = 56;
    ctrlValue = (ctrlValue & (initValue << maskModePos));
    return (ctrlValue >> maskModePos);
}

void ModelFactory::SetCounterMaskMode() const
{
    uint64_t ctrlValue = 0;
    GetSPRRegister("CTRL", &ctrlValue);
    uint64_t initValue = 1;
    const uint32_t maskModePos = 56;
    // set 56th bit 1
    ctrlValue = (ctrlValue | (initValue << maskModePos));
    SPRRegPairList sprRegPairList { { "CTRL", ctrlValue }};
    SetSPRRegisters(sprRegPairList);
}

void ModelFactory::SetNormMaskMode() const
{
    uint64_t ctrlValue = 0;
    GetSPRRegister("CTRL", &ctrlValue);
    uint64_t initValue = 1;
    const uint32_t maskModePos = 56;
    // set 56th bit 0
    ctrlValue = ctrlValue & (~(initValue << maskModePos));
    SPRRegPairList sprRegPairList { { "CTRL", ctrlValue }};
    SetSPRRegisters(sprRegPairList);
}

void ModelFactory::SetOverflowMode(uint64_t sprOverflowValue) const
{
    SPRRegPairList sprRegPairList { { "CTRL", sprOverflowValue }};
    SetSPRRegisters(sprRegPairList);
}
} // namespace AscendC
