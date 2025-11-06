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
 * \file executor.cpp
 * \brief
 */
#include <csignal>
#include "executor.h"

namespace npuchk {
static Executor g_defaultExecutor;
constexpr uint32_t PIPE_SH_BIT = 10;
constexpr uint32_t TRIG_SH_BIT = 7;
constexpr uint32_t PIPE_ID_MASK = 0x7;
DmaDtypeT Executor::atomicDType_ = DMA_DT_MAX;

Executor::Executor()
{
    EngineInit();
}

void Executor::EnExcutor()
{
    this->enExecute_ = true;
}

void Executor::ProcessCode(Engine* eng, pipe_t pipe)
{
    Engine* ptr = this->engines_.data();
    for (auto i = 0; i <= PIPE_FIX; i++) {
        if (i == PIPE_ALL) {
            continue;
        }
        eng = ptr + i;
        eng->DataSync();
        std::vector<DataT> syncData;
        eng->GetSyncData(pipe, syncData);
        for (auto j = 0; j <= PIPE_FIX; j++) {
            if (j == PIPE_ALL || j == i) {
                continue;
            }
            auto e = ptr + j;
            e->RecvData(syncData);
        }
    }
}

void Executor::ExecuteCode(OpInstT& inst)
{
    if (!this->enExecute_) {
        return;
    }
    Engine* eng = nullptr;
    PipeEventT ev;
    std::vector<PipeEventT> evWaited;
    pipe_t pipe = GetExecPipe(inst);
    this->codes_++;
    if (pipe != PIPE_ALL) {
        eng = this->engines_.data() + static_cast<int>(pipe);
        eng->RecvInst(inst);
        PipeActive(pipe);
    } else {
        ProcessCode(eng, pipe);
        return;
    }

    while (this->engmask_ != 0) {
        if (eng == nullptr) {
            eng = GetActiveEng();
            if (eng == nullptr) {
                GetNpuchkStream() << "ERROR: Error engmask." << std::endl;
                raise(SIGABRT);
            }
        }
        eng->Execute();
        if (eng->GetWaitedEvent(evWaited)) {
            for (auto evw = evWaited.begin(); evw != evWaited.end(); evw++) {
                auto sendEng = this->engines_.data() + static_cast<int>(evw->src);
                sendEng->EventHasBeenRead(*evw);
            }
        }
        if (eng->GetSendEvent(ev)) {
            pipe = ev.dst;
            PipeActive(pipe);
            std::vector<DataT> syncData;
            eng->GetSyncData(pipe, syncData);
            eng = this->engines_.data() + static_cast<int>(pipe);
            eng->RecvEvent(ev);
            eng->RecvData(syncData);
        } else {
            PipeInActive(eng->GetPipeID());
            eng = nullptr;
        }
    }
}

pipe_t Executor::GetEventPipe(OpInstT& inst) const
{
    if (inst.optype == OP_WAITFLAG) {
        return inst.flags.dst;
    } else {
        return inst.flags.src;
    }
}

pipe_t Executor::GetDmaPipe(OpInstT& inst) const
{
    return inst.dmacfg.pipe;
}

void Executor::EngineInit(void)
{
    for (int32_t i = 0; i <= PIPE_FIX; i++) {
        this->engines_.emplace_back(Engine(PipeName(i), static_cast<pipe_t>(i)));
    }
    this->engmask_ = 0;
}

pipe_t Executor::GetExecPipe(OpInstT& inst) const
{
    switch (inst.optype) {
        case OP_VEC:
        case OP_MASK:
            return PIPE_V;
        case OP_CUBE:
            return PIPE_M;
        case OP_SETFLAG:
        case OP_WAITFLAG:
        case OP_BAR:
            return GetEventPipe(inst);
        case OP_DMA:
            return GetDmaPipe(inst);
        default:
            GetNpuchkStream() << "[" << inst.opname << "] unsupported" << std::endl;
            return PIPE_S;
    }
}

void Executor::PipeActive(pipe_t pipe)
{
    this->engmask_ |= (1 << static_cast<uint32_t>(pipe));
}

void Executor::PipeInActive(pipe_t pipe)
{
    this->engmask_ &= (~(1 << static_cast<uint32_t>(pipe)));
}

Engine* Executor::GetActiveEng(void)
{
    for (uint32_t i = 0; i <= PIPE_FIX; i++) {
        if ((this->engmask_ & (1 << i)) != 0) {
            return this->engines_.data() + i;
        }
    }
    return nullptr;
}

void Executor::ExecutorStat(void)
{
    for (auto it = this->engines_.begin(); it != this->engines_.end(); it++) {
        it->EngineStat();
    }
    GetNpuchkStream() << "[Executor] [STAT] codes " << this->codes_ << std::endl;
}

void Executor::InitArgShareMem(GMShareMemT *gmShareMem, uint64_t addr, uint64_t usrSize) const
{
    static uint32_t argNum = 0;
    gmShareMem->shareMemArry[argNum].addr = addr;
    gmShareMem->shareMemArry[argNum].len = usrSize;
    gmShareMem->shareMemArry[argNum].dataNum = 0;
    DataMemT tmpData;
    tmpData.blkIdx = -1;
    for (uint32_t i = 0; i < MAX_MEM_NUM; i++) {
        gmShareMem->shareMemArry[argNum].dataMemArry[i] = tmpData;
    }
    argNum += 1;
    gmShareMem->paramNum = argNum;
}

void Executor::GMChkMemFree() const
{
    if (g_gmShareMem != nullptr) {
        AscendC::GmFree(static_cast<void*>(g_gmShareMem));
        g_gmShareMem = nullptr;
    }
}

void Executor::GMChkMemInit() const
{
    g_gmShareMem = (GMShareMemT *)AscendC::GmAlloc(sizeof(GMShareMemT));
    if (g_gmShareMem == nullptr) {
        GetNpuchkStream() << "[Error] [Failed to create shared mem for GM check]" << std::endl;
        return;
    }
    g_gmShareMem->idle = true;

    for (const auto &item : g_argInfoList) {
        for (const auto addr : item.addrList) {
            uint64_t usrSize = AscendC::GmGetUserSize(reinterpret_cast<uint64_t>(addr));
            if (usrSize != 0 && g_gmShareMem->paramNum < MAX_ARG_NUM) {
                InitArgShareMem(g_gmShareMem, reinterpret_cast<uint64_t>(addr), usrSize);
                g_validArgTypeList.push_back(item.argType);
            } else {
                GetNpuchkStream() << "[Error] Arg addr cnt > 32, skip GM addr rewrite detection. "<< std::endl;
                GMChkMemFree();
                return;
            }
        }
    }
}

void Executor::GMInit(int gmc, const uint64_t* gmv)
{
    if (g_argInfoList.size() > 0) {
        GMChkMemInit();
    }
    for (int i = 0; i < gmc; i++) {
        GetNpuchkStream() << "[Executor] [GM] " << reinterpret_cast<void*>(gmv[i]) << std::endl;
        DataT gm = { gmv[i], GM_DEF_SIZE, DMA_MT_OUT, DSTAT_NONE };
        this->gmaddrs_.emplace_back(gm);
    }
    this->engines_[PIPE_MTE2].RecvData(this->gmaddrs_);
}

void Executor::TBuffEvent(TbufEvT ev, uint8_t bufPos, uint64_t addr, uint64_t len)
{
    Engine* ptr = this->engines_.data();
    for (auto i = 0; i <= PIPE_FIX; i++) {
        auto eng = ptr + i;
        eng->TBuffEvent(ev, bufPos, addr, len);
    }
}

void ExecutorStart(void)
{
    g_defaultExecutor = Executor();
    g_defaultExecutor.EnExcutor();
}

void ExecutorStop(void)
{
    g_defaultExecutor.ExecutorStat();
}

Executor& NpuchkExecutor(void)
{
    return g_defaultExecutor;
}

void Executor::SetAtomic(DmaDtypeT type) const
{
    atomicDType_ = type;
}

DmaDtypeT Executor::GetAtomicDType() const
{
    return atomicDType_;
}
} // namespace npuchk
