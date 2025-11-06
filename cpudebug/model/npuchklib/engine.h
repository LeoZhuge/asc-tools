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
 * \file engine.h
 * \brief
 */
#ifndef ASCENDC_NPUCHK_ENGINE_H
#define ASCENDC_NPUCHK_ENGINE_H
#include <iostream>
#include "npuchk.h"

namespace npuchk {
#define CUBE_SIZE_M(cfg) ((cfg) & ((1 << 12) - 1))
#define CUBE_SIZE_K(cfg) CUBE_SIZE_M(cfg >> 12)
#define CUBE_SIZE_N(cfg) CUBE_SIZE_M(cfg >> 24)

const uint32_t PRINT_CODE_LEN = 10;
const uint32_t VEC_BLK_LEN = 32;
const uint32_t UB_SIZE = 256 * 1024;
const uint32_t L0A_SIZE = 64 * 1024;
const uint32_t L0B_SIZE = 64 * 1024;
const uint32_t L0C_SIZE = 256 * 1024;
const uint32_t L1_SIZE = 1024 * 1024;

extern GMShareMemT *g_gmShareMem;

typedef enum {
    MATCH_WHOLE = 0,
    MATCH_PARTIAL,
    MATCH_NONE
} DataMatchT;

struct CalcParams {
    uint64_t repeat = 0;
    uint64_t dstBlkStr = 0;
    uint64_t srcBlKStrs[2] = {0};
    uint64_t dstRptStr = 0;
    uint64_t srcRptStrs[2] = {0};
    uint64_t dstBlkOff = 0;
    uint64_t srcBlkOff[2] = {0};
    uint64_t dstRepOff = 0;
    uint64_t srcRepOff[2] = {0};
    uint64_t regm = 0;
    uint64_t dstAddr = 0;
    uint64_t srcAddrs[2] = {0};
    uint64_t strUintCtrl = 0;
    uint64_t repUpdCtrl = 0;
};

struct VectorMask {
    uint64_t calCount = 0;
    bool visit = false;
};

class Engine {
public:
    Engine(const char* name, pipe_t type)
        : name_(name),
          type_(type),
          pc_(0),
          evset_({ static_cast<pipe_t>(0), static_cast<pipe_t>(0), static_cast<event_t>(0) }),
          cpuBufferAddr_ { 0, 0, 0, 0, 0, 0, 0, 0, 0 } {};
    void Execute(void);
    void RecvInst(const OpInstT& inst);
    void RecvEvent(PipeEventT& event);
    void RecvData(std::vector<DataT>& data);
    bool GetSendEvent(PipeEventT& ev);
    bool GetWaitedEvent(std::vector<PipeEventT>& evs);
    void EventHasBeenRead(PipeEventT& ev);
    void DataSync(void);
    void GetSyncData(pipe_t to, std::vector<DataT>& data);
    void TBuffEvent(TbufEvT ev, uint8_t bufPos, uint64_t addr, uint64_t len);
    std::string GetPipeName(void) const;
    pipe_t GetPipeID(void) const;
    void EngineStat(void);
    void GetBackTrace(std::ostringstream &traceString) const;

private:
    void DataMerge(std::vector<DataT>& main, DataT& added) const;
    void DataWrite(std::vector<DataT>& data, bool writeChk = true);
    void DataWriteCheck(std::vector<DataT>& data, bool writeChk = true);
    void DataRead(std::vector<DataT>& data, bool readChk = true);
    void DataMarkRead(DataT& data);
    void DataMergeAll(OpInstT& inst, CalcParams& repeatParams, std::vector<DataT>& wrData,
        std::vector<DataT>& rdData);
    void DataMergeAllOnceAll(OpInstT& inst, CalcParams& repeatParams, std::vector<DataT>& wrData,
    std::vector<DataT>& rdData);
    DataMatchT DataInQue(std::vector<DataT>& dque, DataT& chked, DataT& match);
    void ProcessDma(OpInstT& inst);
    void ProcessFlag(OpInstT& inst);
    void ProcessMask(OpInstT& inst);
    void ProcessBar(OpInstT& inst);
    void ProcessCube(OpInstT& inst);
    void ProcessVec(OpInstT& inst);
    DataMatchT TBuffFind(DataT& chked, TbufT& match);
    void TBuffStat(void);
    void ChkMultiCoreConflict(const std::vector<DataT> &data) const;
    void ScanShareMem(const std::vector<DataT> &data) const;
    bool ChkDataInRange(uint64_t addr, uint64_t len, const DataT &data) const;
    void ChkDataInArry(DataMemT *dataMemArry, uint64_t &dataNum, const DataT &data, int64_t glbBlkIdx,
        uint32_t argIdx) const;
    std::string ParseBlockIdx(int64_t glbBlkIdx) const;
    int64_t GetCurBlockIdx() const;
    void UB2GMCopyPad(const OpInstT &inst, std::vector<DataT> &rdData, std::vector<DataT> &wrData) const;
    void PcCheck(void) const;
    void RecvdFlagCheck(void) const;
    void SendFlagCheck(void) const;
    void TbuffStatCheck(void);
    std::string name_;
    pipe_t type_;
    std::vector<OpInstT> codes_;
    uint32_t pc_;
    std::vector<DataT> syncque_;
    std::vector<DataT> pendque_;
    std::vector<DataT> readque_;
    std::vector<DataT> wroteque_;
    std::vector<TbufT> tbufque_;
    std::vector<TbufT> tpersque_;
    std::vector<TbufT> tinitque_;
    std::vector<PipeEventT> evrecvd_;
    std::vector<PipeEventT> evpend_;
    std::vector<PipeEventT> evsend_;
    std::vector<PipeEventT> evwaited_;
    VectorMask vectorMask_;
    PipeEventT evset_;
    bool hassetflag_ = false;
    const uint64_t bufferSize_[DMA_MT_MAX] = {0, UB_SIZE, L1_SIZE, L0A_SIZE, L0B_SIZE, L0C_SIZE, 0};
    uint32_t validlength_ = 128;
    uint64_t cpuBufferAddr_[DMA_MT_MAX];
    bool chkblk_ = false;
    const std::map<TbufEvT, std::string> eventMap = {
        { TBUF_EV_ALLOC, "ALLOC" },
        { TBUF_EV_FREE, "FREE" },
        { TBUF_EV_PERS, "PERSISTENT" },
        { TBUF_EV_ABS_ADDR, "ABS_ADDR" },
    };
};
} // namespace npuchk
#endif // ASCENDC_NPUCHK_ENGINE_H
