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
 * \file mem_check_manager.cpp
 * \brief
 */
#include "npucheck_common.h"
#include "mem_check_manager.h"

namespace npuchk {
static  MemCheckManager g_memCheckManager;

bool MemCheckManager::CreateMemRecord(uint64_t addr, uint8_t bufPos, uint32_t len, uint8_t quePos, QueOperator opType)
{
    if (!this->enMemCheck_) {
        return true;
    }
    if (bufPos != ThardwareT::UB ||
        (quePos != TbufPosT::TBUF_VECIN && quePos != TbufPosT::TBUF_VECOUT && quePos != TbufPosT::TBUF_VECCALC)) {
        return false;
    }

    ThardwareT phyType = static_cast<ThardwareT>(bufPos);
    BlockMemCheck blockMemRecord(addr, bufPos, len, quePos, opType);
    if (memRecords_.find(phyType) == memRecords_.cend()) {
        std::map<uint64_t, BlockMemCheck> tmpRecord;
        memRecords_.insert(std::pair<ThardwareT, std::map<uint64_t, BlockMemCheck>>(phyType, tmpRecord));
    }
    memRecords_[phyType][addr] = blockMemRecord;
    GetNpuchkStream() << "[MEMCHEK][CreateMemRecord] addr: "<< addr << "len: " << len << std::endl;
    return true;
}

bool MemCheckManager::InitMemRecord(uint64_t addr,  uint32_t len, uint8_t quePos)
{
    if (!this->enMemCheck_) {
        return true;
    }

    if (quePos >= TbufPosT::TBUF_MAX) {
        return false;
    }
    TbufPosT queType = static_cast<TbufPosT>(quePos);
    TbufT bufInfo = {addr, len, queType, GetPhyType(queType)};
    this->initMemInfo_.push_back(bufInfo);
    GetNpuchkStream() << "[MEMCHEK][InitMemRecord]add addr: "<< addr << "len: " << len << std::endl;
    return true;
}

void MemCheckManager::AddMemRecord(uint64_t addr, uint8_t bufPos, uint8_t quePos, uint32_t len, QueOperator opType)
{
    std::ostringstream errorDesc;
    if (!this->enMemCheck_) {
        return;
    }
    if (bufPos != ThardwareT::UB ||
        (quePos != TbufPosT::TBUF_VECIN && quePos != TbufPosT::TBUF_VECOUT && quePos != TbufPosT::TBUF_VECCALC)) {
        return;
    }
    ThardwareT phyAddr = static_cast<ThardwareT>(bufPos);
    if (memRecords_[phyAddr].empty()) {
        GetNpuchkStream() << "[MEMCHEK] record is empty with hardware: "<< phyAddr << std::endl;
        return;
    }
    auto record = memRecords_[phyAddr].end();
    record = memRecords_[phyAddr].upper_bound(addr);
    if (record == memRecords_[phyAddr].begin()) {
        GetNpuchkStream() << "[MEMCHEK] can not found record " << addr <<std::endl;
        return;
    }
    record--;
    MemChkPos checkNum = CheckMemPosition(addr, len, record->second.GetBlockMemAddr(), record->second.GetBlockMemLen());
    if (checkNum != MemChkPos::MEM_CHK_IN) {
        errorDesc.str("");
        errorDesc << "[MEMCHEK][ErrorBuffer3] " << "Mem[" << addr << "]checkNum is " << checkNum <<
            "quePos: " << static_cast<TbufPosT>(quePos) << std::endl;
        NpuCheckErrorMsgProcess("ErrorBuffer3", errorDesc);
        return;
    } else {
        GetNpuchkStream() << "[MEMCHEK] " << "Mem[" << addr << "]checkNum is " << std::to_string(checkNum) << std::endl;
    }

    (void)record->second.BlockMemOpCheck(opType);
    if (opType == QueOperator::FREE) {
        memRecords_[phyAddr].erase(record);
        GetNpuchkStream() << "[MEMCHEK] " << "Mem[" << addr << "] is FREE" << std::endl;
    }
    return;
}

void MemCheckManager::RecordTBufPool(
    uint64_t addr, uint64_t len, TbufPosT bufPos, ThardwareT quePos, uint64_t tbufPoolHandle)
{
    if (!this->enMemCheck_) {
        return;
    }
    bool defaultReset = true;
    TbufPoolT tbufPool;
    tbufPool.addr = addr;
    tbufPool.len = len;
    tbufPool.pos = bufPos;
    tbufPool.hardWare = quePos;
    tbufPool.tbufPoolHandle = tbufPoolHandle;
    tbufPool.isReset = defaultReset;
    poolRecords_[tbufPoolHandle] = tbufPool;
    GetNpuchkStream() << "[POOLCHCK] "
                      << "Record TbufPool [" << tbufPoolHandle << "] addr [" << addr << "], len [" << len << "]"
                      << std::endl;
}

void MemCheckManager::UpdatePoolStatus(uint64_t tbufPoolHandle, bool isReset)
{
    if (!this->enMemCheck_) {
        return;
    }
    if (poolRecords_.find(tbufPoolHandle) != poolRecords_.cend()) {
        auto &tbufPool = poolRecords_.at(tbufPoolHandle);
        tbufPool.isReset = isReset;
        GetNpuchkStream() << "[POOLCHCK] Update reset flag of TbufPool [" << tbufPoolHandle << "] to [" << isReset
                          << "]" << std::endl;
    } else {
        std::string errorNum = "ErrorBuffer4";
        std::ostringstream errorDesc;
        errorDesc << "[POOLCHCK][" << errorNum + "] Init TbufPool [" << tbufPoolHandle << "] by InitBufPool before use it" << std::endl;
        NpuCheckErrorMsgProcess(errorNum, errorDesc);
    }
}

void MemCheckManager::RecordPoolHierarchy(uint64_t pre, uint64_t back)
{
    if (!this->enMemCheck_) {
        return;
    }
    GetNpuchkStream() << "[POOLCHCK] Record hierarchy pre TbufPool [" << pre << "] and back TbufPool [" << back << "]"
                      << std::endl;
    if (pre == 0U) {
        poolHierarchyRecords_[back] = {back};
    }
    if (poolHierarchyRecords_.count(pre) != 0) {
        std::set<uint64_t> preSet = poolHierarchyRecords_[pre];
        preSet.insert(back);
        poolHierarchyRecords_[back] = preSet;
    } else {
        poolHierarchyRecords_[back] = {pre};
    }
}

void MemCheckManager::CheckReset(uint8_t bufPos, uint64_t addr, uint64_t len, uint64_t tbufPoolHandle)
{
    std::ostringstream errorDesc;
    if (!this->enMemCheck_) {
        return;
    }
    GetNpuchkStream() << "[POOLCHCK] Start check reset for TbufPool [" << tbufPoolHandle << "]" << std::endl;
    for (const auto &pair : poolRecords_) {
        const uint64_t poolHandleToCheck = pair.first;
        const TbufPoolT &poolToCheck = pair.second;
        if (poolHierarchyRecords_.find(tbufPoolHandle) != poolHierarchyRecords_.cend() &&
            poolHierarchyRecords_[tbufPoolHandle].count(poolHandleToCheck) != 0) {
            GetNpuchkStream() << "[POOLCHCK] skip hierarchy TbufPool [" << poolHandleToCheck << "]" << std::endl;
            continue;
        }
        if (tbufPoolHandle == poolHandleToCheck) {
            GetNpuchkStream() << "[POOLCHCK] skip same TbufPool [" << poolHandleToCheck << "]" << std::endl;
            continue;
        }
        if (GetPhyType(static_cast<TbufPosT>(bufPos)) != poolToCheck.hardWare) {
            GetNpuchkStream() << "[POOLCHCK] skip different hardware TbufPool [" << poolHandleToCheck << "]"
                              << std::endl;
            continue;
        }
        MemChkPos checkNum = CheckMemPosition(addr, len, poolToCheck.addr, poolToCheck.len);
        if (checkNum != MemChkPos::MEM_CHK_LEFT && checkNum != MemChkPos::MEM_CHK_RIGHT) {
            if (!poolToCheck.isReset) {
                errorDesc.str("");
                errorDesc << "[POOLCHCK][ErrorLeak] TBufPool with overlapping should be reset" << std::endl;
                NpuCheckErrorMsgProcess("ErrorLeak", errorDesc, false, false);
            } else {
                GetNpuchkStream() << "[POOLCHCK] TBufPool with overlapping has been reset" << std::endl;
            }
        }
    }
    GetNpuchkStream() << "[POOLCHCK] No overlapping between current tensor and previous TbufPool " << std::endl;
}

void MemCheckManager::EnMemCheck()
{
    this->enMemCheck_ = true;
}

void MemCheStart(void)
{
    g_memCheckManager = MemCheckManager();
}

MemCheckManager& GetMemCheckManager(void)
{
    return g_memCheckManager;
}
} // namespace npuchk
