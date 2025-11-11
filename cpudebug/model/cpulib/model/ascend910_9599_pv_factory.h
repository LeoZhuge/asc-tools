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
 * \file ascend910_9599_pv_factory.h
 * \brief
 */

#ifndef ASCEND910_9599_PV_FACTORY_H
#define ASCEND910_9599_PV_FACTORY_H
#include <string>
#include <vector>
#include <cstdint>
#include <unordered_map>
#include "k3_pvwrap.h"

namespace AscendC {
constexpr uint64_t INSTR_START_ADDR = (uint64_t(0x1) << 31);
constexpr uint64_t INSTR_BYTE_SIZE = 4;
constexpr uint32_t END_INSTR_ENCODING = ((0x2 << 29) | (0xB << 21));
constexpr uint32_t SEND_INSTR_ENCODING = 0xC0000017;
constexpr uint32_t VFI_INSTR1 = 0x15600003;
constexpr char SPR_PAD_CNT_NDDMA[] = "PAD_CNT_NDDMA";
constexpr char SPR_PAD_VAL_NDDMA[] = "PAD_VAL_NDDMA";
constexpr char SPR_LOOP0_STRIDE_NDDMA[] = "LOOP0_STRIDE_NDDMA";
constexpr char SPR_LOOP1_STRIDE_NDDMA[] = "LOOP1_STRIDE_NDDMA";
constexpr char SPR_LOOP2_STRIDE_NDDMA[] = "LOOP2_STRIDE_NDDMA";
constexpr char SPR_LOOP3_STRIDE_NDDMA[] = "LOOP3_STRIDE_NDDMA";
constexpr char SPR_LOOP4_STRIDE_NDDMA[] = "LOOP4_STRIDE_NDDMA";
constexpr char SPR_LOOP_SIZE_OUTTOUB[] = "LOOP_SIZE_OUTTOUB";
constexpr char SPR_LOOP1_STRIDE_OUTTOUB[] = "LOOP1_STRIDE_OUTTOUB";
constexpr char SPR_LOOP2_STRIDE_OUTTOUB[] = "LOOP2_STRIDE_OUTTOUB";
constexpr char SPR_LOOP_SIZE_UBTOOUT[] = "LOOP_SIZE_UBTOOUT";
constexpr char SPR_LOOP1_STRIDE_UBTOOUT[] = "LOOP1_STRIDE_UBTOOUT";
constexpr char SPR_LOOP2_STRIDE_UBTOOUT[] = "LOOP2_STRIDE_UBTOOUT";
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
    L0AMX = 16,
    L0BMX = 17,
    UNDEF
};

enum class PvPipeType {
    SCALAR = 0,
    VEC = 1,
    CUBE = 2,
    MTE1 = 3,
    MTE2 = 4,
    MTE3 = 5,
    ALL = 6,
    FIXP = 10,
    VF_INST,
    FC,
    RVECLP,
    RVECSU,
    RVECLD,
    RVECEX,
    RVECST,
    AIPP,
    WAIPP,
    UNDEF
};
class GlobalPvParams {
public:
    static GlobalPvParams& Instance()
    {
        static GlobalPvParams instance;
        return instance;
    }

