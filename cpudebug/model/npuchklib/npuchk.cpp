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
 * \file npuchk.cpp
 * \brief
 */
#include <iostream>
#include <fstream>
#include <sstream>
#include <unistd.h>
#include <sys/stat.h>
#include <limits.h>
#include "executor.h"
#include "mem_check_manager.h"
#include "npucheck_common.h"
#include "npuchk.h"

namespace npuchk {
static std::ofstream g_npuchkStream = std::ofstream("/dev/null");
static const char *g_pipeName[] = {"S", "V", "M", "MTE1", "MTE2", "MTE3", "ALL", "MTE4", "MTE5", "V2", "FIX"};
static const char *g_memType[] = {"GM", "UB", "L1", "L0A", "L0B", "L0C", "BIAS", "FIXBUF", "SMASK", "MAX"};
const uint64_t GM_DEF_SIZE = 1024 * 1024 * 1024;
GMShareMemT *g_gmShareMem = nullptr;
static bool g_enInterriptExit = false;

const char* MemTypeName(int type)
{
    return g_memType[type];
}

const char* PipeName(int pipe)
{
    return g_pipeName[pipe];
}

std::ofstream& GetNpuchkStream(void)
{
    return g_npuchkStream;
}

bool GetInterruptExit(void)
{
    return g_enInterriptExit;
}

void AscendCKernelBegin(const char* kernName, int argn, uint64_t* argv)
{
    (void)(kernName);
    ExecutorStart();
    MemCheStart();
    NpuchkExecutor().GMInit(argn, argv);
}

void AscendCKernelEnd(const char* kernName, int argn, uint64_t* argv)
{
    (void)(argn);
    (void)(argv);
    (void)(kernName);
    NpuchkExecutor().GMChkMemFree();
}

void AscendCEnInterruptExit()
{
    g_enInterriptExit = true;
}

void AscendCBlockEnd(int blkidx, const char* kernName, int argn, const uint64_t* argv)
{
    g_enInterriptExit = false;
    (void)(argv);
    (void)(argn);
    ExecutorStop();
    if (g_npuchkStream.is_open()) {
        g_npuchkStream.close();
    }
    std::ostringstream filess;
    if (getenv("TIK_ICPU_LOG_DIR") != nullptr) {
        filess << getenv("TIK_ICPU_LOG_DIR") << "/";
    }
    std::string pathName = "npuchk";
    filess << pathName << "/";
    filess << kernName << "_" << blkidx << "_" << sub_block_idx << "_" << g_strCoreType << "_npuchk" << ".log";
    if (access(filess.str().c_str(), F_OK) != 0) {
        return;
    }
    int ret = chmod(filess.str().c_str(), S_IRUSR);
    if (ret != 0) {
        std::cout << "chmod npuchk file failed" << std::endl;
    }
}

void AscendCBlockBegin(int blkidx, const char* kernName, int argn, const uint64_t* argv)
{
    (void)(argn);
    (void)(argv);
    g_strCoreType = (g_coreType == 0) ? "mix" : (g_coreType == 1 ? "cub" : "vec");
    std::ostringstream oss;
    if (g_npuchkStream.is_open()) {
        g_npuchkStream.close();
    }
    char* logPath = getenv("TIK_ICPU_LOG_DIR");
    if (logPath != nullptr) {
        char resolvedPath[PATH_MAX] = { 0 };
        if (realpath(logPath, resolvedPath) == nullptr) {
            std::cout << "warn: realpath return nullptr" << std::endl;
            return;
        }
        oss << resolvedPath << "/";
    }
    std::string pathName = "npuchk";
    // check if exist
    if (access(pathName.c_str(), F_OK) != 0) {
        int status = mkdir(pathName.c_str(), S_IRWXU | S_IRGRP); // 740
        if (status != 0) {
            return;
        }
    }

    oss << pathName << "/";
    oss << kernName << "_" << blkidx << "_" << sub_block_idx << "_" << g_strCoreType << "_npuchk" << ".log";
    g_npuchkStream = std::ofstream(oss.str());
    GetMemCheckManager().EnMemCheck();
}

void AscendCQueCreate(uint8_t srcQuePos, uint8_t dstQuePos, uint8_t depth)
{
    (void)(srcQuePos);
    (void)(dstQuePos);
    (void)(depth);
}

void AscendCBufAlloc(uint8_t quePos, uint8_t bufPos, uint64_t addr, uint64_t len)
{
    // quePos is hardware like ub, bufPos is que type like vincin
    NpuchkExecutor().TBuffEvent(TBUF_EV_ALLOC, bufPos, addr, static_cast<uint64_t>(len));
    GetMemCheckManager().CreateMemRecord(addr, quePos, len, bufPos, QueOperator::ALLOC);
}

void AscendCBufFree(uint8_t quePos, uint8_t bufPos, uint64_t addr, uint64_t len)
{
    NpuchkExecutor().TBuffEvent(TBUF_EV_FREE, bufPos, addr, static_cast<uint64_t>(len));
    GetMemCheckManager().AddMemRecord(addr, quePos, bufPos, len, QueOperator::FREE);
}

void AscendCBufAbsAddr(uint8_t hardware, uint64_t addr, uint64_t len)
{
    NpuchkExecutor().TBuffEvent(TBUF_EV_ABS_ADDR, hardware, addr, len);
}

void set_atomic_s32()
{
    NpuchkExecutor().SetAtomic(DMA_DT_S32);
}

void set_atomic_s16()
{
    NpuchkExecutor().SetAtomic(DMA_DT_S16);
}

void set_atomic_f16()
{
    NpuchkExecutor().SetAtomic(DMA_DT_F16);
}

void set_atomic_bf16()
{
    NpuchkExecutor().SetAtomic(DMA_DT_B16);
}

void set_atomic_s8()
{
    NpuchkExecutor().SetAtomic(DMA_DT_S8);
}

void set_atomic_none()
{
    NpuchkExecutor().SetAtomic(DMA_DT_MAX);
}

void set_atomic_f32()
{
    NpuchkExecutor().SetAtomic(DMA_DT_F32);
}

void AscendCBufInit(uint8_t bufPos, uint8_t type, uint8_t num, uint64_t addr, uint64_t len)
{
    auto event = TBUF_EV_PERS;
    if (type == 0) {
        event = TBUF_EV_INIT;
    }
    for (auto i = 0; i < num; i++) {
        NpuchkExecutor().TBuffEvent(event, bufPos, addr + i * len, static_cast<uint64_t>(len));
    }
    GetMemCheckManager().InitMemRecord(addr, len, bufPos);
}

void AscendCBufEnque(uint8_t srcQuePos, uint8_t dstQuePos, uint8_t bufPos, uint64_t addr)
{
    // len in enque is meaningless
    (void)(srcQuePos);
    (void)(dstQuePos);
    GetMemCheckManager().AddMemRecord(addr, GetPhyType(static_cast<TbufPosT>(bufPos)), bufPos, 0, QueOperator::ENQUE);
}

void AscendCBufDeque(uint8_t srcQuePos, uint8_t dstQuePos, uint8_t bufPos, uint64_t addr)
{
    (void)(srcQuePos);
    (void)(dstQuePos);
    GetMemCheckManager().AddMemRecord(addr, GetPhyType(static_cast<TbufPosT>(bufPos)), bufPos, 0, QueOperator::DEQUE);
}

void AscendCBufGet(uint8_t quePos, uint8_t bufPos, uint64_t addr, uint64_t len)
{
    NpuchkExecutor().TBuffEvent(TBUF_EV_ALLOC, quePos, addr, static_cast<uint64_t>(len));
    GetMemCheckManager().CreateMemRecord(addr, bufPos, len, quePos, QueOperator::ALLOC);
}

DmaDtypeT GetAtomicDType(void)
{
    return NpuchkExecutor().GetAtomicDType();
}

void AscendCTBufPoolInit(uint8_t bufPos, uint64_t addr, uint64_t len, uint64_t tbufPoolHandle)
{
    GetMemCheckManager().RecordTBufPool(
        addr, len, static_cast<TbufPosT>(bufPos), GetPhyType(static_cast<TbufPosT>(bufPos)), tbufPoolHandle);
}

void AscendCUpdateTbufPoolStatus(uint64_t tbufPoolHandle, bool isReset)
{
    GetMemCheckManager().UpdatePoolStatus(tbufPoolHandle, isReset);
}

void AscendCRecordPoolHierarchy(uint64_t pre, uint64_t back)
{
    GetMemCheckManager().RecordPoolHierarchy(pre, back);
}

void AscendCTBufPoolResetCheck(uint8_t bufPos, uint64_t addr, uint64_t len, uint64_t tbufPoolHandle)
{
    GetMemCheckManager().CheckReset(bufPos, addr, len, tbufPoolHandle);
}
} // namespace npuchk
