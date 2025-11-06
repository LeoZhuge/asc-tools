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
 * \file block_mem_record.h
 * \brief
 */
#include "npuchk.h"
#include "npucheck_common.h"
#include "block_mem_check.h"

namespace npuchk {
static std::string g_opName[] = {"INIT",
    "ALLOC",
    "DATACOPY",
    "ENQUE",
    "DEQUE",
    "OPVEC",
    "GET",
    "FREE"};

uint64_t BlockMemCheck::GetBlockMemAddr()
{
    return this->queInfo_.addr;
}

uint64_t BlockMemCheck::GetBlockMemLen()
{
    return this->queInfo_.len;
}

BlockMemCheck::BlockMemCheck(uint64_t addr, uint8_t bufPos, uint32_t len, uint8_t quePos, QueOperator opType)
{
    if (quePos >= static_cast<uint8_t>(TbufPosT::TBUF_MAX) || bufPos >= static_cast<uint8_t>(ThardwareT::MAX)) {
        GetNpuchkStream() << "[BLOCKMEMCHK] invalid input quePos: " << quePos << "bufPos: " << bufPos << std::endl;
        return;
    }
    this->queInfo_ = { addr, len, static_cast<TbufPosT>(quePos), static_cast<ThardwareT>(bufPos)};
    this->hisQueOps_.push_back(opType);
    this->opCheckFuncMap_ = {
        { TBUF_VECIN, CheckVecIn },
        { TBUF_VECOUT, CheckVecOut },
        { TBUF_VECCALC, CheckVecCalc } };
}

OpCheckFunc BlockMemCheck::GetCheckFunc(TbufPosT bufPos)
{
    const auto opCheckFunc = this->opCheckFuncMap_.find(bufPos);
    if (opCheckFunc == this->opCheckFuncMap_.cend()) {
        return nullptr;
    }
    return opCheckFunc->second;
}

bool BlockMemCheck::BlockMemOpCheck(QueOperator opType)
{
    // 过滤重复的DATACOPY和OPVEC
    if (hisQueOps_.empty() || (opType != DATACOPY && opType != OPVEC)) {
        hisQueOps_.push_back(opType);
    }
    if ((opType == DATACOPY || opType == OPVEC) &&
         std::find(hisQueOps_.cbegin(), hisQueOps_.cend(), opType) == hisQueOps_.cend()) {
        hisQueOps_.push_back(opType);
    }
    auto opCheckFunc = GetCheckFunc(queInfo_.pos);
    if (opCheckFunc == nullptr) {
        GetNpuchkStream() << "[BLOCKMEMCHK]Check func is null, quepos: "
            << this->queInfo_.pos <<" queInfo_ Op: " << opType << std::endl;
        return false;
    }
    return (opCheckFunc)(this->hisQueOps_);
}

std::string BlockMemCheck::GetOpsVecString(const std::vector<QueOperator> &hisOps)
{
    std::string opVecStr = "";
    for (auto hisOp : hisOps) {
        opVecStr += g_opName[static_cast<uint8_t>(hisOp)];
        opVecStr += "--";
    }
    return opVecStr;
}

bool BlockMemCheck::MatchNormalForm(const std::vector<QueOperator> &hisOps, const std::vector<QueOperator> &normalForm)
{
    if (hisOps.size() > normalForm.size() || hisOps.empty()) {
        return false;
    }
    size_t index = hisOps.size() - 1;
    if (hisOps[index] != normalForm[index]) {
        return false;
    }
    return true;
}

bool BlockMemCheck::CheckVecIn(const std::vector<QueOperator> &hisOps)
{
    const static std::vector<QueOperator> vecInNormForm = {ALLOC, DATACOPY, ENQUE, DEQUE, OPVEC, FREE};
    if (!MatchNormalForm(hisOps, vecInNormForm)) {
        std::ostringstream errorDesc;
        errorDesc << "[Buffer Check] [ErrorBuffer2] VecIn Operation inconsistent with the paradigm:" <<
            GetOpsVecString(hisOps) << " " << GetOpsVecString(vecInNormForm) << std::endl;
        NpuCheckErrorMsgProcess("ErrorBuffer2", errorDesc, true, false);
        return false;
    }
    return true;
}

bool BlockMemCheck::CheckVecOut(const std::vector<QueOperator> &hisOps)
{
    const static std::vector<QueOperator> vecOutNormForm = {ALLOC, OPVEC, ENQUE, DEQUE, DATACOPY, FREE};
    if (!MatchNormalForm(hisOps, vecOutNormForm)) {
        std::ostringstream errorDesc;
        errorDesc << "[Buffer Check] [ErrorBuffer2] VecOut Operation inconsistent with the paradigm:" <<
            GetOpsVecString(hisOps) << " " << GetOpsVecString(vecOutNormForm) << std::endl;
        NpuCheckErrorMsgProcess("ErrorBuffer2", errorDesc,  true, false);
        return false;
    }
    return true;
}

bool BlockMemCheck::CheckVecCalc(const std::vector<QueOperator> &hisOps)
{
    const static std::vector<QueOperator> vecCalcNormFormV = {ALLOC, OPVEC, DATACOPY, FREE};
    const static std::vector<QueOperator> vecCalcNormFormD = {ALLOC, DATACOPY, OPVEC, FREE};
    if (!(MatchNormalForm(hisOps, vecCalcNormFormV) || MatchNormalForm(hisOps, vecCalcNormFormD))) {
        std::ostringstream errorDesc;
        errorDesc << "[Buffer Check] [ErrorBuffer2] VecCalc Operation inconsistent with the paradigm:" <<
            GetOpsVecString(hisOps) << " " << GetOpsVecString(vecCalcNormFormV) << " " <<
            GetOpsVecString(vecCalcNormFormD) << std::endl;
        NpuCheckErrorMsgProcess("ErrorBuffer2", errorDesc,  true, false);
        return false;
    }
    return true;
}
} // namespace npuchk