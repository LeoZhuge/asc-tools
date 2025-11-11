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
 * \file ascend310Lite_pv_factory.h
 * \brief
 */

#ifndef ASCEND610LITE_PV_FACTORY_H
#define ASCEND610LITE_PV_FACTORY_H
#include <unordered_map>
#include <cstdint>
#include "k3_pvwrap.h"
#include "pv_factory_base.h"

namespace AscendC {
const uint64_t INSTR_START_ADDR = (uint64_t(0x1) << 31);
const uint64_t INSTR_BYTE_SIZE = 4;
const uint32_t END_INSTR_ENCODING = ((0x2 << 29) | (0xB << 21));
const uint32_t SEND_INSTR_ENCODING = 0xC0000017;
const uint32_t VFI_INSTR1 = 0x15600003;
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
        {"PAD_VAL_OUTTOUB", 70},
        {"MOV_PAD_VAL", 71},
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
        { "ELT_SRC_PARA", 88 },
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
        { "L3D_RPT_B", 104},
        { "LOOP_SIZE_OUTTOUB", 105},
        { "LOOP1_STRIDE_OUTTOUB", 106},
        { "LOOP2_STRIDE_OUTTOUB", 107},
        { "PAD_VAL_OUTTOL1", 108},
        { "LOOP_SIZE_OUTTOL1", 109},
        { "LOOP1_STRIDE_OUTTOL1", 110},
        { "LOOP2_STRIDE_OUTTOL1", 111},
        { "LOOP_SIZE_UBTOOUT", 112},
        { "LOOP1_STRIDE_UBTOOUT", 113},
        { "LOOP2_STRIDE_UBTOOUT", 114},
        { "LOOP_SIZE_L1TOOUT", 115},
        { "LOOP1_STRIDE_L1TOOUT", 116},
        { "LOOP2_STRIDE_L1TOOUT", 117},
        { "PAD_CNT_NDDMA", 118},
        { "PAD_VAL_NDDMA", 119},
        { "LOOP0_STRIDE_NDDMA", 120},
        { "LOOP1_STRIDE_NDDMA", 121},
        { "LOOP2_STRIDE_NDDMA", 122},
        { "LOOP3_STRIDE_NDDMA", 123},
        { "LOOP4_STRIDE_NDDMA", 124},
        { "PADDING_B", 125},
        { "SEMA", 126},
        { "DN2NZ_PARA", 127},
        { "MASK0", 128 },
        { "MASK1", 129 },
        { "UNZIP_INDX_BASE", 130 },
        { "UNZIP_INDX_LEN", 131 },
        { "CMPMASK0", 132 },
        { "CMPMASK1", 133 },
        { "AIC_ERROR_MASK", 134 },
        { "CUBE_CTRL_0", 135 },
        { "CUBE_CTRL_1", 136 },
        { "SMMU_STREAMID", 137 },
        { "SMMU_SUBSTREAMID", 138 },
        { "TASK_CFG_0", 139},
        { "MEMMAP_0", 140 },
        { "MEMMAP_1", 141 },
        { "MEMMAP_2", 142 },
        { "MEMMAP_3", 143 },
        { "MEMMAP_4", 144 },
        { "MEMMAP_5", 145 },
        { "MEMMAP_6", 146 },
        { "MEMMAP_7", 147 },
        { "MEMMAP_8", 148 },
        { "MEMMAP_9", 149 },
        { "MEMMAP_10", 150 },
        { "MEMMAP_11", 151 },
        { "MEMMAP_12", 152 },
        { "MEMMAP_13", 153 },
        { "MEMMAP_14", 154 },
        { "MEMMAP_15", 155 },
        { "MEMMAP_16", 156 },
        { "MEMMAP_17", 157 },
        { "MEMMAP_18", 158 },
        { "MEMMAP_19", 159 },
        { "MEMMAP_20", 160 },
        { "MEMMAP_21", 161 },
        { "MEMMAP_22", 162 },
        { "MEMMAP_23", 163 },
        { "MEMMAP_24", 164 },
        { "MEMMAP_25", 165 },
        { "MEMMAP_26", 166 },
        { "MEMMAP_27", 167 },
        { "MEMMAP_28", 168 },
        { "MEMMAP_29", 169 },
        { "MEMMAP_30", 170 },
        { "MEMMAP_31", 171 },
        { "MEMMAP_32", 172 },
        { "MEMMAP_33", 173 },
        { "MEMMAP_34", 174 },
        { "MEMMAP_35", 175 },
        { "MEMMAP_36", 176 },
        { "MEMMAP_37", 177 },
        { "MEMMAP_38", 178 },
        { "MEMMAP_39", 179 },
        { "MEMMAP_40", 180 },
        { "MEMMAP_41", 181 },
        { "MEMMAP_42", 182 },
        { "MEMMAP_43", 183 },
        { "MEMMAP_44", 184 },
        { "MEMMAP_45", 185 },
        { "MEMMAP_46", 186 },
        { "MEMMAP_47", 187 },
        { "MEMMAP_48", 188 },
        { "MEMMAP_49", 189 },
        { "MEMMAP_50", 190 },
        { "MEMMAP_51", 191 },
        { "MEMMAP_52", 192 },
        { "MEMMAP_53", 193 },
        { "MEMMAP_54", 194 },
        { "MEMMAP_55", 195 },
        { "MEMMAP_56", 196 },
        { "MEMMAP_57", 197 },
        { "MEMMAP_58", 198 },
        { "MEMMAP_59", 199 },
        { "MEMMAP_60", 200 },
        { "MEMMAP_61", 201 },
        { "MEMMAP_62", 202 },
        { "MEMMAP_63", 203 },
        { "AIC_ERROR_0", 204 },
        { "AIC_ERROR_1", 205 },
        { "AIC_ERROR_2", 206 },
        { "AIC_ERROR_3", 207 },
        { "AIC_ERROR_4", 208 },
        { "AIC_ERROR_5", 209 },
        { "AIC_ERROR_MASK_0", 210 },
        { "AIC_ERROR_MASK_1", 211 },
        { "AIC_ERROR_MASK_2", 212 },
        { "AIC_ERROR_MASK_3", 213 },
        { "AIC_ERROR_MASK_4", 214 },
        { "AIC_ERROR_MASK_5", 215 },
        { "KIS_SU_PRELOAD_SAT_MODE", 216 },
        { "UNDE", 217 },
    };