    const std::unordered_map<std::string, uint32_t> sprMap {
        { "PC", 0 },
        { "BLOCKID", 1 },
        { "STATUS", 2 },
        { "CTRL", 3 },
        { "PARA_BASE", 4 },
        { "DATA_MAIN_BASE", 5 },
        { "DATA_UB_BASE", 6 },
        { "DATA_SIZE", 7 },
        { "LPCNT", 8 },
        { "BLOCKDIM", 9 },
        { "FMATRIX", 10 },
        { "CONDITION_FLAG", 11 },
        { "DEQSCALE", 12 },
        { "PADDING", 13 },
        { "L2_VADDR_BASE", 14 },
        { "L0_SET_VALUE", 15 },
        { "COREID", 16 },
        { "VMS4_SR", 17 },
        { "L2_IN_MAIN", 18 },
        { "RPN_COR_IR", 19 },
        { "ARCH_VER", 20 },
        { "SMMU_TAG_VER", 21 },
        { "L1_3D_SIZE", 22 },
        { "AIPP_SPR_0", 23 },
        { "AIPP_SPR_1", 24 },
        { "AIPP_SPR_2", 25 },
        { "AIPP_SPR_3", 26 },
        { "AIPP_SPR_4", 27 },
        { "AIPP_SPR_5", 28 },
        { "AIPP_SPR_6", 29 },
        { "AIPP_SPR_7", 30 },
        { "AIPP_SPR_8", 31 },
        { "AIPP_SPR_9", 32 },
        { "AIPP_SPR_10", 33 },
        { "AIPP_SPR_11", 34 },
        { "AIPP_SPR_12", 35 },
        { "AIPP_SPR_13", 36 },
        { "AIPP_SPR_14", 37 },
        { "AIPP_SPR_15", 38 },
        { "AIPP_SPR_16", 39 },
        { "AIPP_SPR_17", 40 },
        { "AIPP_SPR_18", 41 },
        { "AIPP_SPR_19", 42 },
        { "AIPP_SPR_20", 43 },
        { "AIPP_SPR_21", 44 },
        { "AIPP_SPR_22", 45 },
        { "AIPP_SPR_23", 46 },
        { "AIPP_SPR_24", 47 },
        { "DATA_EXP_0", 48 },
        { "DATA_EXP_1", 49 },
        { "DATA_EXP_2", 50 },
        { "DATA_EXP_3", 51 },
        { "LOW_PRE_TBL", 52 },
        { "SMASK_INDEX", 53 },
        { "K_NUM", 54 },
        { "RPN_OFFSET", 55 },
        { "FCOL2IMG", 56 },
        { "RSVD_CNT", 57 },
        { "L3D_RPT", 58 },
        { "COND", 59 },
        { "PNT_COE", 60 },
        { "LRELU_ALPHA", 61 },
        { "VPIPE", 62 },
        { "MAX_MIN_CNT", 63 },
        { "FPC", 64 },
        { "QUANT_PRE", 65 },
        { "QUANT_POST", 66 },
        { "SYS_VA_BASE", 67 },
        { "STACK_PHY_BASE", 68 },
        { "VSP", 69 },
        { "MOV_PAD_VAL", 70 },
        { "SYS_CNT", 72 },
        { "VL", 73 },
        { "AR", 74 },
        { "SAFETY_CRC_EN", 75 },
        { "SAFETY_CRC_DATA", 76 },
        { "SAFETY_CRC_EXCP", 77 },
        { "AIPP_SPR_25", 78 },
        { "AIPP_SPR_26", 79 },
        { "AIPP_SPR_27", 80 },
        { "AIPP_SPR_28", 81 },
        { "AIPP_SPR_29", 82 },
        { "AIPP_SPR_30", 83 },
        { "AIPP_SPR_31", 84 },
        { "THREAD_ID", 85 },
        { "THREAD_DIM", 86 },
        { "ACC_VAL", 87 },
        { "FIXP_ADDR", 88 },
        { "FMATRIX_DUAL_0", 89 },
        { "ST_ATOMIC_CFG", 90 },
        { "ICACHE_PRL_ST", 91 },
        { "FMATRIX_B", 92 },
        { "PCIE_RD_CTRL", 93 },
        { "PCIE_WR_CTRL", 94 },
        { "SUBBLOCKDIM", 95 },
        { "SUBBLOCKID", 96 },
        { "LOOP3_PARA", 97 },
        { "FMATRIX_DUAL_1", 98 },
        { "FFTS_BASE_ADDR", 99 },
        { "FIX_CLIP_RELU", 100},
        { "LOOP4_PARA", 101},
        { "CHANNEL_PARA", 102},
        { "ELT_ANTIQ_PARA", 103},
        { "GROUP_CONV", 104},
        { SPR_LOOP_SIZE_OUTTOUB, 105 },
        { SPR_LOOP1_STRIDE_OUTTOUB, 106 },
        { SPR_LOOP2_STRIDE_OUTTOUB, 107 },
        { "UNZIP_INDX_LEN", 108 },
        { "CMPMASK0", 109 },
        { "CMPMASK1", 110 },
        { "AIC_ERROR_MASK", 111 },
        { SPR_LOOP_SIZE_UBTOOUT, 112 },
        { SPR_LOOP1_STRIDE_UBTOOUT, 113 },
        { SPR_LOOP2_STRIDE_UBTOOUT, 114 },
        { "SMMU_SUBSTREAMID", 115 },
        { "TASK_CFG_0", 116},
        { "MEMMAP_0", 117 },
        { SPR_PAD_CNT_NDDMA, 118 },
        { SPR_PAD_VAL_NDDMA, 119 },
        { SPR_LOOP0_STRIDE_NDDMA, 120 },
        { SPR_LOOP1_STRIDE_NDDMA, 121 },
        { SPR_LOOP2_STRIDE_NDDMA, 122 },
        { SPR_LOOP3_STRIDE_NDDMA, 123 },
        { SPR_LOOP4_STRIDE_NDDMA, 124 },
        { "MEMMAP_8", 125 },
        { "MEMMAP_9", 126 },
        { "MTE2_NZ_PARA", 127 },
        { "MEMMAP_11", 128 },
        { "MEMMAP_12", 129 },
        { "MEMMAP_13", 130 },
        { "MEMMAP_14", 131 },
        { "MEMMAP_15", 132 },
        { "MTE2_SRC_PARA", 133 },
        { "MEMMAP_17", 134 },
        { "MEMMAP_18", 135 },
        { "MEMMAP_19", 136 },
        { "MEMMAP_20", 137 },
        { "MEMMAP_21", 138 },
        { "MEMMAP_22", 139 },
        { "MEMMAP_23", 140 },
        { "MEMMAP_24", 141 },
        { "MEMMAP_25", 142 },
        { "MEMMAP_26", 143 },
        { "MEMMAP_27", 144 },
        { "MEMMAP_28", 145 },
        { "MEMMAP_29", 146 },
        { "MEMMAP_30", 147 },
        { "MEMMAP_31", 148 },
        { "MEMMAP_32", 149 },
        { "MEMMAP_33", 150 },
        { "MEMMAP_34", 151 },
        { "MEMMAP_35", 152 },
        { "MEMMAP_36", 153 },
        { "MEMMAP_37", 154 },
        { "MEMMAP_38", 155 },
        { "MEMMAP_39", 156 },
        { "MEMMAP_40", 157 },
        { "MEMMAP_41", 158 },
        { "MEMMAP_42", 159 },
        { "MEMMAP_43", 160 },
        { "MEMMAP_44", 161 },
        { "MEMMAP_45", 162 },
        { "MEMMAP_46", 163 },
        { "MEMMAP_47", 164 },
        { "MEMMAP_48", 165 },
        { "MEMMAP_49", 166 },
        { "MEMMAP_50", 167 },
        { "MEMMAP_51", 168 },
        { "MEMMAP_52", 169 },
        { "MEMMAP_53", 170 },
        { "MEMMAP_54", 171 },
        { "MEMMAP_55", 172 },
        { "MEMMAP_56", 173 },
        { "MEMMAP_57", 174 },
        { "MEMMAP_58", 175 },
        { "MEMMAP_59", 176 },
        { "MEMMAP_60", 177 },
        { "MEMMAP_61", 178 },
        { "MEMMAP_62", 179 },
        { "MEMMAP_63", 180 },
        { "AIC_ERROR_0", 181 },
        { "AIC_ERROR_1", 182 },
        { "AIC_ERROR_2", 183 },
        { "AIC_ERROR_3", 184 },
        { "AIC_ERROR_4", 185 },
        { "AIC_ERROR_5", 186 },
        { "AIC_ERROR_MASK_0", 187 },
        { "AIC_ERROR_MASK_1", 188 },
        { "AIC_ERROR_MASK_2", 189 },
        { "AIC_ERROR_MASK_3", 190 },
        { "AIC_ERROR_MASK_4", 191 },
        { "AIC_ERROR_MASK_5", 192 },
        { "UNDE", 193 },
    };

private:
    GlobalPvParams() = default;
    ~GlobalPvParams() = default;
};

