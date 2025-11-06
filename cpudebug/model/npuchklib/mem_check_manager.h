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
 * \file mem_check_manager.h
 * \brief
 */
#ifndef ASCENDC_NPUCHK_MEM_CHECK_MANAGER_H
#define ASCENDC_NPUCHK_MEM_CHECK_MANAGER_H

#include <string>
#include <map>
#include <set>
#include "npuchk.h"
#include "block_mem_check.h"

namespace npuchk {
class MemCheckManager {
public:
    MemCheckManager() = default;
    bool InitMemRecord(uint64_t addr,  uint32_t len, uint8_t quePos);
    bool CreateMemRecord(uint64_t addr, uint8_t bufPos, uint32_t len, uint8_t quePos, QueOperator opType);
    void AddMemRecord(uint64_t addr, uint8_t bufPos, uint8_t quePos, uint32_t len, QueOperator opType);
    void RecordTBufPool(uint64_t addr, uint64_t len, TbufPosT bufPos, ThardwareT quePos, uint64_t tbufPoolHandle);
    void UpdatePoolStatus(uint64_t tbufPoolHandle, bool isReset);
    void RecordPoolHierarchy(uint64_t pre, uint64_t back);
    void CheckReset(uint8_t bufPos, uint64_t addr, uint64_t len, uint64_t tbufPoolHandle);
    void EnMemCheck();
private:
    std::map<ThardwareT, std::map<uint64_t, BlockMemCheck>> memRecords_; // key is bufPos
    std::vector<TbufT> initMemInfo_;
    std::map<uint64_t, TbufPoolT> poolRecords_; // key is address of tbufPoolImpl;
    std::map<uint64_t, std::set<uint64_t>> poolHierarchyRecords_;
    bool enMemCheck_ = false;
};

MemCheckManager& GetMemCheckManager(void);
void MemCheStart(void);
} // namespace npuchk
#endif // ASCENDC_NPUCHK_MEM_CHECK_MANAGER_H