private:
    GlobalPvParams() = default;
    ~GlobalPvParams() = default;
};

using ArchiRegPairList = const std::vector<std::pair<std::uint32_t, uint8_t*>>;

class ModelFactory : public PvFactoryBase {
public:
    static ModelFactory& Instance()
    {
        static ModelFactory instance;
        return instance;
    }
    std::vector<uint8_t>& GetPreg(uint8_t index);
    std::vector<uint8_t>& GetFstreg();
    uint8_t GetNewPregIndex();
    void SetSprFMatrixB(uint64_t sprFMatrixB);
    uint64_t GetSprFMatrixB() const;
    void SetSprQuantPre(uint64_t sprQuantPre);
    uint64_t GetSprQuantPre() const;
    void SetSprFpc(uint64_t sprFpc);
    uint64_t GetSprFpc() const;
    void SetSprNdPara(uint64_t sprNdPara);
    uint64_t GetSprNdPara() const;

    int32_t GetArchiRegister(RecRegType regType, uint32_t index, uint8_t* value) const;
    int32_t GetArchiRegisters(RecRegType regType, const ArchiRegPairList& regPairList) const;
    int32_t SetArchiRegister(RecRegType regType, uint32_t index, uint8_t* value) const;
    int32_t SetArchiRegisters(RecRegType regType, const ArchiRegPairList& regPairList) const;

    int32_t GetSPRRegister(const char* registerName, uint64_t* value) const override;

    int32_t SetInput(uint64_t writeMemAddr, PVMemScope srcScope, void* src, uint64_t srcLen) const;
    int32_t Run(uint32_t instrValue) const; // for dma instr
    int32_t Run(std::vector<uint32_t> instrValues, uint32_t instrLen) const; // for instr except dma
    int32_t GetOutput(uint64_t readMemAddr, PVMemScope dstScope, void* dst, uint64_t dstLen) const;

    void SetSubCoreId(uint32_t subCoreId = 1);
    void* deqTensor_ = nullptr;
    void* biasTensor_ = nullptr;
    void* indexMatrix_ = nullptr;
    uint64_t atomicDType_ = 0;

private:
    uint64_t sprFMatrixB_ = 0;
    uint64_t sprQuantPre_ = 0;
    uint64_t sprFpc_ = 0;
    uint64_t sprNdPara_ = 0;

    ModelFactory();
    ~ModelFactory() override;

    int32_t SetGPRRegister(uint64_t registerName, uint64_t value) const override;
    int32_t SetSPRRegister(const char* registerName, uint64_t value) const override;
    uint32_t subCoreId_ = 1;
    uint32_t coreId_ = 0;
    uint32_t pregCnt = 1;
    std::vector<std::vector<uint8_t>> preg = std::vector(256, std::vector<uint8_t>(32, 0));
    std::vector<uint8_t> fstreg = {0};
};
} // namespace AscendC

#endif // ASCEND610LITE_PV_FACTORY_H