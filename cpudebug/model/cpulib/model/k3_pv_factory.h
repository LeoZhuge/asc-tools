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
 * \file k3_pv_factory.h
 * \brief
 */
#ifndef ASCENDC_K3_PV_FACTORY_H
#define ASCENDC_K3_PV_FACTORY_H
#include <unordered_map>
#include <cstdint>
#include "k3_pvwrap.h"
#include "kernel_utils.h"
#include "pv_factory_base.h"

namespace AscendC {
const uint64_t INSTR_START_ADDR = (uint64_t(0x1) << 32) - 0x1000;
const uint64_t INSTR_BYTE_SIZE = 4;
const uint32_t END_INSTR_ENCODING = ((0x2 << 29) | (0xB << 21));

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
        { "ND_PARA", 97 },
        { "FMATRIX_DUAL_1", 98 },
        { "FFTS_BASE_ADDR", 99 },
        { "MASK0", 100 },
        { "MASK1", 101 },
        { "UNZIP_INDX_BASE", 102 },
        { "UNZIP_INDX_LEN", 103 },
        { "CMPMASK0", 104 },
        { "CMPMASK1", 105 },
        { "AIC_ERROR_MASK", 106 },
        { "CUBE_CTRL_0", 107 },
        { "CUBE_CTRL_1", 108 },
        { "SMMU_STREAMID", 109 },
        { "SMMU_SUBSTREAMID", 110 },
        { "MEMMAP_0", 111 },
        { "MEMMAP_1", 112 },
        { "MEMMAP_2", 113 },
        { "MEMMAP_3", 114 },
        { "MEMMAP_4", 115 },
        { "MEMMAP_5", 116 },
        { "MEMMAP_6", 117 },
        { "MEMMAP_7", 118 },
        { "MEMMAP_8", 119 },
        { "MEMMAP_9", 120 },
        { "MEMMAP_10", 121 },
        { "MEMMAP_11", 122 },
        { "MEMMAP_12", 123 },
        { "MEMMAP_13", 124 },
        { "MEMMAP_14", 125 },
        { "MEMMAP_15", 126 },
        { "MEMMAP_16", 127 },
        { "MEMMAP_17", 128 },
        { "MEMMAP_18", 129 },
        { "MEMMAP_19", 130 },
        { "MEMMAP_20", 131 },
        { "MEMMAP_21", 132 },
        { "MEMMAP_22", 133 },
        { "MEMMAP_23", 134 },
        { "MEMMAP_24", 135 },
        { "MEMMAP_25", 136 },
        { "MEMMAP_26", 137 },
        { "MEMMAP_27", 138 },
        { "MEMMAP_28", 139 },
        { "MEMMAP_29", 140 },
        { "MEMMAP_30", 141 },
        { "MEMMAP_31", 142 },
        { "MEMMAP_32", 143 },
        { "MEMMAP_33", 144 },
        { "MEMMAP_34", 145 },
        { "MEMMAP_35", 146 },
        { "MEMMAP_36", 147 },
        { "MEMMAP_37", 148 },
        { "MEMMAP_38", 149 },
        { "MEMMAP_39", 150 },
        { "MEMMAP_40", 151 },
        { "MEMMAP_41", 152 },
        { "MEMMAP_42", 153 },
        { "MEMMAP_43", 154 },
        { "MEMMAP_44", 155 },
        { "MEMMAP_45", 156 },
        { "MEMMAP_46", 157 },
        { "MEMMAP_47", 158 },
        { "MEMMAP_48", 159 },
        { "MEMMAP_49", 160 },
        { "MEMMAP_50", 161 },
        { "MEMMAP_51", 162 },
        { "MEMMAP_52", 163 },
        { "MEMMAP_53", 164 },
        { "MEMMAP_54", 165 },
        { "MEMMAP_55", 166 },
        { "MEMMAP_56", 167 },
        { "MEMMAP_57", 168 },
        { "MEMMAP_58", 169 },
        { "MEMMAP_59", 170 },
        { "MEMMAP_60", 171 },
        { "MEMMAP_61", 172 },
        { "MEMMAP_62", 173 },
        { "MEMMAP_63", 174 },
        { "AIC_ERROR_0", 175 },
        { "AIC_ERROR_1", 176 },
        { "AIC_ERROR_2", 177 },
        { "AIC_ERROR_3", 178 },
        { "AIC_ERROR_4", 179 },
        { "AIC_ERROR_5", 180 },
        { "AIC_ERROR_MASK_0", 181 },
        { "AIC_ERROR_MASK_1", 182 },
        { "AIC_ERROR_MASK_2", 183 },
        { "AIC_ERROR_MASK_3", 184 },
        { "AIC_ERROR_MASK_4", 185 },
        { "AIC_ERROR_MASK_5", 186 },
        { "UNDE", 187 },
    };

private:
    GlobalPvParams() = default;
    ~GlobalPvParams() = default;
};

class ModelFactory : public PvFactoryBase {
public:
    static ModelFactory& Instance()
    {
        static ModelFactory instance;
        return instance;
    }
    void SetSprQuantPre(uint64_t sprQuantPre);
    uint64_t GetSprQuantPre() const;
    void SetSprFpc(uint64_t sprFpc);
    uint64_t GetSprFpc() const;
    void SetSprNdPara(uint64_t sprNdPara);
    uint64_t GetSprNdPara() const;
    void SetSprL13DSize(uint64_t sprL13DSize);
    uint64_t GetSprL13DSize() const;
    void SetSprFMatrixB(uint64_t sprFMatrixB);
    uint64_t GetSprFMatrixB() const;

    int32_t GetSPRRegister(const char* registerName, uint64_t* value) const override;

    int32_t SetInput(uint64_t writeMemAddr, PVMemScope srcScope, void* src, uint64_t srcLen) const;
    int32_t Run(uint32_t instrValue) const;
    int32_t GetOutput(uint64_t readMemAddr, PVMemScope dstScope, void* dst, uint64_t dstLen) const;

    uint64_t GetVectorExtent(uint16_t repeatTimes, uint16_t blkStride, uint16_t repStride, uint16_t blockLen,
        uint16_t blockNum = DEFAULT_BLK_NUM) const;

    void SetSubCoreId(uint32_t subCoreId = 1);
    void SetUnzipSrcLen(uint32_t unzipSrcLen);
    uint32_t GetUnzipSrcLen();
    void* deqTensor_ = nullptr;
    void* biasTensor_ = nullptr;
    void* indexMatrix_ = nullptr;
    uint64_t atomicDType_ = 0;

private:
    uint64_t sprFMatrixB_ = 0;
    uint64_t sprL13DSize_ = 0;
    uint64_t sprQuantPre_ = 0;
    uint64_t sprFpc_ = 0;
    uint64_t sprNdPara_ = 0;

    ModelFactory();
    ~ModelFactory() override;

    int32_t SetGPRRegister(uint64_t registerName, uint64_t value) const override;
    int32_t SetSPRRegister(const char* registerName, uint64_t value) const override;
    uint32_t subCoreId_ = 1;
    uint32_t coreId_ = 0;
    // length for storing multiple index tables.
    std::vector<uint32_t> unzipSrclength_;
};
} // namespace AscendC
#endif // ASCENDC_K3_PV_FACTORY_H
