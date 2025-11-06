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
 * \file pv_factory_base.cpp
 * \brief
 */
#include "kernel_utils.h"
#include "ascendc_log.h"
#include "pv_factory_base.h"

namespace AscendC {
void PvFactoryBase::SetMaskLow(uint64_t maskLow)
{
    maskLow_ = maskLow;
}

uint64_t PvFactoryBase::GetMaskLow() const
{
    return maskLow_;
}

void PvFactoryBase::SetMaskHigh(uint64_t maskHigh)
{
    maskHigh_ = maskHigh;
}

uint64_t PvFactoryBase::GetMaskHigh() const
{
    return maskHigh_;
}

void PvFactoryBase::SetCmpMaskLow(uint64_t maskLow)
{
    cmpMaskLow_ = maskLow;
}

uint64_t PvFactoryBase::GetCmpMaskLow() const
{
    return cmpMaskLow_;
}

void PvFactoryBase::SetCmpMaskHigh(uint64_t maskHigh)
{
    cmpMaskHigh_ = maskHigh;
}

uint64_t PvFactoryBase::GetCmpMaskHigh() const
{
    return cmpMaskHigh_;
}

void PvFactoryBase::SetL3dRpt(uint64_t rptConfig)
{
    rptConfig_ = rptConfig;
}

uint64_t PvFactoryBase::GetL3dRpt() const
{
    return rptConfig_;
}

void PvFactoryBase::SetDataExp0(uint64_t expConfig)
{
    expConfig_ = expConfig;
}

uint64_t PvFactoryBase::GetDataExp0() const
{
    return expConfig_;
}

void PvFactoryBase::SetDataExp1(uint64_t expConfig)
{
    expConfig_ = expConfig;
}

uint64_t PvFactoryBase::GetDataExp1() const
{
    return expConfig_;
}

void PvFactoryBase::SetDataExp2(uint64_t expConfig)
{
    expConfig_ = expConfig;
}

uint64_t PvFactoryBase::GetDataExp2() const
{
    return expConfig_;
}

void PvFactoryBase::SetDataExp3(uint64_t expConfig)
{
    expConfig_ = expConfig;
}

void PvFactoryBase::SetSprPadding(uint64_t sprPadding)
{
    sprPadding_ = sprPadding;
}

uint64_t PvFactoryBase::GetSprPadding() const
{
    return sprPadding_;
}

uint64_t PvFactoryBase::GetSprFMatrix() const
{
    return sprFMatrix_;
}

void PvFactoryBase::SetSprFMatrix(uint64_t sprFMatrix)
{
    sprFMatrix_ = sprFMatrix;
}

void PvFactoryBase::SetLreluAlpha(uint64_t sprLreluAlpha)
{
    sprLreluAlpha_ = sprLreluAlpha;
}

uint64_t PvFactoryBase::GetLreluAlpha() const
{
    return sprLreluAlpha_;
}

void PvFactoryBase::SetSprDeqScale(uint64_t sprDeqScale)
{
    sprDeqScale_ = sprDeqScale;
}

uint64_t PvFactoryBase::GetSprDeqScale() const
{
    return sprDeqScale_;
}

uint64_t PvFactoryBase::GetDataExp3() const
{
    return expConfig_;
}

void PvFactoryBase::SetVARegGmAddr(uint32_t vaIndex, uint64_t array[VA_REG_NUM])
{
    ASSERT(vaIndex < VA_REG_NUM);
    for (int32_t i = 0; i < ADDR_NUM_EVERY_VA; i++) {
        vaRegGmAddr[vaIndex][i] = array[i];
    }
}

void PvFactoryBase::GetVARegGmAddr(uint32_t vaIndex, uint64_t (&array)[VA_REG_NUM])
{
    ASSERT(vaIndex < VA_REG_NUM);
    for (int32_t i = 0; i < ADDR_NUM_EVERY_VA; i++) {
        array[i] = vaRegGmAddr[vaIndex][i];
    }
}

void PvFactoryBase::SetVARegUbAddr(uint32_t vaIndex, uint64_t array[VA_REG_NUM])
{
    ASSERT(vaIndex < VA_REG_NUM);
    for (int32_t i = 0; i < ADDR_NUM_EVERY_VA; i++) {
        vaRegUbAddr[vaIndex][i] = array[i];
    }
}

void PvFactoryBase::GetVARegUbAddr(uint32_t vaIndex, uint64_t (&array)[VA_REG_NUM])
{
    ASSERT(vaIndex < VA_REG_NUM);
    for (int32_t i = 0; i < ADDR_NUM_EVERY_VA; i++) {
        array[i] = vaRegUbAddr[vaIndex][i];
    }
}

void PvFactoryBase::SetGatherSrcTensor(uint64_t src, const uint32_t length)
{
    gatherSrcAddr_ = src;
    gatherSrclength_ = length;
}

uint64_t PvFactoryBase::GetGatherSrcAddr() const
{
    return gatherSrcAddr_;
}

uint32_t PvFactoryBase::GetGatherSrcLength() const
{
    return gatherSrclength_;
}

void PvFactoryBase::SetScatterDstTensor(uint64_t dst, const uint32_t length)
{
    scatterDstAddr_ = dst;
    scatterDstlength_ = length;
}

uint64_t PvFactoryBase::GetScatterDstAddr() const
{
    return scatterDstAddr_;
}

uint32_t PvFactoryBase::GetScatterDstLength() const
{
    return scatterDstlength_;
}

uint16_t PvFactoryBase::GetMaskLen() const
{
    uint16_t maskLen = 0;
    if (maskHigh_ == 0) {
        // get last element index in mask_low_idx
        for (uint32_t i = 0; i < MAX_HALF_MASK_LEN; ++i) {
            if ((maskLow_ & (CONST_MASK_VALUE >> i)) != 0) {
                maskLen = MAX_HALF_MASK_LEN - static_cast<uint16_t>(i);
                break;
            }
        }
    } else {
        // get last element index in mask_high_idx, then add 64
        for (uint32_t i = 0; i < MAX_HALF_MASK_LEN; ++i) {
            if ((maskHigh_ & (CONST_MASK_VALUE >> i)) != 0) {
                maskLen = MAX_HALF_MASK_LEN + MAX_HALF_MASK_LEN - static_cast<uint16_t>(i);
                break;
            }
        }
    }
    return maskLen;
}

int32_t PvFactoryBase::SetGPRRegisters(const GPRRegPairList& regPairList) const
{
    int32_t ret = 0;
    for (const auto& regPair : regPairList) {
        ret = SetGPRRegister(regPair.first, regPair.second);
        if (ret != 0) {
            ASCENDC_LOG(ASCENDC_LOG_ERROR, "pv_write_gpr_register X(%lu) error, code: %d", regPair.first, ret);
            return ret;
        }
    }
    return ret;
}

int32_t PvFactoryBase::SetSPRRegisters(const SPRRegPairList& regPairList) const
{
    int32_t ret = 0;
    for (const auto& regPair : regPairList) {
        ret = SetSPRRegister(regPair.first.c_str(), regPair.second);
        if (ret != 0) {
            ASCENDC_LOG(ASCENDC_LOG_ERROR, "pv_write_spr_register %s error, code: %d", regPair.first.c_str(), ret);
            return ret;
        }
    }
    return ret;
}

uint64_t PvFactoryBase::GetMaskMode() const
{
    // return 0 --- normal mode
    // return 1 --- counter mode
    uint64_t ctrlValue = 0;
    GetSPRRegister("CTRL", &ctrlValue);
    uint64_t initValue = 1;
    const uint32_t maksModePos = 56;
    ctrlValue = (ctrlValue & (initValue << maksModePos));
    return (ctrlValue >> maksModePos);
}

void PvFactoryBase::SetCounterMaskMode() const
{
    uint64_t ctrlValue = 0;
    GetSPRRegister("CTRL", &ctrlValue);
    uint64_t initValue = 1;
    const uint32_t maksModePos = 56;
    // set 56th bit 1
    ctrlValue = (ctrlValue | (initValue << maksModePos));
    SPRRegPairList sprRegPairList { { "CTRL", ctrlValue }};
    SetSPRRegisters(sprRegPairList);
}

void PvFactoryBase::SetNormMaskMode() const
{
    uint64_t ctrlValue = 0;
    GetSPRRegister("CTRL", &ctrlValue);
    uint64_t initValue = 1;
    const uint32_t maksModePos = 56;
    // set 56th bit 0
    ctrlValue = ctrlValue & (~(initValue << maksModePos));
    SPRRegPairList sprRegPairList { { "CTRL", ctrlValue }};
    SetSPRRegisters(sprRegPairList);
}

void PvFactoryBase::SetOverflowMode(uint64_t sprOverflowValue) const
{
    SPRRegPairList sprRegPairList { { "CTRL", sprOverflowValue }};
    SetSPRRegisters(sprRegPairList);
}
} // namespace AscendC