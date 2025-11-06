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
 * \file npuchk.h
 * \brief
 */
#ifndef ASCENDC_NPUCHK_ROOT_H
#define ASCENDC_NPUCHK_ROOT_H

#include <cstdint>
#include <vector>
#include <fstream>
#include "securec.h"
#include "stub_def.h"
#include "stub_fun.h"

namespace npuchk {
extern const uint64_t GM_DEF_SIZE;

typedef enum {
    DT_SIZE_L0C = 0,
    DT_SIZE_L0A = 1,
    DT_SIZE_L0B = 2,
    DT_SIZE_MAX = 3
} DtypeSizeT;

typedef enum {
    DMA_MT_OUT = 0,
    DMA_MT_UB,
    DMA_MT_L1,
    DMA_MT_L0A,
    DMA_MT_L0B,
    DMA_MT_L0C,
    DMA_MT_BIAS,
    DMA_MT_BT = DMA_MT_BIAS,
    DMA_MT_FIXBUF,
    DMA_MT_FB = DMA_MT_FIXBUF,
    DMA_MT_SMASK,
    DMA_MT_MAX
} DmaMtypeT;

typedef enum {
    TBUF_GM,
    TBUF_A1, // 1
    TBUF_A2, // 2
    TBUF_B1, // 3
    TBUF_B2, // 4
    TBUF_C1, // 5
    TBUF_C2, // 6
    TBUF_CO1, // 7
    TBUF_CO2, // 8
    TBUF_VECIN,
    TBUF_VECOUT,
    TBUF_VECCALC,
    TBUF_LCM = TBUF_VECCALC,
    TBUF_SPM,
    TBUF_SHM = TBUF_SPM,
    TBUF_MAX,
} TbufPosT;

typedef enum {
    GM,
    UB,
    L1,
    L0A,
    L0B,
    L0C,
    BIAS,
    FIXBUF, // 7
    MAX
} ThardwareT;

typedef enum {
    TBUF_EV_ALLOC = 0,
    TBUF_EV_FREE,
    TBUF_EV_PERS,
    TBUF_EV_INIT,
    TBUF_EV_MAX,
    TBUF_EV_ABS_ADDR
} TbufEvT;

typedef enum {
    DMA_DT_B4 = 0,
    DMA_DT_U8,
    DMA_DT_S8,
    DMA_DT_B8,
    DMA_DT_F16,
    DMA_DT_B16,
    DMA_DT_S16,
    DMA_DT_F32,
    DMA_DT_B32,
    DMA_DT_S32,
    DMA_DT_MAX
} DmaDtypeT;

typedef enum {
    OP_VAR_REG = 0,
    OP_VAR_REGM,
    OP_VAR_IMM,
    OP_VAR_MAX
} OpVtypeT;

typedef enum {
    OP_DMA = 0,
    OP_VEC,
    OP_CUBE,
    OP_SETFLAG,
    OP_WAITFLAG,
    OP_BAR,
    OP_MASK,
    OP_MAX
} OpTypeT;

typedef enum {
    BUF_INIT = 0,
    BUF_ALLOC,
    BUF_FREE,
    BUF_MAX
} BufStatT;

typedef enum {
    INIT = 0,
    ALLOC,
    DATACOPY,
    ENQUE,
    DEQUE,
    OPVEC,
    GET,
    FREE
} QueOperator;

typedef enum {
    DSTAT_NONE = 0,
    DSTAT_READ,
    DSTAT_WRITE
} DataStatT;

typedef struct {
    DmaMtypeT src;
    DmaMtypeT dst;
    DmaDtypeT dtype;
} DmaInfoT;

typedef struct {
    OpVtypeT vtype;
    uint64_t value;
} OpVarT;

typedef struct {
    uint32_t burst;
    uint32_t srcgap;
    uint32_t dstgap;
    pipe_t pipe;
} DmaConfigT;

typedef struct {
    uint64_t addr;
    uint64_t len;
    DmaMtypeT type;
    DataStatT stat;
} DataT;

typedef struct {
    uint64_t addr;
    uint64_t len;
    TbufPosT pos;
    ThardwareT hardWare;
} TbufT;

typedef struct {
    uint64_t addr;
    uint64_t len;
    TbufPosT pos;
    ThardwareT hardWare;
    uint64_t tbufPoolHandle;
    bool isReset = true;
} TbufPoolT;

typedef struct {
    pipe_t src;
    pipe_t dst;
    event_t event;
} PipeEventT;

typedef struct {
    const char* opname;
    uint32_t opcode;
    uint32_t dtSize[DT_SIZE_MAX];
    OpTypeT optype;
    DmaInfoT dmainfo;
    DmaConfigT dmacfg;
    std::vector<OpVarT> opvars;
    uint32_t srcTypeSize;
    uint32_t dstTypeSize;
    PipeEventT flags;
} OpInstT;

typedef enum {
    MEM_CHK_IN = 0,
    MEM_CHK_RIGHT,
    MEM_CHK_RIGHT_OVER,
    MEM_CHK_LEFT,
    MEM_CHK_LEFT_OVER,
    MEM_CHK_MAX
} MemChkPos;
/******************** 下面属于GM多核踩踏相关共享内存数据结构定义 ***************************/
const uint32_t MAX_ARG_NUM = 32;
const uint32_t MAX_SHARE_MEM_FOR_ONE_ARG = 16 * 1024 * 1024;
const uint32_t MAX_MEM_NUM = 690000; // (MAX_SHARE_MEM_FOR_ONE_ARG - 32) / sizeof(DataMemT)

using DataMemT = struct DataMemT {    // 单个数据对应的写内存信息
    uint64_t addr;  // 该数据段的起始地址
    uint64_t len;   // 该数据段的长度
    int64_t blkIdx;  // 操作该数据段的核idx
    uint32_t reserved;
};

using ArgShareMemT =  struct ArgShareMemT {       // 每个参数对应gm信息
    uint64_t addr;     // 某参数gm地址起始地址
    uint64_t len;      // 某参数gm内存长度
    uint64_t dataNum;  // 该参数中记录的数据个数
    DataMemT dataMemArry[MAX_MEM_NUM];   // 该参数最多可记录的数据的数组
};

using GMShareMemT =  struct GMShareMemT {       // 所有参数gm信息
    bool idle;  // 当前共享内存是否空闲（锁）
    uint32_t paramNum;    // 实际参数个数
    ArgShareMemT shareMemArry[MAX_ARG_NUM];   // 最大参数个数个的数组，管理每个参数上的内存块
};
/******************** 上面属于GM多核踩踏相关共享内存数据结构定义 ***************************/

const char* MemTypeName(int type);
const char* PipeName(int pipe);
std::ofstream& GetNpuchkStream(void);
bool GetInterruptExit(void);
bool GetGMChkReWriteFlag();
DmaDtypeT GetAtomicDType(void);
} // namespace npuchk
#endif // ASCENDC_NPUCHK_ROOT_H
