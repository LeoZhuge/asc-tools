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
 * \file engine.cpp
 * \brief
 */
#include "engine.h"
#include <csignal>
#include "mem_check_manager.h"
#include "npucheck_common.h"

namespace npuchk {
constexpr int64_t AIV_0_START = 0;
constexpr int64_t AIV_0_END = 24;
constexpr int64_t AIV_1_START = 25;
constexpr int64_t AIV_1_END = 49;
constexpr int64_t AIC_START = 50;
constexpr int64_t AIC_END = 74;
constexpr uint64_t BLOCK_SIZE = 32;


void Engine::Execute(void)
{
    if (this->evpend_.size() != 0) {
        return;
    }
    for (auto pc = this->pc_; pc < this->codes_.size(); pc++) {
        auto inst = this->codes_[pc];
        this->pc_++;
        GetNpuchkStream() << "[" << this->name_ << "] [EXECUTE] " << inst.opname << " type " << inst.optype <<
            std::endl;
        switch (inst.optype) {
            case OP_DMA:
                ProcessDma(inst);
                break;
            case OP_CUBE:
                ProcessCube(inst);
                break;
            case OP_VEC:
                ProcessVec(inst);
                break;
            case OP_MASK:
                ProcessMask(inst);
                break;
            case OP_SETFLAG:
                ProcessFlag(inst);
                return;
            case OP_WAITFLAG:
                ProcessFlag(inst);
                break;
            case OP_BAR:
                ProcessBar(inst);
                break;
            default:
                break;
        }
    }
}

void Engine::RecvInst(const OpInstT& inst)
{
    GetNpuchkStream() << "[" << this->name_ << "] [RECV_INST] " << inst.opname << " type " << inst.optype << std::endl;
    this->codes_.emplace_back(inst);
}

void Engine::RecvEvent(PipeEventT& event)
{
    GetNpuchkStream() << "[" << this->name_ << "] [RECV_EVENT] SRC " << PipeName(event.src) << " DST " <<
        PipeName(event.dst) << " EVENT " << event.event << std::endl;
    if (this->evpend_.size() != 0) {
        auto it = this->evpend_.begin();
        if (it->src == event.src && it->dst == event.dst && it->event == event.event) {
            this->evpend_.erase(it);
            return;
        }
    }
    this->evrecvd_.emplace_back(event);
}

void Engine::RecvData(std::vector<DataT>& data)
{
    for (auto it = data.begin(); it != data.end(); it++) {
        GetNpuchkStream() << "[" << this->name_ << "] [RECV_DATA] " << reinterpret_cast<void*>(it->addr) << " " <<
            reinterpret_cast<void*>(it->len) << " B stat " << it->stat << " type " << MemTypeName(it->type) <<
            std::endl;
        DataMerge(this->syncque_, *it);
    }
}

bool Engine::GetSendEvent(PipeEventT& ev)
{
    if (!this->hassetflag_) {
        return false;
    }

    ev = this->evset_;
    this->hassetflag_ = false;
    return true;
}

void Engine::EventHasBeenRead(PipeEventT& ev)
{
    for (auto it = this->evsend_.begin(); it != this->evsend_.end(); it++) {
        if (it->src == ev.src && it->dst == ev.dst && it->event == ev.event) {
            this->evsend_.erase(it);
            GetNpuchkStream() << "[" << this->name_ << "] [EVENT_CLEAR] send " << ev.src << " " << ev.dst << " " <<
                ev.event << " has been waited" << std::endl;
            return;
        }
    }
}

bool Engine::GetWaitedEvent(std::vector<PipeEventT>& evs)
{
    if (this->evwaited_.size() <= 0) {
        return false;
    }
    for (auto it = this->evwaited_.cbegin(); it != this->evwaited_.cend(); it++) {
        evs.emplace_back(*it);
    }
    this->evwaited_.clear();
    return true;
}

void Engine::GetSyncData(pipe_t to, std::vector<DataT>& data)
{
    for (auto it = this->wroteque_.begin(); it != this->wroteque_.end(); it++) {
        it->stat = DSTAT_READ;
        data.emplace_back(*it);
        GetNpuchkStream() << "[" << this->name_ << "] -> [" << PipeName(to) << "] [GET_DATA] " <<
            reinterpret_cast<void*>(it->addr) << " " << reinterpret_cast<void*>(it->len) << " B stat " << it->stat <<
            " type " << MemTypeName(it->type) << std::endl;
    }
}

std::string Engine::GetPipeName(void) const
{
    return this->name_;
}

pipe_t Engine::GetPipeID(void) const
{
    return this->type_;
}

void Engine::DataMerge(std::vector<DataT>& main, DataT& added) const
{
    for (auto it = main.begin(); it != main.end(); it++) {
        if (it->type != added.type) {
            continue;
        }
        if (it->addr + it->len < added.addr) {
            continue;
        } else if (it->addr + it->len > added.addr && added.addr + added.len > it->addr) {
            uint64_t start = it->addr < added.addr ? it->addr : added.addr;
            uint64_t end = it->addr + it->len > added.addr + added.len ? it->addr + it->len : added.addr + added.len;
            it->addr = start;
            it->len = end - start;
            return;
        } else if (it->addr + it->len == added.addr) {
            it->len += added.len;
            return;
        } else if (it->addr == added.addr + added.len) {
            it->addr = added.addr;
            it->len += added.len;
            return;
        } else {
            main.insert(it, added);
            return;
        }
    }
    main.emplace_back(added);
}

DataMatchT Engine::DataInQue(std::vector<DataT>& dque, DataT& chked, DataT& match)
{
    auto memType = MemTypeName(chked.type);
    GetNpuchkStream() << "[" << this->name_ << "] [CHECK_DATA] " << reinterpret_cast<void*>(chked.addr) << " " <<
        reinterpret_cast<void*>(chked.len) << " B type " << memType << std::endl;
    for (auto it = dque.cbegin(); it != dque.cend(); it++) {
        if (it->type != chked.type) {
            continue;
        }
        if (chked.addr >= it->addr && chked.addr + chked.len <= it->addr + it->len) {
            GetNpuchkStream() << "[" << this->name_ << "] data matched whole " << reinterpret_cast<void*>(it->addr) <<
                " " << reinterpret_cast<void*>(it->len) << " stat " << it->stat << std::endl;
            match = *it;
            return MATCH_WHOLE;
        } else if (chked.addr + chked.len > it->addr && it->addr + it->len > chked.addr) {
            match = *it;
            GetNpuchkStream() << "[" << this->name_ << "] data matched part " << reinterpret_cast<void*>(it->addr) <<
                " " << reinterpret_cast<void*>(it->len) << " stat " << it->stat << std::endl;
            return MATCH_PARTIAL;
        }
    }
    return MATCH_NONE;
}

void Engine::DataMarkRead(DataT& data)
{
    for (auto it = this->syncque_.begin(); it != this->syncque_.end(); it++) {
        if (it->type != data.type) {
            continue;
        }
        if (data.addr >= it->addr && data.addr <= it->addr + it->len) {
            GetNpuchkStream() << "[" << this->name_ << "] [DATA_MARK] " << reinterpret_cast<void*>(data.addr) << " " <<
                reinterpret_cast<void*>(data.len) << " B type " << MemTypeName(it->type) << " mark read" << std::endl;
            it->stat = DSTAT_READ;
        }
    }
}


int64_t Engine::GetCurBlockIdx() const
{
    int32_t idx = 0;
    if (g_coreType == AscendC::AIC_TYPE) {
        idx = AIC_START + block_idx;
    } else if (g_coreType == AscendC::AIV_TYPE) {
        if (sub_block_idx == 0) {
            idx = block_idx;
        } else {
            idx = AIV_1_START + block_idx;
        }
    }
    return idx;
}

std::string Engine::ParseBlockIdx(int64_t glbBlkIdx) const
{
    std::string blkStr;
    if (glbBlkIdx >= AIC_START && glbBlkIdx <= AIC_END) {
        blkStr = "AIC_" + std::to_string(glbBlkIdx - AIC_START);
    } else if (glbBlkIdx >= AIV_1_START && glbBlkIdx <= AIV_1_END) {
        blkStr = "AIV_1_" + std::to_string(glbBlkIdx - AIV_1_START);
    } else if (glbBlkIdx >= AIV_0_START && glbBlkIdx <= AIV_0_END) {
        blkStr = "AIV_0_" + std::to_string(glbBlkIdx);
    }
    return blkStr;
}

bool Engine::ChkDataInRange(uint64_t addr, uint64_t len, const DataT &data) const
{
    if ((data.addr >= addr + len) || (data.addr + data.len <= addr)) {
        return false;
    }
    return true;
}

void Engine::ChkDataInArry(DataMemT *dataMemArry, uint64_t &dataNum, const DataT &data, int64_t glbBlkIdx,
    uint32_t argIdx) const
{
    std::string blkStr = ParseBlockIdx(glbBlkIdx);
    std::string blkStrHit;
    for (uint64_t i = 0; i < dataNum; i++) {
        DataMemT *item = static_cast<DataMemT *>(dataMemArry + i);
        if (ChkDataInRange(item->addr, item->len, data)) {
            blkStrHit = ParseBlockIdx(item->blkIdx);
            GetNpuchkStream() << "[Error] [" << blkStr << "] write GM data error: data addr[" << data.addr << "] len["
                << data.len << "] conflicts with [" << blkStrHit << "]'s data addr[" << item->addr << "] len["
                << item->len << "] on argIdx[" << argIdx << "]" << std::endl;
            break;
        }
    }
    if (dataNum >= MAX_MEM_NUM) {
        GetNpuchkStream() << "[Error] [" << blkStr << "] Failed to add GM data: addr[" << data.addr << "] len["
            << data.len << "] to argIdx[" << argIdx << "]'s GM data array" << std::endl;
        return;
    }
    DataMemT *newItem = static_cast<DataMemT *>(dataMemArry + dataNum);
    newItem->addr = data.addr;
    newItem->len = data.len;
    newItem->blkIdx = glbBlkIdx;
    dataNum += 1;
}

void Engine::ScanShareMem(const std::vector<DataT> &data) const
{
    int64_t glbBlkIdx = GetCurBlockIdx();
    std::string blkStr = ParseBlockIdx(glbBlkIdx);
    for (const auto &item : data) {
        DmaDtypeT atomicDType = GetAtomicDType();
        if ((DMA_MT_OUT != item.type) || (atomicDType != DMA_DT_MAX)) {
            continue;
        }
        bool hitArg = false;
        ArgShareMemT *argMemArry = g_gmShareMem->shareMemArry;
        for (uint32_t i = 0; i < g_gmShareMem->paramNum; i++) {
            if (g_validArgTypeList.at(i) == "workspace") {
                hitArg = true;
                continue;
            }
            bool hit = ChkDataInRange(argMemArry[i].addr, argMemArry[i].len, item);
            if (hit) {
                if (g_validArgTypeList.at(i) == "tiling") {
                    GetNpuchkStream() << "[Error] [" << blkStr << "] write GM data error: data addr[" << item.addr <<
                    "] len[" << item.len << "] conflicts with tiling's data addr[" << argMemArry[i].addr << "] len["
                    << argMemArry[i].len << "]" << std::endl;
                } else {
                    hitArg = true;
                    ChkDataInArry(argMemArry[i].dataMemArry, argMemArry[i].dataNum, item, glbBlkIdx, i);
                }
            }
        }
        if (!hitArg) {
            GetNpuchkStream() << "[Error] [" << blkStr << "] write GM data error: data addr[" << item.addr << "] len["
                << item.len << "] is not in any valid arg's GM range" << std::endl;
        }
    }
}

void Engine::ChkMultiCoreConflict(const std::vector<DataT> &data) const
{
    while (!__sync_bool_compare_and_swap(&g_gmShareMem->idle, true, false)) {
    }
    ScanShareMem(data);
    g_gmShareMem->idle = true;
}

void Engine::DataWriteCheck(std::vector<DataT>& data, bool writeChk)
{
    DataT matched;
    TbufT bufmat;
    std::ostringstream errorDesc;
    for (auto it = data.begin(); it != data.end(); it++) {
        if (((it->addr - this->cpuBufferAddr_[it->type]) % VEC_BLK_LEN) != 0 && writeChk) {
            errorDesc.str("");
            errorDesc << "[" << this->name_ << "] [ErrorWrite4] on write " <<
                reinterpret_cast<void*>(it->addr) << " " << reinterpret_cast<void*>(it->len) << " B" << std::endl;
            NpuCheckErrorMsgProcess("ErrorWrite4", errorDesc, true, true);
        }
        GetNpuchkStream() << "[" << this->name_ << "] write data " << reinterpret_cast<void*>(it->addr) << " " <<
            reinterpret_cast<void*>(it->len) << " B type " << MemTypeName(it->type) << std::endl;
        GetNpuchkStream() << "[" << this->name_ << "] checking pending queue" << std::endl;
        if (DataInQue(this->pendque_, *it, matched) != MATCH_NONE) {
            errorDesc.str("");
            errorDesc << "[" << this->name_ << "] [ErrorSync1] on write " <<
                reinterpret_cast<void*>(it->addr) << " " << reinterpret_cast<void*>(it->len) << " B" << std::endl;
            NpuCheckErrorMsgProcess("ErrorSync1", errorDesc, false, false);
        }
        GetNpuchkStream() << "[" << this->name_ << "] checking wrote queue" << std::endl;
        if (DataInQue(this->wroteque_, *it, matched) != MATCH_NONE) {
            if (matched.stat != DSTAT_READ) {
                errorDesc.str("");
                errorDesc << "[" << this->name_ << "] [ErrorWrite3] on write " <<
                    reinterpret_cast<void*>(it->addr) << " " << reinterpret_cast<void*>(it->len) << " B" << std::endl;
                NpuCheckErrorMsgProcess("ErrorWrite3", errorDesc, true, true);
            }
        }
        auto tbufRes = TBuffFind(*it, bufmat);
        if (tbufRes == MATCH_NONE) {
            errorDesc.str("");
            errorDesc <<  "[" << this->name_ << "] [ErrorWrite1] on write " <<
                reinterpret_cast<void*>(it->addr) << " " << reinterpret_cast<void*>(it->len) << " B" << std::endl;
            NpuCheckErrorMsgProcess("ErrorWrite1", errorDesc, true, true);
        } else if (tbufRes == MATCH_PARTIAL) {
            errorDesc.str("");
            errorDesc <<  "[" << this->name_ << "] [ErrorWrite2] on write " <<
                reinterpret_cast<void*>(it->addr) << " " << reinterpret_cast<void*>(it->len) << " B" << std::endl;
            NpuCheckErrorMsgProcess("ErrorWrite2", errorDesc, true, true);

            GetNpuchkStream() << "[" << this->name_ << "] [TBUF_INFO] match tbuf " <<
                reinterpret_cast<void*>(it->addr) << " " << reinterpret_cast<void*>(it->len) << " B" << std::endl;
        }
    }
}

void Engine::DataWrite(std::vector<DataT>& data, bool writeChk)
{
    if (this->chkblk_) {
        this->pendque_.insert(this->pendque_.end(), data.begin(), data.end());
        return;
    }
    if (g_gmShareMem != nullptr) {
        ChkMultiCoreConflict(data);
    }

    DataWriteCheck(data, writeChk);
    this->pendque_.insert(this->pendque_.end(), data.begin(), data.end());
}

void Engine::DataRead(std::vector<DataT>& data, bool readChk)
{
    DataT matched;
    TbufT bufmat;
    std::ostringstream errorDesc;
    for (auto it = data.begin(); it != data.end(); it++) {
        if ((it->addr - this->cpuBufferAddr_[it->type]) % VEC_BLK_LEN != 0 && readChk) {
            errorDesc.str("");
            errorDesc << "[" << this->name_ << "] [ErrorRead4] on read " << reinterpret_cast<void*>(it->addr) <<
                " " << reinterpret_cast<void*>(it->len) << " B" << std::endl;
            NpuCheckErrorMsgProcess("ErrorRead4", errorDesc, true, true);
        }
        GetNpuchkStream() << "[" << this->name_ << "] read  data " << reinterpret_cast<void*>(it->addr) << " " <<
            reinterpret_cast<void*>(it->len) << " B type " << MemTypeName(it->type) << std::endl;
        if (it->type == DMA_MT_OUT) {
            DataMarkRead(*it);
            continue;
        }
        GetNpuchkStream() << "[" << this->name_ << "] checking synced queue" << std::endl;
        if (DataInQue(this->syncque_, *it, matched) != MATCH_WHOLE) {
            errorDesc.str("");
            errorDesc << "[" << this->name_ << "] [ErrorRead2] on read " << reinterpret_cast<void*>(it->addr) <<
                " " << reinterpret_cast<void*>(it->len) << " B" << std::endl;
            NpuCheckErrorMsgProcess("ErrorRead2", errorDesc, true, true);
        } else {
            DataMarkRead(*it);
        }
        GetNpuchkStream() << "[" << this->name_ << "] checking pending queue" << std::endl;
        if (DataInQue(this->pendque_, *it, matched) != MATCH_NONE) {
            errorDesc.str("");
            errorDesc << "[" << this->name_ << "] [ErrorSync2] on read " << reinterpret_cast<void*>(it->addr) <<
                " " << reinterpret_cast<void*>(it->len) << " B" << std::endl;
            NpuCheckErrorMsgProcess("ErrorSync2", errorDesc, false, false);
        }
        auto tbufRes = TBuffFind(*it, bufmat);
        if (tbufRes == MATCH_NONE) {
            errorDesc.str("");
            errorDesc << "[" << this->name_ << "] [ErrorRead1] on read " << reinterpret_cast<void*>(it->addr) <<
                " " << reinterpret_cast<void*>(it->len) << " B" << std::endl;
            NpuCheckErrorMsgProcess("ErrorRead1", errorDesc, true, true);
        } else if (tbufRes == MATCH_PARTIAL) {
            errorDesc.str("");
            errorDesc << "[" << this->name_ << "] [ErrorRead3] on read " << reinterpret_cast<void*>(it->addr) <<
                " " << reinterpret_cast<void*>(it->len) << " B" << std::endl;
            NpuCheckErrorMsgProcess("ErrorRead3", errorDesc, true, true);
            GetNpuchkStream() << "[" << this->name_ << "] [TBUF_INFO] match tbuf " <<
                reinterpret_cast<void*>(it->addr) << " " << reinterpret_cast<void*>(it->len) << " B" << std::endl;
        }
    }
    this->readque_.insert(this->readque_.end(), data.begin(), data.end());
}

void Engine::DataSync(void)
{
    for (auto it = this->pendque_.begin(); it != this->pendque_.end(); it++) {
        auto memType = MemTypeName(it->type);
        GetNpuchkStream() << "[" << this->name_ << "] [SYNC_DATA] " << reinterpret_cast<void*>(it->addr) << " " <<
            reinterpret_cast<void*>(it->len) << " B type " << memType << std::endl;
        DataMerge(this->syncque_, *it);
        DataMerge(this->wroteque_, *it);
    }
    this->pendque_.clear();
}

ThardwareT GetDmaSrcDstType(std::string dmaInst, bool isSrc)
{
    size_t pos = 0;
    std::string dmaName;
    std::string dataType;
    const std::string token = "_";
    const std::string tokenTo = "to_";

    if ((pos = dmaInst.find(token)) != std::string::npos) {
        dmaName = dmaInst.substr(0, pos);
        dmaInst.erase(0, pos + token.length());
    }
    if (isSrc && (pos = dmaInst.find(token)) != std::string::npos) {
        dataType = dmaInst.substr(0, pos);
    } else if ((pos = dmaInst.find(tokenTo)) != std::string::npos) {
        dmaInst.erase(0, pos + tokenTo.length());
        dataType = dmaInst;
    }
    if (dmaName.find("copy") == std::string::npos) {
        return ThardwareT::MAX;
    }
    if (dataType == "ubuf") {
        return ThardwareT::UB;
    }
    return ThardwareT::MAX;
}

void Engine::UB2GMCopyPad(const OpInstT &inst, std::vector<DataT> &rdData, std::vector<DataT> &wrData) const
{
    OpVarT dst = inst.opvars[0];
    OpVarT src = inst.opvars[1];
    OpVarT config = inst.opvars[2];
    OpVarT configEx = inst.opvars[3];
    uint64_t repeat = (config.value & 0xfff0) >> 4;
    for (uint64_t i = 0; i < repeat; i++) {
        uint64_t len = ((config.value >> 16) & 0xffffffff);
        uint64_t dummyLen = len;
        uint64_t leftOver = len % BLOCK_SIZE;
        if (leftOver != 0) {
            uint64_t dummy = BLOCK_SIZE - leftOver;
            dummyLen = len + dummy;
        }
        uint64_t srcst = ((configEx.value) & 0xffffffff) * inst.dmacfg.srcgap;
        uint64_t dstst = ((configEx.value >> 32) & 0xffffffff) * inst.dmacfg.dstgap;
        DataT srcDat = { src.value + i * (srcst + dummyLen), len, inst.dmainfo.src, DSTAT_READ};
        DataT dstDat = { dst.value + i * (dstst + len), len, inst.dmainfo.dst, DSTAT_WRITE};
        DataMerge(rdData, srcDat);
        DataMerge(wrData, dstDat);
    }
}

void Engine::ProcessDma(OpInstT& inst)
{
    std::vector<DataT> wrData;
    std::vector<DataT> rdData;
    OpVarT dst = inst.opvars[0];
    OpVarT src = inst.opvars[1];
    OpVarT config = inst.opvars[2];
    std::string opName = inst.opname;
    uint64_t repeat = (config.value & 0xfff0) >> 4;
    if (opName.find("copy_ubuf_to_gm_align") != std::string::npos) {
        UB2GMCopyPad(inst, rdData, wrData);
    } else {
        for (uint64_t i = 0; i < repeat; i++) {
            uint64_t len = ((config.value >> 16) & 0xffff) * inst.dmacfg.burst;
            uint64_t srcst = ((config.value >> 32) & 0xffff) * inst.dmacfg.srcgap;
            uint64_t dstst = ((config.value >> 48) & 0xffff) * inst.dmacfg.dstgap;
            DataT srcDat = { src.value + i * (srcst + len), len, inst.dmainfo.src, DSTAT_READ};
            DataT dstDat = { dst.value + i * (dstst + len), len, inst.dmainfo.dst, DSTAT_WRITE};
            DataMerge(rdData, srcDat);
            DataMerge(wrData, dstDat);
        }
    }
    bool readAlignChk = (opName.find("copy_gm_to_") != std::string::npos) ? false : true;
    bool writeAlignChk = (opName.find("_to_gm") != std::string::npos) ? false : true;
    DataRead(rdData, readAlignChk);
    DataWrite(wrData, writeAlignChk);
    ThardwareT bufPos = GetDmaSrcDstType(inst.opname, true);
    if (bufPos == ThardwareT::UB) {
        for (auto it = rdData.begin(); it != rdData.end(); it++) {
            GetMemCheckManager().AddMemRecord(it->addr, bufPos, TbufPosT::TBUF_VECCALC, 0, QueOperator::DATACOPY);
        }
    }
    bufPos = GetDmaSrcDstType(inst.opname, false);
    if (bufPos == ThardwareT::UB) {
        for (auto it = wrData.begin(); it != wrData.end(); it++) {
            GetMemCheckManager().AddMemRecord(it->addr, bufPos, TbufPosT::TBUF_VECCALC, 0, QueOperator::DATACOPY);
        }
    }
}

void Engine::ProcessFlag(OpInstT& inst)
{
    std::ostringstream errorDesc;
    PipeEventT& ev = inst.flags;
    if (inst.optype == OP_SETFLAG) {
        DataSync();
        for (auto it = this->evsend_.cbegin(); it != this->evsend_.cend(); it++) {
            if (it->src == ev.src && it->dst == ev.dst && it->event == ev.event) {
                errorDesc.str("");
                errorDesc  << "[" << this->name_ << "] [ErrorSync4] on set_flag " << ev.src << " " << ev.dst <<
                    " " << ev.event << std::endl;
                NpuCheckErrorMsgProcess("ErrorSync4", errorDesc, false, false);
            }
        }
        this->evsend_.emplace_back(ev);
        this->evset_ = ev;
        this->hassetflag_ = true;
        GetNpuchkStream() << "[" << this->name_ << "] [send event] on set_flag " << ev.src << " " << ev.dst << " " <<
            ev.event << std::endl;
    } else {
        for (auto it = this->evrecvd_.begin(); it != this->evrecvd_.end(); it++) {
            if (it->src == ev.src && it->dst == ev.dst && it->event == ev.event) {
                this->evrecvd_.erase(it);
                this->evwaited_.emplace_back(ev);
                GetNpuchkStream() << "[" << this->name_ << "] [no wait] on wait_flag " << ev.src << " " << ev.dst <<
                    " " << ev.event << std::endl;
                return;
            }
        }
        GetNpuchkStream() << "[" << this->name_ << "] [waiting] on wait_flag " << ev.src << " " << ev.dst << " " <<
            ev.event << std::endl;
        this->evpend_.emplace_back(ev);
    }
}

void Engine::ProcessBar(OpInstT& inst)
{
    (void)inst;
    DataSync();
}

void Engine::ProcessCube(OpInstT& inst)
{
    uint64_t config = 0;
    uint64_t regm = 0;
    uint64_t addrs[DT_SIZE_MAX] = {0};
    uint64_t sizeM;
    uint64_t sizeK;
    uint64_t sizeN;
    std::vector<DataT> cubeL0A;
    std::vector<DataT> cubeL0B;
    std::vector<DataT> cubeL0C;

    for (auto opv : inst.opvars) {
        if (opv.vtype == OP_VAR_REG) {
            config = opv.value;
        } else if (opv.vtype == OP_VAR_REGM) {
            if (regm >= DT_SIZE_MAX) {
                continue;
            }
            addrs[regm] = opv.value;
            regm++;
        }
    }
    sizeM = CUBE_SIZE_M(config);
    sizeK = CUBE_SIZE_K(config);
    sizeN = CUBE_SIZE_N(config);
    DataT datL0A = { addrs[DT_SIZE_L0A], sizeM * sizeK * inst.dtSize[DT_SIZE_L0A], DMA_MT_L0A, DSTAT_READ };
    cubeL0A.emplace_back(datL0A);
    DataRead(cubeL0A);
    DataT datL0B = { addrs[DT_SIZE_L0B], sizeK * sizeN * inst.dtSize[DT_SIZE_L0B], DMA_MT_L0B, DSTAT_READ };
    cubeL0B.emplace_back(datL0B);
    DataRead(cubeL0B);
    DataT datL0C = { addrs[DT_SIZE_L0C], sizeM * sizeN * inst.dtSize[DT_SIZE_L0C], DMA_MT_L0C, DSTAT_WRITE };
    cubeL0C.emplace_back(datL0C);
    DataWrite(cubeL0C);
}

void Engine::ProcessMask(OpInstT& inst)
{
    auto mask1 = inst.opvars[0].value;
    auto mask0 = inst.opvars[1].value;
    const uint64_t maxValue = 0xffffffffffff;
    const uint32_t blockLen = 128;
    if (mask0 == maxValue && mask1 == maxValue) {
        validlength_ = blockLen;
        return;
    }
    vectorMask_.calCount = mask0;
    vectorMask_.visit = false;
    if (mask1 == 0) {
        for (int i = 63; i >= 0; --i) {
            uint8_t tmp = (mask0 >> static_cast<uint32_t>(i)) & 0x1;
            if (tmp == 0x1) {
                validlength_ = static_cast<uint32_t>(i + 1);
                return;
            }
        }
    } else {
        for (int i = 63; i >= 0; --i) {
            uint8_t tmp = (mask1 >> static_cast<uint32_t>(i)) & 0x1;
            if (tmp == 0x1) {
                validlength_ = static_cast<uint32_t>(i + 1) + 64; // half reg is 64 bit
                return;
            }
        }
    }
}

void Engine::ProcessVec(OpInstT& inst)
{
    uint64_t config = 0;
    uint64_t addrs[3] = {0};
    std::vector<DataT> wrData;
    std::vector<DataT> rdData;
    CalcParams repeatParams;
    uint32_t operandNum = 2;
    int offsetNum = 32;
    bool srcDstSame = false;
    for (auto opv : inst.opvars) {
        if (opv.vtype == OP_VAR_REG) {
            config = opv.value;
        } else if (opv.vtype == OP_VAR_REGM) {
            if (repeatParams.regm > operandNum) {
                continue;
            }
            addrs[repeatParams.regm] = opv.value;
            repeatParams.regm++;
        }
    }

    // repeat config posi
    repeatParams.repeat = (config >> 56) & 0xff;   // config[56:63] : repeat config
    repeatParams.strUintCtrl = (config >> 55) & 1; // config[55:55] : string uint ctrl config
    repeatParams.repUpdCtrl = (config >> 54) & 1;  // config[54:54] : repeat unpad ctrl config

    if (repeatParams.regm > operandNum) {
        repeatParams.dstBlkStr = config & 0xff;
        repeatParams.dstRptStr = (config >> 24) & 0xff; // config[24:31] : dst repeat stride config
        repeatParams.dstAddr = addrs[0];
        repeatParams.srcBlKStrs[0] = (config >> 8) & 0xff;  // config[8:15] : src0 block stride config
        repeatParams.srcBlKStrs[1] = (config >> 16) & 0xff; // config[16:23] : src1 block stride config
        repeatParams.srcRptStrs[0] = (config >> 32) & 0xff; // config[32:39] : src0 repeat stride config
        repeatParams.srcRptStrs[1] = (config >> 40) & 0xff; // config[40:47] : src1 repeat stride config
        repeatParams.srcAddrs[0] = addrs[1];
        repeatParams.srcAddrs[1] = addrs[2U]; // src1 idx
    } else {
        repeatParams.dstBlkStr = config & 0xff;
        repeatParams.dstRptStr = (config >> 32) & 0xff; // confg[32:39] : dst repeat stride config
        repeatParams.dstAddr = addrs[0];
        repeatParams.srcBlKStrs[0] = (config >> 16) & 0xff; // confg[16:23] : src block stride config
        repeatParams.srcRptStrs[0] = (config >> 40) & 0xff; // confg[40:47] : src repeat stride config
        repeatParams.srcAddrs[0] = addrs[1];
    }
    if (repeatParams.repUpdCtrl == 0) {
        repeatParams.dstRepOff = offsetNum * repeatParams.dstRptStr;
        repeatParams.srcRepOff[0] = offsetNum * repeatParams.srcRptStrs[0];
        repeatParams.srcRepOff[1] = offsetNum * repeatParams.srcRptStrs[1];
    } else {
        repeatParams.dstRepOff = offsetNum + offsetNum * repeatParams.dstRptStr;
        repeatParams.srcRepOff[0] = offsetNum + offsetNum * repeatParams.srcRptStrs[0];
        repeatParams.srcRepOff[1] = offsetNum + offsetNum * repeatParams.srcRptStrs[1];
    }
    if (repeatParams.strUintCtrl == 0) {
        repeatParams.dstBlkOff = offsetNum * repeatParams.dstBlkStr;
        repeatParams.srcBlkOff[0] = offsetNum * repeatParams.srcBlKStrs[0];
        repeatParams.srcBlkOff[1] = offsetNum * repeatParams.srcBlKStrs[1];
    } else {
        repeatParams.dstBlkOff = offsetNum + repeatParams.dstBlkStr * 2U;
        repeatParams.srcBlkOff[0] = offsetNum + repeatParams.srcBlKStrs[0] * 2U;
        repeatParams.srcBlkOff[1] = offsetNum + repeatParams.srcBlKStrs[1] * 2U;
    }
    if (repeatParams.dstAddr == repeatParams.srcAddrs[0] || repeatParams.dstAddr == repeatParams.srcAddrs[1]) {
        srcDstSame = true;
    }
    uint64_t opAddrs[2] = {repeatParams.srcAddrs[0], repeatParams.srcAddrs[1]};
    for (auto opAddr : opAddrs) {
        if (opAddr > 0) {
            GetMemCheckManager().AddMemRecord(opAddr, ThardwareT::UB, TbufPosT::TBUF_VECCALC, 0, QueOperator::OPVEC);
        }
    }
    GetMemCheckManager().AddMemRecord(
        repeatParams.dstAddr, ThardwareT::UB, TbufPosT::TBUF_VECCALC, 0, QueOperator::OPVEC);
    DataMergeAll(inst, repeatParams, wrData, rdData);
    DataRead(rdData);
    this->chkblk_ = srcDstSame;
    DataWrite(wrData);
    this->chkblk_ = false;
}

void Engine::DataMergeAllOnceAll(OpInstT& inst, CalcParams& repeatParams, std::vector<DataT>& wrData,
    std::vector<DataT>& rdData)
{
    uint64_t dataLen = vectorMask_.calCount * inst.srcTypeSize;
    GetNpuchkStream() << "DataMergeAllOnceAll dataLen: " << dataLen << std::endl;
    DataT srcDat = { repeatParams.srcAddrs[0], dataLen, DMA_MT_UB, DSTAT_READ };
    DataMerge(rdData, srcDat);
    srcDat = { repeatParams.srcAddrs[1], dataLen, DMA_MT_UB, DSTAT_READ };
    DataMerge(rdData, srcDat);
    dataLen = vectorMask_.calCount * inst.dstTypeSize;
    DataT dstDat = { repeatParams.dstAddr, dataLen, DMA_MT_UB, DSTAT_WRITE };
    DataMerge(wrData, dstDat);
    vectorMask_.visit = true;
}

void Engine::DataMergeAll(OpInstT& inst, CalcParams& repeatParams, std::vector<DataT>& wrData,
    std::vector<DataT>& rdData)
{
    if (repeatParams.repeat == 1 && vectorMask_.calCount > 0 &&
        vectorMask_.calCount < 0xffffffff && vectorMask_.visit == false) {
        return DataMergeAllOnceAll(inst, repeatParams, wrData, rdData);
    }
    for (uint64_t r = 0; r < repeatParams.repeat; r++) {
        for (uint64_t s = 0; s < repeatParams.regm - 1; s++) {
            for (uint64_t b = 0; b < repeatParams.srcRptStrs[s]; b++) {
                if (validlength_ == 0) {
                    break;
                }
                DataT srcDat = { repeatParams.srcAddrs[s] + r * repeatParams.srcRepOff[s] +
                    b * repeatParams.srcBlkOff[s],
                                 VEC_BLK_LEN, DMA_MT_UB, DSTAT_READ };
                DataMerge(rdData, srcDat);
                if ((b + 1) * VEC_BLK_LEN >= validlength_ * inst.dstTypeSize) {
                    break;
                }
            }
        }
        for (uint64_t b = 0; b < repeatParams.dstRptStr; b++) {
            DataT dstDat = { repeatParams.dstAddr + r * repeatParams.dstRepOff + b * repeatParams.dstBlkOff,
                             VEC_BLK_LEN, DMA_MT_UB, DSTAT_WRITE };
            DataMerge(wrData, dstDat);
            if ((b + 1) * VEC_BLK_LEN >= validlength_ * inst.dstTypeSize) {
                break;
            }
        }
    }
}

DmaMtypeT TBuffMemType(TbufPosT pos)
{
    switch (pos) {
        case TBUF_GM:
            return DMA_MT_OUT;
        case TBUF_A1:
        case TBUF_B1:
        case TBUF_SHM:
            return DMA_MT_L1;
        case TBUF_A2:
            return DMA_MT_L0A;
        case TBUF_B2:
            return DMA_MT_L0B;
        case TBUF_C2:
        case TBUF_CO1:
            return DMA_MT_L0C;
        default:
            return DMA_MT_UB;
    }
}

void TBuffQueStats(const std::vector<std::vector<TbufT>>& ques, const uint64_t bufSize[DMA_MT_MAX])
{
    uint64_t memStat[DMA_MT_MAX] = {0};
    for (auto& que : ques) {
        for (auto it = que.begin(); it != que.end(); it++) {
            auto memType = TBuffMemType(it->pos);
            memStat[memType] += it->len;
        }
    }
    for (auto i = 0; i < DMA_MT_MAX; i++) {
        if (memStat[i] == 0) {
            continue;
        }
        double rate = static_cast<double>(memStat[i]) * 100 / bufSize[i];
        GetNpuchkStream() << "    " << MemTypeName(i) << " USED: " << reinterpret_cast<void*>(memStat[i]) <<
            ", Rate: " << rate << "%" << std::endl;
    }
}

void Engine::TBuffStat(void)
{
    if (this->type_ != PIPE_ALL) {
        return;
    }
    GetNpuchkStream() << "[" << this->name_ << "] [TBUF_STAT] ---------- tbuf used stat ----------" << std::endl;
    TBuffQueStats({ this->tbufque_, this->tpersque_ }, this->bufferSize_);
    GetNpuchkStream() << "[" << this->name_ << "] [TBUF_STAT] ---------- tbuf used stat ----------" << std::endl;
    GetNpuchkStream() << "[" << this->name_ << "] [TBUF_STAT] ---------- tbuf init stat ----------" << std::endl;
    TBuffQueStats({ this->tinitque_ }, this->bufferSize_);
    GetNpuchkStream() << "[" << this->name_ << "] [TBUF_STAT] ---------- tbuf init stat ----------" << std::endl;
}

void Engine::TBuffEvent(TbufEvT ev, uint8_t bufPos, uint64_t addr, uint64_t len)
{
    std::ostringstream errorDesc;
    TbufT tbuf = { addr, len, static_cast<TbufPosT>(bufPos), GetPhyType(static_cast<TbufPosT>(bufPos))};
    bool find = false;
    if (ev == TBUF_EV_ALLOC) {
        this->tbufque_.emplace_back(tbuf);
    } else if (ev == TBUF_EV_FREE) {
        for (auto it = this->tbufque_.begin(); it != this->tbufque_.end(); it++) {
            if (it->pos == bufPos && it->addr == addr && it->len == len) {
                this->tbufque_.erase(it);
                find = true;
                break;
            }
        }
        if (!find) {
            errorDesc.str("");
            errorDesc  << "[" << this->name_ << "] [ErrorFree] memory has been freed or not alloc pos " << bufPos <<
                " addr " << reinterpret_cast<void*>(addr) << " len " << reinterpret_cast<void*>(len) << std::endl;
            NpuCheckErrorMsgProcess("ErrorFree", errorDesc, true, true);
        }
    } else if (ev == TBUF_EV_PERS) {
        for (auto it = this->tpersque_.begin(); it != this->tpersque_.end(); it++) {
            if (it->pos == bufPos && it->addr == addr && it->len == len) {
                find = true;
                break;
            }
        }
        if (!find) {
            this->tpersque_.emplace_back(tbuf);
        }
    } else if (ev == TBUF_EV_ABS_ADDR) {
        this->cpuBufferAddr_[bufPos] = addr;
    } else {
        this->tinitque_.emplace_back(tbuf);
    }
    if (this->type_ == PIPE_ALL) {
        std::string event;
        if (eventMap.count(ev) > 0) {
            event = eventMap.at(ev);
        } else {
            event = "INIT";
        }
        GetNpuchkStream() << "[" << this->name_ << "] [TBUF_EVENT] " << event << " " << reinterpret_cast<void*>(addr) <<
            " " << reinterpret_cast<void*>(len) << " B type " <<
            MemTypeName(TBuffMemType(static_cast<TbufPosT>(bufPos))) << std::endl;
        TBuffStat();
    }
}

DataMatchT TBuffInQueue(std::vector<TbufT>& que, DataT& chked, TbufT& match)
{
    DmaMtypeT memType;
    for (auto it = que.cbegin(); it != que.cend(); it++) {
        memType = TBuffMemType(it->pos);
        if (memType != chked.type) {
            continue;
        }
        if (chked.addr >= it->addr && chked.addr + chked.len <= it->addr + it->len) {
            match = *it;
            return MATCH_WHOLE;
        } else if (chked.addr + chked.len > it->addr && it->addr + it->len > chked.addr) {
            match = *it;
            return MATCH_PARTIAL;
        }
    }
    return MATCH_NONE;
}

DataMatchT Engine::TBuffFind(DataT& chked, TbufT& match)
{
    DataMatchT res;
    GetNpuchkStream() << "[" << this->name_ << "] [CHECK_TBUF] " << reinterpret_cast<void*>(chked.addr) << " " <<
        reinterpret_cast<void*>(chked.len) << " B type " << MemTypeName(chked.type) << std::endl;
    if (chked.type == DMA_MT_OUT) {
        return MATCH_WHOLE;
    }
    res = TBuffInQueue(this->tbufque_, chked, match);
    GetNpuchkStream() << "[" << this->name_ << "] allocation buffer match result " << res << std::endl;
    if (res != MATCH_NONE) {
        return res;
    }
    res = TBuffInQueue(this->tpersque_, chked, match);
    GetNpuchkStream() << "[" << this->name_ << "] persistent buffer match result " << res << std::endl;
    return res;
}

void Engine::PcCheck(void) const
{
    std::ostringstream errorDesc;
    if (this->pc_ < this->codes_.size()) {
        OpInstT inst = this->codes_[this->pc_];
        errorDesc.str("");
        errorDesc  << "[" << this->name_ << "] [ErrorSync3] stoped at " << inst.opname << std::endl;
        NpuCheckErrorMsgProcess("ErrorSync3", errorDesc, false, false);
        int start = this->pc_ > PRINT_CODE_LEN ? this->pc_ - PRINT_CODE_LEN : 0;
        int end = this->pc_ + PRINT_CODE_LEN;
        GetNpuchkStream() << "[" << this->name_ << "] ---------- dump instructions ----------" << std::endl;
        for (int i = start; i < end && i < static_cast<int>(this->codes_.size()); i++) {
            inst = this->codes_[i];
            GetNpuchkStream() << "[" << this->name_ << "] [INST] " << inst.opname << std::endl;
        }
        GetNpuchkStream() << "[" << this->name_ << "] ---------- dump instructions ----------" << std::endl;
    }
    GetNpuchkStream() << "[" << this->name_ << "] [STAT] Recv " << this->codes_.size() << " PC " << this->pc_ <<
        std::endl;
}
void Engine::RecvdFlagCheck(void) const
{
    std::ostringstream errorDesc;
    if (this->evrecvd_.size() != 0) {
        for (auto& ev : this->evrecvd_) {
            GetNpuchkStream() << "[" << this->name_ << "] [RECV SET NOT WAIT] " << ev.src << " " << ev.dst << " " <<
                ev.event << std::endl;
            GetNpuchkStream() << "### set_flag(" << PipeName(ev.src) << ", " << PipeName(ev.dst) << ", EVENT_ID" <<
                ev.event << ");" << std::endl;
        }
        errorDesc.str("");
        errorDesc  << "[" << this->name_ << "] [ErrorSync3] events received but not wait." << std::endl;
        NpuCheckErrorMsgProcess("ErrorSync3", errorDesc, true, false);
    }
}

void Engine::SendFlagCheck(void) const
{
    std::ostringstream errorDesc;
    if (this->evsend_.size() != 0) {
        for (auto& ev : this->evsend_) {
            GetNpuchkStream() << "[" << this->name_ << "] [SET FLAG NOT WAIT] " << ev.src << " " << ev.dst << " " <<
                ev.event << std::endl;
            GetNpuchkStream() << "### set_flag(" << PipeName(ev.src) << ", " << PipeName(ev.dst) << ", EVENT_ID" <<
                ev.event << ");" << std::endl;
        }
        errorDesc.str("");
        errorDesc << "[" << this->name_ << "] [ErrorSync3] events sent but not wait." << std::endl;
        NpuCheckErrorMsgProcess("ErrorSync3", errorDesc, true, false);
    }
}

void Engine::TbuffStatCheck(void)
{
    std::ostringstream errorDesc;
    if (this->type_ == PIPE_ALL && this->tbufque_.size() != 0) {
        for (auto it = this->tbufque_.cbegin(); it != this->tbufque_.cend(); it++) {
            GetNpuchkStream() << " -------> Addr " << reinterpret_cast<void*>(it->addr) << " Len " <<
                reinterpret_cast<void*>(it->len) << " B type " << MemTypeName(TBuffMemType(it->pos)) << std::endl;
        }
        errorDesc.str("");
        errorDesc << "[" << this->name_ << "] [ErrorLeak] TBuf memory leaks number " << this->tbufque_.size() <<
            std::endl;
        NpuCheckErrorMsgProcess("ErrorLeak", errorDesc, true, true);
    }
    TBuffStat();
}

void Engine::EngineStat(void)
{
    PcCheck();
    RecvdFlagCheck();
    SendFlagCheck();
    TbuffStatCheck();
}
} // namespace npuchk