using GPRRegPairList = const std::vector<std::pair<uint64_t, uint64_t>>;
using SPRRegPairList = const std::vector<std::pair<std::string, uint64_t>>;
using ArchiRegPairList = const std::vector<std::pair<std::uint32_t, uint8_t*>>;
// VA register number
const int32_t VA_REG_NUM = 8;

// the address number in va register
const int32_t ADDR_NUM_EVERY_VA = 8;
class ModelFactory {
public:
    static ModelFactory& Instance()
    {
        static ModelFactory instance;
        return instance;
    }

    uint64_t GetLreluAlpha() const {return 0;}
    void SetScatterDstTensor(uint64_t dst, const uint32_t length)
    {
        (void)(dst);
        (void)(length);
    }
    void SetDataExp0(uint64_t expConfig)
    {
        (void)(expConfig);
    }
    void SetDataExp1(uint64_t expConfig)
    {
        (void)(expConfig);
    }
    void SetDataExp2(uint64_t expConfig)
    {
        (void)(expConfig);
    }
    void SetDataExp3(uint64_t expConfig)
    {
        (void)(expConfig);
    }

    std::vector<uint8_t>& GetPreg(uint16_t index);
    std::vector<uint8_t>& GetFstreg();
    uint16_t GetNewPregIndex();
    void SetSprFMatrix(uint64_t sprFMatrix);
    uint64_t GetSprFMatrix() const;
    void SetSprFMatrixB(uint64_t sprFMatrixB);
    uint64_t GetSprFMatrixB() const;
    void SetSprPadding(uint64_t sprPadding);
    uint64_t GetSprPadding() const;
    void SetSprDeqScale(uint64_t sprDeqScale);
    uint64_t GetSprDeqScale() const;
    void SetSprQuantPre(uint64_t sprQuantPre);
    uint64_t GetSprQuantPre() const;
    void SetSprFpc(uint64_t sprFpc);
    uint64_t GetSprFpc() const;
    void SetSprNdPara(uint64_t sprNdPara);
    uint64_t GetSprNdPara() const;
    void SetSprLoop3Para(uint64_t sprLoop3Para);
    uint64_t GetSprLoop3Para() const;
    void SetSprChannelPara(uint64_t sprChannelPara);
    uint64_t GetSprChannelPara() const;
    void SetMaskLow(uint64_t maskLow);
    uint64_t GetMaskLow() const;
    void SetMaskHigh(uint64_t maskHigh);
    uint64_t GetMaskHigh() const;
    void SetCmpMaskLow(uint64_t maskLow);
    uint64_t GetCmpMaskLow() const;
    void SetCmpMaskHigh(uint64_t maskHigh);
    uint64_t GetCmpMaskHigh() const;
    void SetMte2SrcPara(uint64_t sprMte2SrcPara);
    int32_t GetMte2SrcPara() const;
    void SetL3dRpt(uint64_t l3dRpt);
    uint64_t GetL3dRpt() const;
    void SetMte2NZPara(uint64_t config);
    uint64_t GetMte2NZPara() const;
    void SetVARegGmAddr(uint32_t vaIndex, uint64_t array[8]);
    void GetVARegGmAddr(uint32_t vaIndex, uint64_t (&array)[8]);
    void SetVARegUbAddr(uint32_t vaIndex, uint64_t array[8]);
    void GetVARegUbAddr(uint32_t vaIndex, uint64_t (&array)[8]);
    void SetGatherSrcTensor(uint64_t src, const uint32_t length);
    uint64_t GetGatherSrcAddr() const;
    uint32_t GetGatherSrcLength() const;

