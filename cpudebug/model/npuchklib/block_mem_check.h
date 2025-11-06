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
 * \file block_mem_check.h
 * \brief
 */
#ifndef ASCENDC_NPUCHK_BLOCK_MEM_CHECK_H
#define ASCENDC_NPUCHK_BLOCK_MEM_CHECK_H

#include <functional>
#include <string>
#include "npuchk.h"

namespace npuchk {
using OpCheckFunc = std::function<bool(const std::vector<QueOperator> &)>;
class BlockMemCheck {
public:
    BlockMemCheck(uint64_t addr, uint8_t bufPos, uint32_t len, uint8_t quePos, QueOperator opType);
    BlockMemCheck() = default;
    ~BlockMemCheck() = default;
    bool BlockMemOpCheck(QueOperator opType);
    uint64_t GetBlockMemAddr();
    uint64_t GetBlockMemLen();

private:
    OpCheckFunc GetCheckFunc(TbufPosT bufPos);
    static std::string GetOpsVecString(const std::vector<QueOperator> &hisOps);
    static bool MatchNormalForm(const std::vector<QueOperator> &hisOps, const std::vector<QueOperator> &normalForm);
    static bool CheckVecIn(const std::vector<QueOperator> &hisOps);
    static bool CheckVecOut(const std::vector<QueOperator> &hisOps);
    static bool CheckVecCalc(const std::vector<QueOperator> &hisOps);

    TbufT queInfo_;
    std::vector<QueOperator> hisQueOps_;
    std::map<TbufPosT, OpCheckFunc> opCheckFuncMap_;
};
} // namespace npuchk
#endif // ASCENDC_NPUCHK_BLOCK_MEM_CHECK_H
