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
 * \file npucheck_common.cpp
 * \brief
 */
#include <fstream>
#include <string>
#include <execinfo.h>
#include <csignal>
#include "npuchk.h"
#include "npucheck_common.h"

namespace npuchk {

static std::map<std::string, std::string>ERR_DECT = {
    {"ErrorRead1", "非法内存读取数据: 整段内存未经过AscendC框架的alloc_buf申请或者已free"},
    {"ErrorRead2", "[可疑问题]读取无效数据：读取的内存部分/全部从未被写过，读取的数据可能是无效数据"},
    {"ErrorRead3", "读取越界, 长度超出经AscendC框架的alloc_buf申请实际有效的数据(开始/结尾)"},
    {"ErrorRead4", "读取地址非32字节对齐"},
    {"ErrorWrite1", "非法内存写入数据: 未经过AscendC框架的alloc_buf申请过或者已经free了"},
    {"ErrorWrite2", "写入越界, 长度超出经AscendC框架的alloc_buf申请实际有效的数据(开始/结尾)"},
    {"ErrorWrite3", "[可疑问题]重复写入，前一次写入的内存没有被读取走，重复写入"},
    {"ErrorWrite4", "写入地址非32字节对齐"},
    {"ErrorSync1", "写入存在同步问题, pipe内缺少pipe barrier/pipe间缺少set/wait"},
    {"ErrorSync2", "读取存在同步问题, pipe内缺少pipe barrier/pipe间缺少set/wait"},
    {"ErrorSync3", "set/wait使用不配对, 缺少set或者wait"},
    {"ErrorSync4", "出现set/wait的eventID重复, 比如mte2: set0/set0, vector: wait0/wait0"},
    {"ErrorLeak", "内存泄露，存在申请内存未释放问题，详细见*_npuchk.log日志分析"},
    {"ErrorFree", "内存重复释放，调用free_buf释放过，再次调用free_buf"},
    {"ErrorBuffer1", "tensor的que类型与初始化时不一致"},
    {"ErrorBuffer2", "VECIN/VECOUT/VECCALC的操作不合规"},
    {"ErrorBuffer0", "tensor内存未使用Ascendc框架的bufInit"},
    {"ErrorBuffer3", "tensor的操作内存不合法, 可能原因: 内存未alloc/内存越界"},
    {"ErrorBuffer4", "ButPool资源池未使用Ascendc框架的InitBufPool接口初始化"}
};

void GetBackTrace(std::ostringstream &traceString)
{
    traceString.str("");
    traceString << "##### BackTrace #####" << std::endl;
    constexpr int size = 32;
    void* buf[size];
    int stackNum = backtrace(buf, size);
    char** stackStr = backtrace_symbols(buf, stackNum);
    if (stackStr == nullptr) {
        GetNpuchkStream() << "ERROR: No stack is obtained." << std::endl;
        raise(SIGABRT);
    }

    for (int i = 0; i < stackNum; i++) {
        traceString << "  " << stackStr[i] << std::endl;
    }
    GetNpuchkStream() << traceString.str() << std::endl;
    free(stackStr);
}

MemChkPos CheckMemPosition(uint64_t addr, uint32_t len, uint64_t addrGd, uint32_t lenGd)
{
    MemChkPos checkRet = MemChkPos::MEM_CHK_MAX; // invalid
    if (addr >= addrGd && (addr + len) <= (addrGd + lenGd)) {
        checkRet = MemChkPos::MEM_CHK_IN; // in
    } else if (addr >= addrGd && addr <= (addrGd + lenGd) && (addr + len) > (addrGd + lenGd)) {
        checkRet = MemChkPos::MEM_CHK_RIGHT_OVER; // ringh_over
    } else if (addr > (addrGd + lenGd)) {
        checkRet = MemChkPos::MEM_CHK_RIGHT; // right_nor
    } else if (addr < addrGd && (addr + len) >= addrGd) {
        checkRet = MemChkPos::MEM_CHK_LEFT_OVER; // left_over
    } else if ((addr + len) < (addrGd)) {
        checkRet = MemChkPos::MEM_CHK_LEFT; // left_nor
    }
    return checkRet;
}

ThardwareT GetPhyType(TbufPosT pos)
{
    ThardwareT hard = ThardwareT::UB;
    if (pos == TbufPosT::TBUF_GM) {
        hard = ThardwareT::GM;
    } else if (pos == TbufPosT::TBUF_A1) {
        hard = ThardwareT::L1;
    } else if (pos == TbufPosT::TBUF_A2) {
        hard = ThardwareT::L0A;
    } else if (pos == TbufPosT::TBUF_B1) {
        hard = ThardwareT::L1;
    } else if (pos == TbufPosT::TBUF_B2) {
        hard = ThardwareT::L0B;
#if defined(__NPU_ARCH__) && ((__NPU_ARCH__ == 1001) || (__NPU_ARCH__ == 2002))
    } else if (pos == TbufPosT::TBUF_C1) {
        hard = ThardwareT::UB;
    } else if (pos == TbufPosT::TBUF_C2) {
        hard = ThardwareT::L0C;
    } else if (pos == TbufPosT::TBUF_CO2) {
        hard = ThardwareT::UB;
#elif defined(__NPU_ARCH__) && (__NPU_ARCH__ == 2201)
    } else if (pos == TbufPosT::TBUF_C1) {
        hard = ThardwareT::L1;
    } else if (pos == TbufPosT::TBUF_C2) {
        hard = ThardwareT::BIAS;
    } else if (pos == TbufPosT::TBUF_CO2) {
        hard = ThardwareT::GM;
#endif
    } else if (pos == TbufPosT::TBUF_CO1) {
        hard = ThardwareT::L0C;
    } else if ((pos == TbufPosT::TBUF_SHM) || (pos == TbufPosT::TBUF_SPM)) {
        hard = ThardwareT::L1;
    }
    return hard;
}

void ThrowExceptionWithErrorNum(std::string errorNum, std::string errorDesc)
{
    std::string errInstruction = "";
    if (ERR_DECT.count(errorNum) > 0) {
        errInstruction = "Error Desc: " +  ERR_DECT[errorNum];
    }
    throw std::logic_error(errorDesc + "\n" + errInstruction + "\n More info show in npucheck.log");
}

void NpuCheckErrorMsgProcess(std::string errorNum, std::ostringstream &errorDesc, bool showtTrace, bool throwExp)
{
    std::ostringstream traceString;
    GetNpuchkStream() << errorDesc.str();
    if (showtTrace) {
        GetBackTrace(traceString);
    }
    if (GetInterruptExit() && throwExp) {
        ThrowExceptionWithErrorNum(errorNum, errorDesc.str() + traceString.str());
    }
}
}