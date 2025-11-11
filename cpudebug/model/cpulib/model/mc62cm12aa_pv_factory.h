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
 * \file mc62cm12aa_pv_factory.h
 * \brief
 */

#ifndef MC62CM12AA_PV_FACTORY_H
#define MC62CM12AA_PV_FACTORY_H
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
        { "RELU_ALPHA", 61 },
        { "VPIPE", 62 },
        { "MAX_MIN_CNT", 63 },
        { "FPC", 64 },
        { "QUANT_PRE", 65 },
        { "QUANT_POST", 66 },
        { "SYS_VA_BASE", 67 },
        { "STACK_PHY_BASE", 68 },
        { "VSP", 69 },
        { "PAD_VAL_OUTTOUB", 70 },
        { "MOV_PAD_VAL", 71 },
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
        { "FIX_CLIP_RELU", 100 },
        { "LOOP4_PARA", 101 },
        { "CHANNEL_PARA", 102 },
        { "ELT_ANTIQ_PARA", 103 },
        { "L3D_RPT_B", 104 },
        { "LOOP_SIZE_OUTTOUB", 105 },
        { "LOOP1_STRIDE_OUTTOUB", 106 },
        { "LOOP2_STRIDE_OUTTOUB", 107 },
        { "PAD_VAL_OUTTOL1", 108 },
        { "LOOP_SIZE_OUTTOL1", 109 },
        { "LOOP1_STRIDE_OUTTOL1", 110 },
        { "LOOP2_STRIDE_OUTTOL1", 111 },
        { "LOOP_SIZE_UBTOOUT", 112 },
        { "LOOP1_STRIDE_UBTOOUT", 113 },
        { "LOOP2_STRIDE_UBTOOUT", 114 },
        { "LOOP_SIZE_L1TOOUT", 115 },
        { "LOOP1_STRIDE_L1TOOUT", 116 },
        { "LOOP2_STRIDE_L1TOOUT", 117 },
        { "PAD_CNT_NDDMA", 118 },
        { "PAD_VAL_NDDMA", 119 },
        { "LOOP0_STRIDE_NDDMA", 120 },
        { "LOOP1_STRIDE_NDDMA", 121 },
        { "LOOP2_STRIDE_NDDMA", 122 },
        { "LOOP3_STRIDE_NDDMA", 123 },
        { "LOOP4_STRIDE_NDDMA", 124 },
        { "PADDING_B", 125 },
        { "MTE2_QTABLE0", 126 },
        { "MTE2_NZ_PARA", 127 },
        { "FIXP_NZ_PARA", 128 },
        { "KERNEL", 129 },
        { "MATRIX_PARA", 130 },
        { "MTE2_QTABLE1", 131 },
        { "FM_STEP_POS", 132 },
        { "MTE2_SRC_PARA", 133 },
        { "FIXP_LOOPENHANCE_PARA", 134 },
        { "CUBE_STRIDE_PARA", 135 },
        { "GROUPID", 136 },
        { "GROUPDIM", 137 },
        { "GROUPBLOCKID", 138 },
        { "GROUPBLOCKDIM", 139 },
        { "SHMEM_SZ", 140 },
        { "ONLY_COREID", 141 },
        { "M_PADDING", 142 },
        { "STACKID", 143 },
        { "M_FMATRIX", 144 },
        { "M_FMATRIX_DUAL_0", 145 },
        { "M_FMATRIX_DUAL_1", 146 },
        { "M_FPC", 147 },
        { "M_QUANT_PRE", 148 },
        { "M_QUANT_POST", 149 },
        { "M_RELU_ALPHA", 150 },
        { "M_ELT_SRC_PARA", 151 },
        { "M_ELT_ANTIQ_PARA", 152 },
        { "UPSCALE_PARA", 153 },
        { "ITM_IMAGE_PARA", 154 },
        { "AST_REG_0", 155 },
        { "AST_REG_1", 156 },
        { "AST_REG_2", 157 },
        { "AST_REG_3", 158 },
        { "AST_SCB_0", 159 },
        { "AST_SCB_1", 160 },
        { "AST_SCB_2", 161 },
        { "AST_SCB_3", 162 },
        { "BMU_SEGM_UB", 163 },
        { "BMU_SEGM_L1", 164 },
        { "BMU_SEGM_L0A", 165 },
        { "BMU_SEGM_L0B", 166 },
        { "BMU_SEGM_L0C", 167 },
        { "BMU_SEGM_FB", 168 },
        { "BMU_SEGM_BT", 169 },
        { "BMU_SEGM_PT", 170 },
        { "DTC_PARA", 171 },
        { "ITM_ANCHOR0", 172 },
        { "ITM_ANCHOR1", 173 },
        { "MASK0", 174 },
        { "MASK1", 175 },
        { "UNZIP_INDX_BASE", 176 },
        { "UNZIP_INDX_LEN", 177 },
        { "CMPMASK0", 178 },
        { "CMPMASK1", 179 },
        { "AIC_ERROR_MASK", 180 },
        { "CUBE_CTRL_0", 181 },
        { "CUBE_CTRL_1", 182 },
        { "SMMU_STREAMID", 183 },
        { "SMMU_SUBSTREAMID", 184 },
        { "TASK_CFG_0", 185 },
        { "MEMMAP_0", 186 },
        { "MEMMAP_1", 187 },
        { "MEMMAP_2", 188 },
        { "MEMMAP_3", 189 },
        { "MEMMAP_4", 190 },
        { "MEMMAP_5", 191 },
        { "MEMMAP_6", 192 },
        { "MEMMAP_7", 193 },
        { "MEMMAP_8", 194 },
        { "MEMMAP_9", 195 },
        { "MEMMAP_10", 196 },
        { "MEMMAP_11", 197 },
        { "MEMMAP_12", 198 },
        { "MEMMAP_13", 199 },
        { "MEMMAP_14", 200 },
        { "MEMMAP_15", 201 },
        { "MEMMAP_16", 202 },
        { "MEMMAP_17", 203 },
        { "MEMMAP_18", 204 },
        { "MEMMAP_19", 205 },
        { "MEMMAP_20", 206 },
        { "MEMMAP_21", 207 },
        { "MEMMAP_22", 208 },
        { "MEMMAP_23", 209 },
        { "MEMMAP_24", 210 },
        { "MEMMAP_25", 211 },
        { "MEMMAP_26", 212 },
        { "MEMMAP_27", 213 },
        { "MEMMAP_28", 214 },
        { "MEMMAP_29", 215 },
        { "MEMMAP_30", 216 },
        { "MEMMAP_31", 217 },
        { "MEMMAP_32", 218 },
        { "MEMMAP_33", 219 },
        { "MEMMAP_34", 220 },
        { "MEMMAP_35", 221 },
        { "MEMMAP_36", 222 },
        { "MEMMAP_37", 223 },
        { "MEMMAP_38", 224 },
        { "MEMMAP_39", 225 },
        { "MEMMAP_40", 226 },
        { "MEMMAP_41", 227 },
        { "MEMMAP_42", 228 },
        { "MEMMAP_43", 229 },
        { "MEMMAP_44", 230 },
        { "MEMMAP_45", 231 },
        { "MEMMAP_46", 232 },
        { "MEMMAP_47", 233 },
        { "MEMMAP_48", 234 },
        { "MEMMAP_49", 235 },
        { "MEMMAP_50", 236 },
        { "MEMMAP_51", 237 },
        { "MEMMAP_52", 238 },
        { "MEMMAP_53", 239 },
        { "MEMMAP_54", 240 },
        { "MEMMAP_55", 241 },
        { "MEMMAP_56", 242 },
        { "MEMMAP_57", 243 },
        { "MEMMAP_58", 244 },
        { "MEMMAP_59", 245 },
        { "MEMMAP_60", 246 },
        { "MEMMAP_61", 247 },
        { "MEMMAP_62", 248 },
        { "MEMMAP_63", 249 },
        { "AIC_ERROR_0", 250 },
        { "AIC_ERROR_1", 251 },
        { "AIC_ERROR_2", 252 },
        { "AIC_ERROR_3", 253 },
        { "AIC_ERROR_4", 254 },
        { "AIC_ERROR_5", 255 },
        { "AIC_ERROR_MASK_0", 256 },
        { "AIC_ERROR_MASK_1", 257 },
        { "AIC_ERROR_MASK_2", 258 },
        { "AIC_ERROR_MASK_3", 259 },
        { "AIC_ERROR_MASK_4", 260 },
        { "AIC_ERROR_MASK_5", 261 },
        { "KIS_SU_PRELOAD_SAT_MODE", 262 },
        { "SU_LSU_CTRL", 263 },
        { "KIS_TASK_CFG", 264 },
        { "ELT_MUL_PARA", 265 },
        { "INVERSE_GAMMA_SHIFT", 266 },
        { "IMPROVE_GAMMA_SHIFT", 267 },
        { "XGAMMA_PATTERN", 268 },
        { "UNDEF", 269 },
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
    void SetScatterDstTensor(uint64_t dst, const uint32_t length) {
        (void)(dst);
        (void)(length);
    }
    void SetDataExp0(uint64_t expConfig) {
        (void)(expConfig);
    }
    void SetDataExp1(uint64_t expConfig) {
        (void)(expConfig);
    }
    void SetDataExp2(uint64_t expConfig) {
        (void)(expConfig);
    }
    void SetDataExp3(uint64_t expConfig) {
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
    void SetMte2QTable0(uint64_t config);
    void SetMte2QTable1(uint64_t config);
    int32_t GetMte2SrcPara() const;
    uint64_t GetMte2QTable0() const;
    uint64_t GetMte2QTable1() const;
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
    int32_t sprMte2Qtable0_ = 0;
    int32_t sprMte2Qtable1_ = 0;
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

#endif // MC62CM12AA_pv_factory
