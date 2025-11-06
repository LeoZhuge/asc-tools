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
 * \file pv_factory_base.h
 * \brief
 */
#ifndef ASCENDC_PV_FACTORY_BASE_H
#define ASCENDC_PV_FACTORY_BASE_H
#include <cstdint>
#include <vector>
#include <string>
namespace AscendC {
enum class RecRegType {
    GPR = 0,
    SPR = 1,
    VA = 2,
    VREG = 3,
    PREG = 4,
    WREG = 5,
    SREG = 6,
    ULDREG = 7,
    USTREG = 8,
    FSTREG = 9,
    UBOFFSET = 10,
    UNDEF
};
enum class PVMemScope {
    OUT = 0,
    L1 = 1,
    L0A = 2,
    L0B = 3,
    L0C = 4,
    UB = 5,
    FB = 6,
    SMASKTABLE = 7,
    SPIDX = 8,
    SB = 9,
    BT = 10,
    PT = 13,
    PPB = 14,
    UNDEF
};
// VA register number
const int32_t VA_REG_NUM = 8;

// the address number in va register
const int32_t ADDR_NUM_EVERY_VA = 8;

using GPRRegPairList = const std::vector<std::pair<uint64_t, uint64_t>>;
using SPRRegPairList = const std::vector<std::pair<std::string, uint64_t>>;
class PvFactoryBase {
public:
    PvFactoryBase() {}
    virtual ~PvFactoryBase() {}
    void SetMaskLow(uint64_t maskLow);
    uint64_t GetMaskLow() const;
    void SetMaskHigh(uint64_t maskHigh);
    uint64_t GetMaskHigh() const;
    void SetCmpMaskLow(uint64_t maskLow);
    uint64_t GetCmpMaskLow() const;
    void SetCmpMaskHigh(uint64_t maskHigh);
    uint64_t GetCmpMaskHigh() const;
    void SetL3dRpt(uint64_t rptConfig);
    uint64_t GetL3dRpt() const;
    void SetDataExp0(uint64_t expConfig);
    uint64_t GetDataExp0() const;
    void SetDataExp1(uint64_t expConfig);
    uint64_t GetDataExp1() const;
    void SetDataExp2(uint64_t expConfig);
    uint64_t GetDataExp2() const;
    void SetDataExp3(uint64_t expConfig);
    uint64_t GetDataExp3() const;
    void SetVARegGmAddr(uint32_t vaIndex, uint64_t array[VA_REG_NUM]);
    void GetVARegGmAddr(uint32_t vaIndex, uint64_t (&array)[VA_REG_NUM]);
    void SetVARegUbAddr(uint32_t vaIndex, uint64_t array[VA_REG_NUM]);
    void GetVARegUbAddr(uint32_t vaIndex, uint64_t (&array)[VA_REG_NUM]);
    void SetGatherSrcTensor(uint64_t src, const uint32_t length);
    uint64_t GetGatherSrcAddr() const;
    uint32_t GetGatherSrcLength() const;
    void SetScatterDstTensor(uint64_t dst, const uint32_t length);
    uint64_t GetScatterDstAddr() const;
    uint32_t GetScatterDstLength() const;
    uint16_t GetMaskLen() const;

    void SetSprFMatrix(uint64_t sprFMatrix);
    uint64_t GetSprFMatrix() const;
    void SetSprPadding(uint64_t sprPadding);
    uint64_t GetSprPadding() const;
    void SetLreluAlpha(uint64_t sprLreluAlpha);
    uint64_t GetLreluAlpha() const;
    void SetSprDeqScale(uint64_t sprDeqScale);
    uint64_t GetSprDeqScale() const;
    virtual int32_t GetSPRRegister(const char* registerName, uint64_t* value) const = 0;
    int32_t SetGPRRegisters(const GPRRegPairList& regPairList) const;
    int32_t SetSPRRegisters(const SPRRegPairList& regPairList) const;
    uint64_t GetMaskMode() const;
    void SetCounterMaskMode() const;
    void SetNormMaskMode() const;
    void SetOverflowMode(uint64_t sprOverflowValue = 0) const;

protected:
    uint64_t maskLow_ = 0;
    uint64_t maskHigh_ = 0;
    uint64_t cmpMaskLow_ = 0;
    uint64_t cmpMaskHigh_ = 0;
    uint64_t rptConfig_ = 0;
    uint64_t expConfig_ = 0;
    uint64_t vaRegGmAddr[VA_REG_NUM][ADDR_NUM_EVERY_VA] = {{0}};
    uint64_t vaRegUbAddr[VA_REG_NUM][ADDR_NUM_EVERY_VA] = {{0}};
    uint64_t gatherSrcAddr_ = 0;
    uint32_t gatherSrclength_ = 0;
    uint64_t scatterDstAddr_ = 0;
    uint32_t scatterDstlength_ = 0;
private:
    uint64_t sprFMatrix_ = 0;
    uint64_t sprPadding_ = 0;
    uint64_t sprLreluAlpha_ = 0;
    uint64_t sprDeqScale_ = 0;
    virtual int32_t SetGPRRegister(uint64_t registerName, uint64_t value) const = 0;
    virtual int32_t SetSPRRegister(const char* registerName, uint64_t value) const = 0;
};
} // namespace AscendC
#endif