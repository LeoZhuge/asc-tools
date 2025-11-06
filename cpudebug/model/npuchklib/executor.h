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
 * \file executor.h
 * \brief
 */
#ifndef ASCENDC_NPUCHK_EXECUTOR_H
#define ASCENDC_NPUCHK_EXECUTOR_H

#include "npuchk.h"
#include "engine.h"

namespace npuchk {
class Executor {
public:
    Executor();
    void EnExcutor();
    void ExecuteCode(OpInstT& inst);
    void ExecutorStat(void);
    void GMInit(int gmc, const uint64_t* gmv);
    void TBuffEvent(TbufEvT ev, uint8_t bufPos, uint64_t addr, uint64_t len);
    void SetAtomic(DmaDtypeT type) const;
    DmaDtypeT GetAtomicDType() const;
    void GMChkMemFree() const;

private:
    pipe_t GetExecPipe(OpInstT& inst) const;
    pipe_t GetEventPipe(OpInstT& inst) const;
    pipe_t GetDmaPipe(OpInstT& inst) const;
    void EngineInit(void);
    void ProcessCode(Engine* eng, pipe_t pipe);
    void PipeActive(pipe_t pipe);
    void PipeInActive(pipe_t pipe);
    Engine* GetActiveEng(void);
    void InitArgShareMem(GMShareMemT *gmShareMem, uint64_t addr, uint64_t usrSize) const;
    void GMChkMemInit() const;

    std::vector<Engine> engines_;
    std::vector<DataT> gmaddrs_;
    uint32_t engmask_;
    uint32_t codes_ = 0;
    static DmaDtypeT atomicDType_;
    bool enExecute_ = false;
};

void ExecutorStart(void);
void ExecutorStop(void);
Executor& NpuchkExecutor(void);
} // namespace npuchk
#endif // ASCENDC_NPUCHK_EXECUTOR_H