    int32_t GetArchiRegister(RecRegType regType, uint32_t index, uint8_t* value) const;
    int32_t GetArchiRegisters(RecRegType regType, const ArchiRegPairList& regPairList) const;
    int32_t SetArchiRegister(RecRegType regType, uint32_t index, uint8_t* value) const;
    int32_t SetArchiRegisters(RecRegType regType, const ArchiRegPairList& regPairList) const;

    int32_t SetGPRRegisters(const GPRRegPairList& regPairList) const;
    int32_t SetSPRRegisters(const SPRRegPairList& regPairList) const;

    int32_t SetSPRRegister(const char* registerName, uint64_t value) const;
    int32_t GetSPRRegister(const char* registerName, uint64_t* value) const;

    int32_t SetInput(uint64_t writeMemAddr, PVMemScope srcScope, void* src, uint64_t srcLen) const;
    int32_t SetInput(uint64_t writeMemAddr, PVMemScope srcScope, void *src, uint64_t srcLen, uint32_t subCoreId) const;
    int32_t Run(uint32_t instrValue) const; // for dma instr
    int32_t RunWithPipeId(uint32_t instrValue, uint32_t pipeID) const;
    int32_t Run(std::vector<uint32_t> instrValues, uint32_t instrLen) const; // for instr except dma
    int32_t GetOutput(uint64_t readMemAddr, PVMemScope dstScope, void* dst, uint64_t dstLen) const;
    int32_t GetOutput(uint64_t readMemAddr, PVMemScope dstScope, void* dst, uint64_t dstLen, uint32_t subCoreId) const;

