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
 * \file k3_pv_factory.cpp
 * \brief
 */
#include "kernel_utils.h"
#include "ascendc_log.h"
#include "k3_pv_factory.h"

namespace AscendC {
ModelFactory::ModelFactory()
{
#ifdef SPLIT_CORE_VEC
    subCoreId_ = 1;
#elif defined SPLIT_CORE_CUBE
    subCoreId_ = 0;
#endif

    coreId_ = 0;
    pv_init(0, 0, 0, nullptr, coreId_);
}

ModelFactory::~ModelFactory() {};

uint64_t ModelFactory::GetSprFMatrixB() const
{
    return sprFMatrixB_;
}

void ModelFactory::SetSprFMatrixB(uint64_t sprFMatrixB)
{
    sprFMatrixB_ = sprFMatrixB;
}

void ModelFactory::SetSprL13DSize(uint64_t sprL13DSize)
{
    sprL13DSize_ = sprL13DSize;
}

uint64_t ModelFactory::GetSprL13DSize() const
{
    return sprL13DSize_;
}

void ModelFactory::SetSprQuantPre(uint64_t sprQuantPre)
{
    sprQuantPre_ = sprQuantPre;
}

uint64_t ModelFactory::GetSprQuantPre() const
{
    return sprQuantPre_;
}

void ModelFactory::SetSprFpc(uint64_t sprFpc)
{
    sprFpc_ = sprFpc;
}

uint64_t ModelFactory::GetSprFpc() const
{
    return sprFpc_;
}

void ModelFactory::SetSprNdPara(uint64_t sprNdPara)
{
    sprNdPara_ = sprNdPara;
}

uint64_t ModelFactory::GetSprNdPara() const
{
    return sprNdPara_;
}

void ModelFactory::SetUnzipSrcLen(uint32_t unzipSrcLen)
{
    unzipSrclength_.push_back(unzipSrcLen);
}
uint32_t ModelFactory::GetUnzipSrcLen()
{
    uint32_t compressedLength = unzipSrclength_.front();
    unzipSrclength_.erase(unzipSrclength_.begin());
    return compressedLength;
}


void ModelFactory::SetSubCoreId(uint32_t subCoreId)
{
    subCoreId_ = subCoreId;
}

int32_t ModelFactory::SetGPRRegister(uint64_t registerName, uint64_t value) const
{
    bool ret =
        pv_reg_write(0, static_cast<uint32_t>(registerName), reinterpret_cast<uint8_t*>(&value), subCoreId_, coreId_);
    return static_cast<int32_t>(!ret);
}

int32_t ModelFactory::SetSPRRegister(const char* registerName, uint64_t value) const
{
    std::string regisName(registerName);
    auto iter = GlobalPvParams::Instance().sprMap.find(regisName);
    if (iter == GlobalPvParams::Instance().sprMap.end()) {
        return 1;
    }
    uint32_t regId = iter->second;
    bool ret = pv_reg_write(1, regId, reinterpret_cast<uint8_t*>(&value), subCoreId_, coreId_);

    return static_cast<int32_t>(!ret);
}

int32_t ModelFactory::GetSPRRegister(const char* registerName, uint64_t* value) const
{
    std::string regisName(registerName);
    auto iter = GlobalPvParams::Instance().sprMap.find(regisName);
    if (iter == GlobalPvParams::Instance().sprMap.end()) {
        return 1;
    }
    uint32_t regId = iter->second;
    bool ret = pv_reg_read(1, regId, reinterpret_cast<uint8_t*>(value), subCoreId_, coreId_);
    return static_cast<int32_t>(!ret);
}

int32_t ModelFactory::SetInput(uint64_t writeMemAddr, PVMemScope srcScope, void* src, uint64_t srcLen) const
{
    if (srcLen == 0) {
        return 1;
    }
    bool ret = pv_mem_write(static_cast<uint32_t>(srcScope), writeMemAddr, srcLen, static_cast<uint8_t*>(src),
        subCoreId_, coreId_);
    if (!ret) {
        ASCENDC_LOG(ASCENDC_LOG_ERROR,
            "pv_write_memory error, mem_addr: %lu, mem_scope: %u, src_addr: %p, src_len: %lu, code: %d", writeMemAddr,
            static_cast<uint32_t>(srcScope), src, srcLen, static_cast<int32_t>(ret));
        return static_cast<int32_t>(ret);
    }
    return static_cast<int32_t>(ret);
}

int32_t ModelFactory::Run(uint32_t instrValue) const
{
    uint32_t instrNum = 0;
    uint32_t endInstrEncoding = END_INSTR_ENCODING;
    bool ret = pv_mem_write(static_cast<uint32_t>(PVMemScope::OUT), INSTR_START_ADDR + INSTR_BYTE_SIZE * instrNum++,
        INSTR_BYTE_SIZE, reinterpret_cast<uint8_t*>(&instrValue), subCoreId_, coreId_);
    ret = pv_mem_write(static_cast<uint32_t>(PVMemScope::OUT), INSTR_START_ADDR + INSTR_BYTE_SIZE * instrNum++,
        INSTR_BYTE_SIZE, reinterpret_cast<uint8_t*>(&endInstrEncoding), subCoreId_, coreId_);
    if (!ret) {
        ASCENDC_LOG(ASCENDC_LOG_ERROR, "pv_write_instr error, %u", instrValue);
        return static_cast<int32_t>(ret);
    }
    pv_launch_sub_core(INSTR_START_ADDR, "", subCoreId_, coreId_);
    set_read_record();
    uint32_t res = pv_step(0, subCoreId_, coreId_);
    if (res != 0) {
        ASCENDC_LOG(ASCENDC_LOG_ERROR, "pv_step error, instr_value: %u, code: %u", instrValue, res);
        return res;
    }
    return static_cast<int32_t>(res);
}

int32_t ModelFactory::GetOutput(uint64_t readMemAddr, PVMemScope dstScope, void* dst, uint64_t dstLen) const
{
    if (dstLen == 0) {
        return 1;
    }
    bool ret = pv_mem_read(static_cast<uint32_t>(dstScope), readMemAddr, dstLen, static_cast<uint8_t*>(dst), subCoreId_,
        coreId_);
    if (!ret) {
        ASCENDC_LOG(ASCENDC_LOG_ERROR,
            "pv_read_memory error, mem_addr: %lu, mem_scope: %u, dst_addr: %p, dst_len: %lu, code: %d", readMemAddr,
            static_cast<uint32_t>(dstScope), dst, dstLen, static_cast<int32_t>(ret));
        return static_cast<int32_t>(ret);
    }
    return static_cast<int32_t>(ret);
}

uint64_t ModelFactory::GetVectorExtent(uint16_t repeatTimes, uint16_t blkStride, uint16_t repStride,
    uint16_t blockLen, uint16_t blockNum) const
{
    constexpr uint32_t k = 2;
    ASSERT(blockLen != 0);
    ASSERT(blockNum != 0);
    if (GetMaskMode() == 0) {
        // mask norm mode
        uint32_t maskLen = GetMaskLen();
        if (repeatTimes == 0 || maskLen == 0) {
            return 0;
        }
        uint32_t blkNumLastRep = DivCeil(maskLen, blockLen);
        uint32_t eleNumLastBlk = ((maskLen % blockLen) != 0) ? (maskLen % blockLen) : blockLen;
        uint64_t maxOffset =
            ((repeatTimes - 1) * repStride + (blkNumLastRep - 1) * blkStride) * blockLen + eleNumLastBlk;
        // maxOffset is determined by second-to-last block while blkStride == 0 && blkNumLastRep > 1
        if (blkStride == 0 && blkNumLastRep > 1) {
            maxOffset = ((repeatTimes - 1) * repStride + 1) * blockLen;
        }
        ASCENDC_LOG(ASCENDC_LOG_DEBUG,
            "maskLow_=%lu, maskHigh_=%lu, maskLen=%u, blkNumLastRep=%u, eleNumLastBlk=%u, maxOffset=%lu", maskLow_,
            maskHigh_, maskLen, blkNumLastRep, eleNumLastBlk, maxOffset);
        return maxOffset;
    } else {
        // mask counter mode
        uint32_t counterElements = GetMaskLow();
        uint32_t elePerRepeat = static_cast<uint32_t>(blockNum) * static_cast<uint32_t>(blockLen);
        uint32_t inferredRepeatTimes = (counterElements + elePerRepeat - 1) / elePerRepeat;
        uint32_t eleNumLastRep = (counterElements % elePerRepeat) != 0 ?
            (counterElements - (inferredRepeatTimes - 1) * elePerRepeat) :
            elePerRepeat;
        uint32_t blkNumLastRep = DivCeil(eleNumLastRep, blockLen);
        uint32_t eleNumLastBlk = ((eleNumLastRep % blockLen) != 0) ? (eleNumLastRep % blockLen) : blockLen;
        uint64_t maxOffset =
            ((inferredRepeatTimes - 1) * repStride + (blkNumLastRep - 1) * blkStride) * blockLen + eleNumLastBlk;
        uint64_t maxOffset1 = 0;
        uint64_t maxOffset2 = 0;
        // maxOffset1 is determined by second-to-last block
        if (blkStride == 0 && blkNumLastRep > 1) {
            maxOffset1 = ((inferredRepeatTimes - 1) * repStride + 1) * blockLen;
        }
        // maxOffset2 is determined by second-to-last repeat
        if (inferredRepeatTimes > 1) {
            maxOffset2 =
                ((inferredRepeatTimes - k) * repStride + (blockNum - 1) * blkStride) * blockLen + blockLen;
        }
        // maxOffset is the maximum among maxOffset/maxOffset1/maxOffset2
        maxOffset = maxOffset > maxOffset1 ? maxOffset : maxOffset1;
        maxOffset = maxOffset > maxOffset2 ? maxOffset : maxOffset2;
        ASCENDC_LOG(ASCENDC_LOG_DEBUG,
            "maskLow_=%lu, maskHigh_=%lu, counterElements=%u, inferredRepeatTimes=%u, blkNumLastRep=%u, "
            "eleNumLastBlk=%u, maxOffset=%lu",
            maskLow_, maskHigh_, counterElements, inferredRepeatTimes, blkNumLastRep, eleNumLastBlk, maxOffset);
        return maxOffset;
    }
    return 0;
}
} // namespace AscendC
