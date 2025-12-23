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
 * \file kirin_pv_factory.cpp
 * \brief
 */
#include "kernel_utils.h"
#include "ascendc_log.h"
#include "kirin_pv_factory.h"

namespace AscendC {
ModelFactory::ModelFactory()
{
    subCoreId_ = 0;
    coreId_ = 0;
    std::string logPath = "./simlog/";
    pv_init(0, 0, 0, logPath.c_str(), coreId_);
    access(logPath.c_str(), F_OK);
}

ModelFactory::~ModelFactory() {};

std::vector<uint8_t>& ModelFactory::GetPreg(uint8_t index)
{
    return preg[index];
}
std::vector<uint8_t>& ModelFactory::GetFstreg()
{
    return fstreg;
}

uint8_t ModelFactory::GetNewPregIndex()
{
    return pregCnt++;
}

uint64_t ModelFactory::GetSprFMatrixB() const
{
    return sprFMatrixB_;
}

void ModelFactory::SetSprFMatrixB(uint64_t sprFMatrixB)
{
    sprFMatrixB_ = sprFMatrixB;
}

void ModelFactory::SetSprQuantPre(uint64_t sprQuantPre)
{
    ASCENDC_LOG(ASCENDC_LOG_ERROR, "LYUFAN SetSprQuantPre");
    sprQuantPre_ = sprQuantPre;
}

uint64_t ModelFactory::GetSprQuantPre() const
{
    ASCENDC_LOG(ASCENDC_LOG_ERROR, "LYUFAN GETSprQuantPre");
    return sprQuantPre_;
}

void ModelFactory::SetClipReluPre(uint64_t clipReluPre)
{
    clipReluPre_ = clipReluPre;
}

uint64_t ModelFactory::GetClipReluPre() const
{
    return clipReluPre_;
}

void ModelFactory::SetFixPipeAddr(uint64_t fixPipeAddr)
{
    fixPipeAddr_ = fixPipeAddr;
}

uint64_t ModelFactory::GetFixPipeAddr() const
{
    return fixPipeAddr_;
}

uint64_t ModelFactory::GetEleSrcParaAddr() const
{
    return eleSrcAddr_;
}

void ModelFactory::SetEleSrcParaAddr(uint64_t eleSrcAddr)
{
    eleSrcAddr_ = eleSrcAddr;
}

void ModelFactory::SetSprFpc(uint64_t sprFpc)
{
    sprFpc_ = sprFpc;
}

uint64_t ModelFactory::GetSprFpc() const
{
    return sprFpc_;
}

void ModelFactory::SetSprNdPara(uint64_t sprNdPara)
{
    sprNdPara_ = sprNdPara;
}

uint64_t ModelFactory::GetSprNdPara() const
{
    return sprNdPara_;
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
            ASCENDC_LOG(ASCENDC_LOG_ERROR, "pv_read_register %u error, reg type: %u",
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
            ASCENDC_LOG(ASCENDC_LOG_ERROR, "pv_write_register %u error, reg type: %u",
                regPair.first, static_cast<uint32_t>(regType));
            return ret;
        }
    }
    return ret;
}

int32_t ModelFactory::SetInput(uint64_t writeMemAddr, PVMemScope srcScope, void* src, uint64_t srcLen) const
{
    if (srcLen == 0) {
        return 1;
    }
    bool ret = pv_mem_write(static_cast<uint32_t>(srcScope), writeMemAddr, srcLen, static_cast<uint8_t*>(src),
        subCoreId_, coreId_);
    if (!ret) {
        ASCENDC_LOG(ASCENDC_LOG_ERROR,
            "pv_write_memory error, mem_addr: %lu, mem_scope: %u, src_addr: %p, src_len: %lu, code: %d", writeMemAddr,
            static_cast<uint32_t>(srcScope), src, srcLen, static_cast<int32_t>(ret));
        return static_cast<int32_t>(ret);
    }
    return static_cast<int32_t>(ret);
}

int32_t ModelFactory::Run(uint32_t instrValue) const
{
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
        ASCENDC_LOG(ASCENDC_LOG_ERROR, "pv_step error, instr_value: %u, code: %u", instrValue, res);
        return res;
    }
    return static_cast<int32_t>(res);
}


int32_t ModelFactory::Run(std::vector<uint32_t> instrValues, uint32_t instrLen) const
{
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
        ASCENDC_LOG(ASCENDC_LOG_ERROR, "pv_step error, instr_value: %u, code: %u", instrValues[0], res);
        return res;
    }
    return static_cast<int32_t>(res);
}

int32_t ModelFactory::GetOutput(uint64_t readMemAddr, PVMemScope dstScope, void* dst, uint64_t dstLen) const
{
    if (dstLen == 0) {
        return 1;
    }
    bool ret = pv_mem_read(static_cast<uint32_t>(dstScope), readMemAddr, dstLen, static_cast<uint8_t*>(dst), subCoreId_,
        coreId_);
    if (!ret) {
        ASCENDC_LOG(ASCENDC_LOG_ERROR,
            "pv_read_memory error, mem_addr: %lu, mem_scope: %u, dst_addr: %p, dst_len: %lu, code: %d", readMemAddr,
            static_cast<uint32_t>(dstScope), dst, dstLen, static_cast<int32_t>(ret));
        return static_cast<int32_t>(ret);
    }
    return static_cast<int32_t>(ret);
}
} // namespace AscendC