    void SetSubCoreId(uint32_t subCoreId = 1);
    uint64_t GetMaskMode() const;
    void SetCounterMaskMode() const;
    void SetOverflowMode(uint64_t sprOverflowValue = 0) const;
    uint16_t GetMaskLen() const;
    void SetNormMaskMode() const;
    void* deqTensor_ = nullptr;
    void* biasTensor_ = nullptr;
    uint64_t atomicDType_ = 0;

private:
    uint64_t sprFMatrix_ = 0;
    uint64_t sprFMatrixB_ = 0;
    uint64_t sprPadding_ = 0;
    uint64_t sprDeqScale_ = 0;
    uint64_t sprQuantPre_ = 0;
    uint64_t sprFpc_ = 0;
    uint64_t sprLoop3Para_ = 0;
    uint64_t sprChannelPara_ = 0;
    uint64_t maskLow_ = 0;
    uint64_t maskHigh_ = 0;
    uint64_t cmpMaskLow_ = 0;
    uint64_t cmpMaskHigh_ = 0;
    uint64_t vaRegGmAddr[VA_REG_NUM][ADDR_NUM_EVERY_VA] = {{0}};
    uint64_t vaRegUbAddr[VA_REG_NUM][ADDR_NUM_EVERY_VA] = {{0}};
    int32_t sprMte2SrcPara_ = 0;
    uint64_t l3dRpt_ = 0x10000; // L3D_RPT[16] = 1, repeat time value is 1
    uint64_t sprMte2NZPara_ = 0;
    uint64_t loopSizePara_ = 0;
    uint64_t loop1StridePara_ = 0;
    uint64_t loop2StridePara_ = 0;

    ModelFactory();
    ~ModelFactory();

    uint64_t gatherSrcAddr_ = 0;
    uint32_t gatherSrclength_ = 0;
    int32_t SetGPRRegister(uint64_t registerName, uint64_t value) const;
    uint32_t subCoreId_ = 1;
    uint32_t coreId_ = 0;
    uint32_t pregCnt = 1;
    std::vector<std::vector<uint8_t>> preg = std::vector(65536, std::vector<uint8_t>(32, 0));
    std::vector<uint8_t> fstreg = {0};
};
} // namespace AscendC

#endif // ascend910_9599_pv_factory
