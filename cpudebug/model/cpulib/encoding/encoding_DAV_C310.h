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
 * \file encoding_DAV_C310.h
 * \brief
 */
#ifndef ASCENDC_ENCODING_DAV_C310_H
#define ASCENDC_ENCODING_DAV_C310_H
#include <vector>
#include <string>
#include "kernel_utils.h"
#include "kernel_struct_mm.h"
#include "kernel_struct_proposal.h"

namespace AscendC {
namespace encoding {
constexpr uint32_t SREG_B32_START = 64;
// v300 Shared Registers encoding
// S0~S63 are 16bit width, 6bit encoding: {1'b0, x[5:1]}
// S64~S95 are 32bit width, 6bit encoding: {1'b1, x[4:0]}
inline uint8_t Sreg6bitEncoding(const uint8_t sxIdx)
{
    if (sxIdx < SREG_B32_START) {
        return sxIdx >> 1;
    } else {
        return 0x20 | (sxIdx & 0x1f);
    }
}

// v300 Shared Registers encoding
// S0~S63 are 16bit width, 7bit encoding: {1'b0, x[5:0]}
// S64~S95 are 32bit width, 7bit encoding: {1'b1, x[4:0],1'b0}
inline uint8_t Sreg7bitEncoding(const uint8_t sxIdx)
{
    if (sxIdx < SREG_B32_START) {
        return sxIdx;
    } else {
        return 0x40 | ((sxIdx & 0x1f) << 1);
    }
}

class GlobalParams {
public:
    static GlobalParams &Instance()
    {
        static GlobalParams instance;
        return instance;
    }
    const std::map<std::string, std::vector<int>> atomicMap{
        {"none", {0, 0, 0}},
        {"f32", {1, 0, 0}},
        {"f16", {0, 1, 0}},
        {"s16", {1, 1, 0}},
        {"s32", {0, 0, 1}},
        {"s8", {1, 0, 1}},
        {"bf16", {0, 1, 1}},
    };
    const std::map<AscendC::AtomicType, std::vector<int>> atomicOpTypeMap{
        {SUM, {0, 0}},
        {MAX, {1, 0}},
        {MIN, {0, 1}},
    };
    const std::map<std::string, uint8_t> dataTypeMap{
        {"u8", 0b000},
        {"s8", 0b001},
        {"u16", 0b010},
        {"s16", 0b011},
        {"u32", 0b100},
        {"s32", 0b101},
        {"f16", 0b110},
        {"f32", 0b111},
        {"bf16", 0b1000},
    };
    const std::map<std::string, uint8_t> dataBtypeMap{
        {"b8", 0b00},
        {"u8", 0b00},
        {"s8", 0b00},
        {"b16", 0b01},
        {"u16", 0b01},
        {"s16", 0b01},
        {"f16", 0b01},
        {"bf16", 0b01},
        {"b32", 0b10},
        {"u32", 0b10},
        {"s32", 0b10},
        {"f32", 0b10},
        {"s64", 0b11},
        {"u64", 0b11},
    };
    const std::map<std::string, uint8_t> ftypeMap{
        {"f16_0", 0b000},
        {"f32_0", 0b100},
        {"f16_1", 0b001},
        {"f32_1", 0b101},
    };
    const std::map<uint8_t, uint8_t> postUpdateMap{
        {0, 0b0},
        {Literal::POST_UPDATE, 0b1},
    };
    const std::map<uint8_t, uint8_t> partMap{
        {Literal::LOWER, 0b0},
        {Literal::HIGHER, 0b1},
    };
    const std::map<uint8_t, uint8_t> pldsDistMap{
        {Literal::NORM, 0b00},
        {Literal::US, 0b01},
        {Literal::DS, 0b10}
    };
    const std::map<uint8_t, uint8_t> psetDistMap{
        {Literal::PAT_ALL, 0b0000},
        {Literal::PAT_VL8, 0b0101},
        {Literal::PAT_VL16, 0b0110},
        {Literal::PAT_VL32, 0b0111},
        {Literal::PAT_ALLF, 0b1111},
    };
    const std::map<uint8_t, uint8_t> vldsDistMap{
        {Literal::NORM, 0b00000},
        {Literal::BRC_B8, 0b00001},
        {Literal::BRC_B16, 0b00010},
        {Literal::BRC_B32, 0b00011},
        {Literal::UNPK_B8, 0b01101},
        {Literal::UNPK4_B8, 0b10100},
        {Literal::UNPK_B16, 0b01110},
        {Literal::UNPK_B32, 0b10010}
    };
    const std::map<uint8_t, uint8_t> vstsDistMap{
        {Literal::NORM_B8, 0b0000},
        {Literal::NORM_B16, 0b0001},
        {Literal::NORM_B32, 0b0010},
        {Literal::ONEPT_B8, 0b0011},
        {Literal::ONEPT_B16, 0b0100},
        {Literal::ONEPT_B32, 0b0101},
        {Literal::PK_B16, 0b0110},
        {Literal::PK_B32, 0b0111},
        {Literal::PK4_B32, 0b1100},
        {Literal::PK_B64, 0b1010}
    };
    const std::map<std::string, uint8_t> dataCopySrcIDMap{
        {"L0C16", 0b0000},
        {"UB", 0b0001},
        {"OUT", 0b0010},
        {"L0C32", 0b0011},
        {"L1", 0b0100},
        {"L0CV16", 0b0101},
        {"L0CV32", 0b0110},
        {"L0CSC32", 0b1000},
        {"L0CDPf16", 0b1001},
        {"L0CDPf32", 0b1010},
    };
    const std::map<std::string, uint8_t> dataCopyDstIDMap{
        {"L0C16", 0b0000},
        {"UB", 0b0001},
        {"OUT", 0b0010},
        {"L0C32", 0b0011},
        {"L1", 0b0100},
        {"BT", 0b0101},
    };
    const std::map<std::string, uint8_t> vcopyDataTypeMap{
        {"uint16_t", 0b001},
        {"int16_t", 0b001},
        {"uint32_t", 0b010},
        {"int32_t", 0b010},
    };
    const std::map<std::string, uint8_t> vecUnaryOp1Map{
        {"vabs", 0b0},
        {"vrec", 0b0},
        {"vrsqrt", 0b1},
        {"vrelu", 0b0},
        {"vsqrt", 0b0},
        {"vln", 0b1},
        {"vexp", 0b0},
        {"vnot", 0b1},
        {"vneg", 0b0},
    };
    const std::map<std::string, uint8_t> vecUnaryGrp3Map{
        {"vabs", 0b110},
        {"vrec", 0b110},
        {"vrsqrt", 0b110},
        {"vrelu", 0b110},
        {"vsqrt", 0b101},
        {"vln", 0b101},
        {"vexp", 0b101},
        {"vnot", 0b000},
        {"vneg", 0b110},
    };
    const std::map<std::string, uint8_t> vecUnaryVmIndexMap{
        {"vabs", 0b0},
        {"vrec", 0b1},
        {"vrsqrt", 0b1},
        {"vrelu", 0b1},
        {"vsqrt", 0b0},
        {"vln", 0b0},
        {"vexp", 0b0},
        {"vnot", 0b0},
        {"vneg", 0b0},
    };
    const std::map<std::string, uint8_t> vecUnaryOp3Map{
        {"vabs", 0b0},
        {"vrec", 0b0},
        {"vrsqrt", 0b0},
        {"vrelu", 0b1},
        {"vsqrt", 0b0},
        {"vln", 0b0},
        {"vexp", 0b1},
        {"vnot", 0b1},
        {"vneg", 0b1},
    };
    const std::map<std::string, uint8_t> ppackOp1Map{
        {"ppack", 0b01010},
        {"punpack", 0b01011},
    };
    const std::map<std::string, uint8_t> vpackOp1Map{
        {"vpack", 0b0110},
        {"vzunpack", 0b1000},
        {"vsunpack", 0b1001},
    };
    const std::map<std::string, uint8_t> intlvOp1Map{
        {"vintlv", 0b00000},
        {"vdintlv", 0b00001},
        {"pintlv", 0b01101},
        {"pdintlv", 0b01110},
    };
    const std::map<uint8_t, uint8_t> castRndMap{
        {0, 0b000},
        {Literal::ROUND_R, 0b000},
        {Literal::ROUND_A, 0b001},
        {Literal::ROUND_F, 0b010},
        {Literal::ROUND_C, 0b011},
        {Literal::ROUND_Z, 0b100},
        {Literal::ROUND_O, 0b101},
        {Literal::ROUND_H, 0b110},
    };
    const std::map<uint8_t, uint8_t> castSatMap{
        {0, 0b0},
        {Literal::RS_DISABLE, 0b0},
        {Literal::RS_ENABLE, 0b1},
    };
    const std::map<uint8_t, uint8_t> castPpPartMap{
        {0, 0b0},
        {Literal::PART_EVEN, 0b0},
        {Literal::PART_ODD, 0b1},
        {Literal::PART_P0, 0b00},
        {Literal::PART_P1, 0b01},
        {Literal::PART_P2, 0b10},
        {Literal::PART_P3, 0b11},
    };
    const std::map<std::string, uint8_t> vcvtOp1Map{
        {"VCVTFI", 0b00},
        {"VCVTFF", 0b01},
        {"VCVTIF", 0b10},
        {"VCVTII", 0b11},
        {"VCVTFF2", 0b00},
    };
    const std::map<std::string, uint8_t> vcvtFIDataTypeMap{
        {"f322s64", 0b00111},
        {"f322s32", 0b00101},
        {"f322s16", 0b00011},
        {"f162s32", 0b01101},
        {"f162s16", 0b01011},
        {"f162s8", 0b01001},
        {"f162u8", 0b01000},
        {"bf162s32", 0b10101},
        {"f162s4x2", 0b01110},
    };
    const std::map<std::string, uint8_t> vcvtFFDataTypeMap{
        {"f322f16", 0b0001},
        {"f322bf16", 0b0010},
        {"f162f32", 0b0100},
        {"bf162f32", 0b1000},
        {"f322hif8", 0b00011},
        {"hif82f32", 0b01100},
        {"f322f8e4m3", 0b10010},
        {"f322f8e5m2", 0b10011},
        {"f8e4m32f32", 0b11000},
        {"f8e5m22f32", 0b11100},
        {"f162hif8", 0b00111},
        {"hif82f16", 0b01101},
        {"f162bf16", 0b00110},
        {"bf162f16", 0b01001},

    };

    const std::map<std::string, uint8_t> vcvtFF2DataTypeMap{
        {"bf162f4e2m1", 0b100},
        {"bf162f4e1m2", 0b101},
        {"f4e2m12bf16", 0b000},
        {"f4e1m22bf16", 0b001},
    };

    const std::map<std::string, uint8_t> vcvtIFDataTypeMap{
        {"u82f16", 0b00001},
        {"s82f16", 0b00101},
        {"s162f16", 0b01101},
        {"s162f32", 0b01100},
        {"s322f32", 0b10100},
        {"s642f32", 0b11100},
        {"s4x22f16", 0b11001},
        {"s4x22bf16", 0b11010},
    };
    const std::map<std::string, uint8_t> vcvtIIDataTypeMap{
        {"s322s64", 0b101111},
        {"s322s16", 0b101011},
        {"s642s32", 0b111101},
        {"u162u8", 0b010000},
        {"s162u8", 0b011000},
        {"u322u16", 0b100010},
        {"u322s16", 0b100011},
        {"s322u16", 0b101010},
        {"s322s16", 0b101011},
        {"u82u16", 0b000010},
        {"s82s16", 0b001011},
        {"u162u32", 0b010100},
        {"s162u32", 0b011100},
        {"s162s32", 0b011101},
        {"u82u32", 0b000100},
        {"s82s32", 0b001101},
        {"u322u8", 0b100000},
        {"s322u8", 0b101000},
        {"s4x22s16", 0b110011},
    };
    const std::map<std::string, uint8_t> vtrcDataTypeMap{
        {"f322f32", 0b111},
        {"f162f16", 0b110},
        {"bf162bf16", 0b000},
    };
    const std::map<std::string, uint8_t> cmpOpMap{
        {"vcmp_eq", 0b000},
        {"vcmp_ne", 0b001},
        {"vcmp_lt", 0b010},
        {"vcmp_gt", 0b011},
        {"vcmp_ge", 0b100},
        {"vcmp_le", 0b101},
    };
    const std::map<std::string, uint8_t> cmpsOpMap{
        {"vcmps_eq", 0b000},
        {"vcmps_ne", 0b001},
        {"vcmps_lt", 0b010},
        {"vcmps_gt", 0b011},
        {"vcmps_ge", 0b100},
        {"vcmps_le", 0b101},
    };
    const std::map<std::string, uint8_t> vecOp3Map{
        {"vadd", 0b0000000},
        {"vsub", 0b0000001},
        {"vmax", 0b0000010},
        {"vmin", 0b0000011},
        {"vand", 0b1010000},
        {"vor", 0b1010001},
        {"vdiv", 0b1011011},
        {"vmul", 0b1000000},
        {"vmula", 0b1000001},
        {"vmull", 0b1000110},
        {"vxor", 0b1010000},
        {"vaddc", 0b0010000},
        {"vaddcs", 0b0010010},
        {"vsubc", 0b0010001},
        {"vsubcs", 0b0010011},
        {"vshl", 0b1000011},
        {"vshr", 0b1000100},
        {"vmadd", 0b1000010},
        {"vabsdif", 0b0000100},
        {"vexpdif", 0b1011010},
        {"vprelu", 0b1000011},
    };
    const std::map<std::string, uint8_t> vecMovOpaMap{
        {"vadd", 0b10},
        {"vsub", 0b10},
        {"vmax", 0b10},
        {"vmin", 0b10},
        {"vand", 0b00},
        {"vor", 0b00},
        {"vdiv", 0b01},
        {"vmul", 0b00},
        {"vmula", 0b00},
        {"vmull", 0b00},
        {"vxor", 0b01},
        {"vaddc", 0b00},
        {"vaddcs", 0b00},
        {"vsubc", 0b00},
        {"vsubcs", 0b00},
        {"vshl", 0b10},
        {"vshr", 0b10},
        {"vmadd", 0b00},
        {"vabsdif", 0b10},
        {"vexpdif", 0b11},
        {"vprelu", 0b00},
    };
    const std::map<std::string, uint8_t> scalarOp3Map{
        {"vadds", 0b000},
        {"vmaxs", 0b001},
        {"vmins", 0b010},
        {"vmuls", 0b000},
        {"vlrelu", 0b010},
        {"vshls", 0b101},
        {"vshrs", 0b110},
        {"vmulscvt", 0b111}
    };
    const std::map<std::string, uint8_t> scalarNdopMap{
        {"vadds", 0b1},
        {"vmaxs", 0b1},
        {"vmins", 0b1},
        {"vmuls", 0b1},
        {"vlrelu", 0b1},
        {"vshls", 0b1},
        {"vshrs", 0b1},
        {"vmulscvt", 0b1}
    };
    const std::map<std::string, uint8_t> scalarGrp2Map{
        {"vadds", 0b10},
        {"vmaxs", 0b10},
        {"vmins", 0b10},
        {"vmuls", 0b00},
        {"vlrelu", 0b00},
        {"vshls", 0b00},
        {"vshrs", 0b00},
        {"vmulscvt", 0b00}
    };
    const std::map<std::string, uint8_t> scalarGrp1Map{
        {"vadds", 0b0},
        {"vmaxs", 0b0},
        {"vmins", 0b0},
        {"vmuls", 0b1},
        {"vlrelu", 0b1},
        {"vshls", 0b1},
        {"vshrs", 0b1},
        {"vmulscvt", 0b1}
    };
    const std::map<std::string, uint8_t> pregOp3Map{
        {"pand", 0b1010010},
        {"por", 0b1010011},
        {"pxor", 0b1010100},
        {"pnot", 0b1010101},
        {"psel", 0b1010100},
        {"pset", 0b1010101},
    };
    const std::map<std::string, uint8_t> pregOp2Map{
        {"pand", 0b01},
        {"por", 0b01},
        {"pxor", 0b00},
        {"pnot", 0b00},
        {"psel", 0b01},
        {"pset", 0b01},
    };
private:
    GlobalParams() = default;
    ~GlobalParams() = default;
};
const uint32_t SHIFT_2_BIT = 2;
const uint32_t SHIFT_3_BIT = 3;
const uint32_t SHIFT_5_BIT = 5;

const uint32_t CRMODE_F32_TO_F16_NONE_OFFSET = 1;
const uint32_t CRMODE_F32_TO_F16_RELU_OFFSET = 2;
const uint32_t CRMODE_S32_TO_F16_NONE_OFFSET = 3;

const uint32_t PAD_MODE1_OFFSET = 1;
const uint32_t PAD_MODE2_OFFSET = 2;
const uint32_t PAD_MODE3_OFFSET = 3;

const uint32_t PDDING_SIZE_LEFT_INDEX = 0;
const uint32_t PDDING_SIZE_RIGHT_INDEX = 1;
const uint32_t PDDING_SIZE_TOP_INDEX = 2;
const uint32_t PDDING_SIZE_BOTTOM_INDEX = 3;

const uint32_t MRG4_SORT_REGION_PROPOSALS_QUE1 = 0;
const uint32_t MRG4_SORT_REGION_PROPOSALS_QUE2 = 1;
const uint32_t MRG4_SORT_REGION_PROPOSALS_QUE3 = 2;
const uint32_t MRG4_SORT_REGION_PROPOSALS_QUE4 = 3;

struct VecBinaryEncoding {
    union {
        uint32_t instrValue;
        struct {
            uint32_t op3 : 7;
            uint32_t type : 3;
            uint32_t pgIndex : 3;
            uint32_t vmIndex : 5;
            uint32_t dstRegType : 2;
            uint32_t vnIndex : 5;
            uint32_t vdIndex : 5;
            uint32_t op2 : 2;
        };
    };

    VecBinaryEncoding(std::string intriName, std::string dataType, uint8_t dstIndex, uint8_t src0Index,
        uint8_t src1Index, uint8_t pgIndexIn)
        : pgIndex(pgIndexIn),
          vmIndex(src1Index),
          vnIndex(src0Index),
          vdIndex(dstIndex),
          op2(0b10)
    {
        (void)(intriName);
        op3 = GlobalParams::Instance().vecOp3Map.at(intriName);
        dstRegType = GlobalParams::Instance().vecMovOpaMap.at(intriName);
        if (intriName == "vand" || intriName == "vor"  || intriName == "vxor") {
            type = GlobalParams::Instance().dataBtypeMap.at(dataType);
        } else if (intriName == "vexpdif") {
            type = GlobalParams::Instance().ftypeMap.at(dataType);
        } else {
            uint8_t dataTypeEncode = GlobalParams::Instance().dataTypeMap.at(dataType);
            type = dataTypeEncode & 0b111;
            if (intriName != "vdiv") {
                // for bf16, type[3]->encode[18], type[2:0]->encode[9:7]
                dstRegType |= (dataTypeEncode >> SHIFT_3_BIT);
            }
        }
    }
};

struct VecBinaryCarryEncoding {
    union {
        uint32_t instrValue;
        struct {
            uint32_t op3 : 7;
            uint32_t pdIndex : 3;
            uint32_t pgIndex : 3;
            uint32_t vmIndex : 5;
            uint32_t dstRegType : 2;
            uint32_t vnIndex : 5;
            uint32_t vdIndex : 5;
            uint32_t op2 : 2;
        };
    };

    VecBinaryCarryEncoding(std::string intriName, uint8_t pdIndexIn, uint8_t dstIndex, uint8_t src0Index,
        uint8_t src1Index, uint8_t pgIndexIn)
        : pdIndex(pdIndexIn), pgIndex(pgIndexIn),
          vmIndex(src1Index),
          vnIndex(src0Index),
          vdIndex(dstIndex),
          op2(0b10)
    {
        op3 = GlobalParams::Instance().vecOp3Map.at(intriName);
        dstRegType = GlobalParams::Instance().vecMovOpaMap.at(intriName);
    }
};

struct ScalarBinaryEncoding {
    union {
        uint32_t instrValue;
        struct {
            uint32_t op3 : 3;
            uint32_t ndop : 1;
            uint32_t grp2 : 2;
            uint32_t grp1 : 1;
            uint32_t type : 3;
            uint32_t pgIndex : 3;
            uint32_t sm : 7;
            uint32_t vnIndex : 5;
            uint32_t vdIndex : 5;
            uint32_t op2 : 2;
        };
    };
 
    ScalarBinaryEncoding(std::string intriName, std::string dataType, uint8_t dstIndex, uint8_t src0Index,
        uint8_t smIndex, uint8_t pgIndexIn)
        : pgIndex(pgIndexIn),
          vnIndex(src0Index),
          vdIndex(dstIndex),
          op2(0b10)
    {
        (void)(intriName);
        op3 = GlobalParams::Instance().scalarOp3Map.at(intriName);
        ndop = GlobalParams::Instance().scalarNdopMap.at(intriName);
        grp2 = GlobalParams::Instance().scalarGrp2Map.at(intriName);
        grp1 = GlobalParams::Instance().scalarGrp1Map.at(intriName);
        uint8_t dataTypeEncode = GlobalParams::Instance().dataTypeMap.at(dataType);
        type = dataTypeEncode & 0b111;
        if (intriName == "vadds" || intriName == "vmaxs" || intriName == "vmins") {
            // for bf16, type[3]->encode[4], type[2:0]->encode[9:7]
            grp2 |= (dataTypeEncode >> SHIFT_3_BIT);
        }
        sm = Sreg7bitEncoding(smIndex);
    }
};

struct AbsIntegerEncoding {
    union {
        uint32_t instrValue;
        struct {
            uint32_t op3 : 5;
            uint32_t op1 : 1;
            uint32_t grp : 1;
            uint32_t type : 3;
            uint32_t pgIndex : 3;
            uint32_t vmIndex : 5;
            uint32_t dstRegType : 2;
            uint32_t vnIndex : 5;
            uint32_t vdIndex : 5;
            uint32_t op2 : 2;
        };
    };

    AbsIntegerEncoding(std::string intriName, std::string dataType, uint8_t dstIndex, uint8_t srcIndex, uint8_t pgIndexIn)
        : op3(0b01001),
          op1(0b0),
          grp(0b0),
          pgIndex(pgIndexIn),
          vmIndex(0b0),
          dstRegType(0b10),
          vnIndex(srcIndex),
          vdIndex(dstIndex),
          op2(0b10)
    {
        (void)(intriName);
        type = GlobalParams::Instance().dataTypeMap.at(dataType);
    }
};

struct AxpyEncoding {
    union {
        uint32_t instrValue;
        struct {
            uint32_t op3 : 7;
            uint32_t type : 3;
            uint32_t pgIndex : 3;
            uint32_t sm : 7;
            uint32_t vnIndex : 5;
            uint32_t vdIndex : 5;
            uint32_t op2 : 2;
        };
    };
    AxpyEncoding(std::string intriName, std::string dataType, uint8_t dstIndex, uint8_t src0Index,
        uint8_t smIndex, uint8_t pgIndexIn)
        : pgIndex(pgIndexIn),
          vnIndex(src0Index),
          vdIndex(dstIndex),
          op2(0b10),
          op3(0b1001001)
    {
        (void)(intriName);
        type = GlobalParams::Instance().dataTypeMap.at(dataType);
        sm = Sreg7bitEncoding(smIndex);
    }
};

// for vabs only support floating point. vabs with integer should use VecBinaryEncoding (src1Index = 0)
struct VecUnaryEncoding {
    union {
        uint32_t instrValue;
        struct {
            uint32_t op1 : 1; // instr相关
            uint32_t grp3 : 3; // instr相关
            uint32_t grp2 : 2; // 固定为01
            uint32_t grp1 : 1; // 固定为1
            uint32_t type : 3; // 用map获得数据类型
            uint32_t pgIndex : 3; // 输入
            uint32_t vmIndex : 5; // instr相关
            uint32_t op3 : 1; // instr相关
            uint32_t op4 : 1; // 固定为0
            uint32_t vnIndex : 5; // 输入
            uint32_t vdIndex : 5; // 输入
            uint32_t op2 : 2; // 固定为10
        };
    };

    VecUnaryEncoding(std::string intriName, std::string dataType, uint8_t dstIndex, uint8_t srcIndex, uint8_t pgIndexIn)
        : grp2(0b01),
          grp1(0b1),
          pgIndex(pgIndexIn),
          op4(0b0),
          vnIndex(srcIndex),
          vdIndex(dstIndex),
          op2(0b10)
    {
        (void)(intriName);
        if (intriName == "vnot") {
            type = GlobalParams::Instance().dataBtypeMap.at(dataType);
        } else {
            type = GlobalParams::Instance().dataTypeMap.at(dataType);
        }
        op1 = GlobalParams::Instance().vecUnaryOp1Map.at(intriName);
        grp3 = GlobalParams::Instance().vecUnaryGrp3Map.at(intriName);
        vmIndex = GlobalParams::Instance().vecUnaryVmIndexMap.at(intriName);
        op3 = GlobalParams::Instance().vecUnaryOp3Map.at(intriName);
    }
};

struct FixL1ToFbEncoding {
    union {
        uint32_t instrValue;
        struct {
            uint32_t reserved0 : 7;
            uint32_t xm : 5;
            uint32_t xn : 5;
            uint32_t xd : 5;
            uint32_t reserved1 : 2;
            uint32_t reserved2 : 5;
            uint32_t op0 : 3;
        };
    };
    union {
        uint64_t xmValue;
        struct {
            uint64_t xmReserved : 4; // Xm[3:0]
            uint64_t nburst : 12;    // Xm[15:4]
            uint64_t burstLen : 16;  // Xm[31:16]
            uint64_t srcGap : 16;    // Xm[32:47]
            uint64_t dstGap : 16;    // Xm[48:63]
        };
    };

    FixL1ToFbEncoding(uint16_t nburstIn, uint16_t burstLenIn, uint16_t srcGapIn, uint16_t dstGapIn)
        : reserved0(0b0000000),
          xm(0b00001),
          xn(0b00010),
          xd(0b00011),
          reserved1(0b00),
          reserved2(0b00000),
          op0(0b110),

          xmReserved(0b0000),
          nburst(nburstIn),
          burstLen(burstLenIn),
          srcGap(srcGapIn),
          dstGap(dstGapIn)
    {}
};

struct DataCopyCubeEncoding {
    union {
        uint32_t instrValue;
        struct {
            uint32_t pad0ConvRelu0Bm : 1;
            uint32_t pad1ConvRelu1 : 1;
            uint32_t pad2ConvRelu2 : 1;
            uint32_t dstId : 4;
            uint32_t xm : 5;
            uint32_t xn : 5;
            uint32_t xd : 5;
            uint32_t pad4ConvRelu3 : 1;
            uint32_t srcID : 4;
            uint32_t op1 : 2;
            uint32_t op0 : 3;
        };
    };

    union {
        uint64_t xmValue;
        struct {
            uint64_t sid : 4;
            uint64_t nburst : 12;
            uint64_t burst : 16;
            uint64_t srcStride : 16;
            uint64_t dststride : 16;
        };
    };
    DataCopyCubeEncoding(uint8_t srcIDBits, uint8_t dstIDBits, uint8_t padMode, uint8_t crMode, uint8_t sidStoreMode,
        uint16_t nburstIn, uint16_t burstIn, uint16_t srcStrideIn, uint16_t dstStride, bool isOut2L1 = false)
        : pad0ConvRelu0Bm(crMode),
          pad1ConvRelu1(crMode >> CRMODE_F32_TO_F16_NONE_OFFSET),
          pad2ConvRelu2(crMode >> CRMODE_F32_TO_F16_RELU_OFFSET),
          dstId(dstIDBits),
          xm(0b00001),
          xn(0b00010),
          xd(0b00011),
          pad4ConvRelu3(crMode >> CRMODE_S32_TO_F16_NONE_OFFSET),
          srcID(srcIDBits),
          op1(0b10),
          op0(0b011),

          sid(sidStoreMode),
          nburst(nburstIn),
          burst(burstIn),
          srcStride(srcStrideIn),
          dststride(dstStride)
    {
        if (isOut2L1) {
            pad0ConvRelu0Bm = padMode;
            pad1ConvRelu1 = padMode >> PAD_MODE1_OFFSET;
            pad2ConvRelu2 = padMode >> PAD_MODE2_OFFSET;
            pad4ConvRelu3 = padMode >> PAD_MODE3_OFFSET;
        }
    }
};
struct DataCopyCubeND2NZEncoding {
    union {
        uint32_t instrValue;
        struct {
            uint32_t type : 2;
            uint32_t xt : 5;
            uint32_t xm : 5;
            uint32_t xn : 5;
            uint32_t xd : 5;
            uint32_t packed : 5;
            uint32_t op1 : 2;
            uint32_t op0 : 3;
        };
    };

    union {
        uint64_t xtValue;
        struct {
            uint64_t dValue : 21;
            uint64_t loop4SrcStride : 40;
            uint64_t smallc0En : 1;
            uint64_t reserved : 2;
        };
    };

    union {
        uint64_t xmValue;
        struct {
            uint64_t sid : 4;
            uint64_t loop1SrcStride : 40;
            uint64_t l2CacheCtl : 4;
            uint64_t nValue : 16;
        };
    };

    DataCopyCubeND2NZEncoding(uint8_t typeIn, uint8_t sidIn, uint64_t loop1SrcStrideIn, uint8_t l2CacheCtlIn,
        uint16_t nValueIn, uint32_t dValueIn, uint64_t loop4SrcStrideIn, bool smallc0EnIn)
        : type(typeIn),
          xt(0b00100),
          xm(0b00001),
          xn(0b00010),
          xd(0b00011),
          packed(0b01100),
          op1(0b01),
          op0(0b11),

          sid(sidIn),
          loop1SrcStride(loop1SrcStrideIn),
          l2CacheCtl(l2CacheCtlIn),
          nValue(nValueIn),
          dValue(dValueIn),
          loop4SrcStride(loop4SrcStrideIn),
          smallc0En(smallc0EnIn),
          reserved(0)
    {}
};

struct DataCopyCubeDN2NZEncoding {
    union {
        uint32_t instrValue;
        struct {
            uint32_t type : 2;
            uint32_t xt : 5;
            uint32_t xm : 5;
            uint32_t xn : 5;
            uint32_t xd : 5;
            uint32_t packed : 5;
            uint32_t op1 : 2;
            uint32_t op0 : 3;
        };
    };
 
    union {
        uint64_t xtValue;
        struct {
            uint64_t dValue : 21;
            uint64_t loop4SrcStride : 40;
            uint64_t smallc0En : 1;
            uint64_t reserved : 2;
        };
    };
 
    union {
        uint64_t xmValue;
        struct {
            uint64_t sid : 4;
            uint64_t loop1SrcStride : 40;
            uint64_t l2CacheCtl : 4;
            uint64_t nValue : 16;
        };
    };
 
    DataCopyCubeDN2NZEncoding(uint8_t typeIn, uint8_t sidIn, uint64_t loop1SrcStrideIn, uint8_t l2CacheCtlIn,
        uint16_t nValueIn, uint32_t dValueIn, uint64_t loop4SrcStrideIn, bool smallc0EnIn)
        : type(typeIn),
          xt(0b00100),
          xm(0b00001),
          xn(0b00010),
          xd(0b00011),
          packed(0b01000),
          op1(0b01),
          op0(0b11),
 
          sid(sidIn),
          loop1SrcStride(loop1SrcStrideIn),
          l2CacheCtl(l2CacheCtlIn),
          nValue(nValueIn),
          dValue(dValueIn),
          loop4SrcStride(loop4SrcStrideIn),
          smallc0En(smallc0EnIn),
          reserved(0)
    {}
};

struct DataCopyAlignV2SrcGmEncoding {
    union {
        uint32_t instrValue;
        struct {
            uint32_t type : 2;
            uint32_t xt : 5;
            uint32_t xm : 5;
            uint32_t xn : 5;
            uint32_t xd : 5;
            uint32_t path : 5;
            uint32_t op1 : 2;
            uint32_t op0 : 3;
        };
    };

    union {
        uint64_t xtValue;
        struct {
            uint64_t srcStride : 40;
            uint64_t dstStride : 21;
            uint64_t xtReserved : 3;
        };
    };

    union {
        uint64_t xmValue;
        struct {
            uint64_t sid : 4;
            uint64_t nBurst : 21;
            uint64_t lenBurst : 21;
            uint64_t leftPaddingNum : 6;
            uint64_t rightPaddingNum : 6;
            uint64_t constantPaddingCtl : 1;
            uint64_t xmReserved : 1;
            uint64_t l2CacheCtl : 4;
        };
    };
    DataCopyAlignV2SrcGmEncoding(uint8_t typeIn, uint8_t sidIn, uint32_t nBurstIn, uint32_t lenBurstIn,
        uint8_t leftPaddingNumIn, uint8_t rightPaddingNumIn,  bool constantPaddingCtlIn,
        uint8_t l2CacheCtlIn, uint64_t srcStrideIn, uint32_t dstStrideIn)
        : type(typeIn),
          xt(0b00100),
          xm(0b00001),
          xn(0b00010),
          xd(0b00011),
          path(0b10010),
          op1(0b10),
          op0(0b011),

          sid(sidIn),
          nBurst(nBurstIn),
          lenBurst(lenBurstIn),
          leftPaddingNum(leftPaddingNumIn),
          rightPaddingNum(rightPaddingNumIn),
          constantPaddingCtl(constantPaddingCtlIn),
          xmReserved(0),
          l2CacheCtl(l2CacheCtlIn),

          srcStride(srcStrideIn),
          dstStride(dstStrideIn),
          xtReserved(0)
    {}
};

struct DataCopyAlignV2SrcLocalEncoding {
    union {
        uint32_t instrValue;
        struct {
            uint32_t type : 2;
            uint32_t xt : 5;
            uint32_t xm : 5;
            uint32_t xn : 5;
            uint32_t xd : 5;
            uint32_t path : 5;
            uint32_t op1 : 2;
            uint32_t op0 : 3;
        };
    };

    union {
        uint64_t xtValue;
        struct {
            uint64_t dstGap : 40;
            uint64_t srcGap : 21;
            uint64_t xtReserved : 3;
        };
    };

    union {
        uint64_t xmValue;
        struct {
            uint64_t sid : 4;
            uint64_t nBurst : 21;
            uint64_t lenBurst : 21;
            uint64_t xmReserved : 14;
            uint64_t l2CacheCtl : 4;
        };
    };
    DataCopyAlignV2SrcLocalEncoding(uint8_t typeIn, uint8_t sidIn, uint32_t nBurstIn, uint32_t lenBurstIn,
        uint8_t l2CacheCtlIn, uint32_t srcGapIn, uint64_t dstGapIn)
        : type(typeIn),
          xt(0b00100),
          xm(0b00001),
          xn(0b00010),
          xd(0b00011),
          path(0b10001),
          op1(0b10),
          op0(0b011),

          sid(sidIn),
          nBurst(nBurstIn),
          lenBurst(lenBurstIn),
          xmReserved(0),
          l2CacheCtl(l2CacheCtlIn),

          dstGap(dstGapIn),
          srcGap(srcGapIn),
          xtReserved(0)
    {}
};

struct FixL1ToBtEncoding {
    union {
        uint32_t instrValue;
        struct {
            uint32_t type : 2;
            uint32_t reserved0 : 1;
            uint32_t op3 : 4;
            uint32_t xm : 5;
            uint32_t xn : 5;
            uint32_t xd : 5;
            uint32_t reserved1 : 1;
            uint32_t op2 : 4;
            uint32_t op1 : 2;
            uint32_t op0 : 3;
        };
    };

    union {
        uint64_t xmValue;
        struct {
            uint32_t reserved : 3;
            uint32_t cvtEn : 1;
            uint64_t nBurst : 12;
            uint64_t lenBurst : 16;
            uint64_t srcGap : 16;
            uint64_t dstGap : 16;
        };
    };
    FixL1ToBtEncoding(uint32_t typeIn, uint16_t nBurstIn, uint32_t lenBurstIn, uint32_t srcGapIn, uint32_t dstGapIn,
        uint16_t convControl)
        : type(typeIn),
          reserved0(0b0),
          op3(0b0101),
          xm(0b00001),
          xn(0b01001),
          xd(0b00000),
          reserved1(0b0),
          op2(0b0100),
          op1(0b10),
          op0(0b011),
          cvtEn(convControl),
          nBurst(nBurstIn),
          lenBurst(lenBurstIn),
          srcGap(srcGapIn),
          dstGap(dstGapIn)
    {}
};

struct DataCopyUB2UBEncoding {
    union {
        uint32_t instrValue;
        struct {
            uint32_t type : 5;
            uint32_t reserved : 1;
            uint32_t xm : 5;
            uint32_t xn : 5;
            uint32_t xd : 5;
            uint32_t path : 3;
            uint32_t op1 : 5;
            uint32_t op0 : 3;
        };
    };

    union {
        uint64_t xmValue;
        struct {
            uint64_t nBurst : 16;
            uint64_t lenBurst : 16;
            uint64_t srcGap : 16;
            uint64_t dstGap : 16;
        };
    };
    DataCopyUB2UBEncoding(uint16_t nBurstIn, uint32_t lenBurstIn, uint32_t srcGapIn, uint32_t dstGapIn)
        : type(0b11010),
          reserved(0b0),
          xm(0b00001),
          xn(0b01001),
          xd(0b00000),
          path(0b100),
          op1(0b10101),
          op0(0b000),

          nBurst(nBurstIn),
          lenBurst(lenBurstIn),
          srcGap(srcGapIn),
          dstGap(dstGapIn)
    {}
};

struct DataCopyAlignEncoding {
    union {
        uint32_t instrValue;
        struct {
            uint32_t type : 2;
            uint32_t xt : 5;
            uint32_t xm : 5;
            uint32_t xn : 5;
            uint32_t xd : 5;
            uint32_t path : 5;
            uint32_t op1 : 2;
            uint32_t op0 : 3;
        };
    };

    union {
        uint64_t xtValue;
        struct {
            uint64_t srcGap : 32;
            uint64_t dstGap : 32;
        };
    };

    union {
        uint64_t xmValue;
        struct {
            uint64_t sid : 4;
            uint64_t nBurst : 12;
            uint64_t lenBurst : 21;
            uint64_t xmReserved : 11;
            uint64_t leftPaddingNum : 6;
            uint64_t rightPaddingNum : 6;
        };
    };
    DataCopyAlignEncoding(uint8_t typeIn, uint8_t sidIn, uint16_t nBurstIn, uint32_t lenBurstIn,
        uint8_t leftPaddingNumIn, uint8_t rightPaddingNumIn, uint32_t srcGapIn, uint32_t dstGapIn)
        : type(typeIn),
          xt(0b00100),
          xm(0b00001),
          xn(0b00010),
          xd(0b00011),
          path(0b01110),
          op1(0b01),
          op0(0b11),

          sid(sidIn),
          nBurst(nBurstIn),
          lenBurst(lenBurstIn),
          xmReserved(0),
          leftPaddingNum(leftPaddingNumIn),
          rightPaddingNum(rightPaddingNumIn),

          srcGap(srcGapIn),
          dstGap(dstGapIn)
    {}
};

struct DataCopyNDDMAEncoding {
    union {
        uint32_t instrValue;
        struct {
            uint32_t type : 2;
            uint32_t xt : 5;
            uint32_t xm : 5;
            uint32_t xn : 5;
            uint32_t xd : 5;
            uint32_t path : 5;
            uint32_t op1 : 2;
            uint32_t op0 : 3;
        };
    };

    union {
        uint64_t xmValue;
        struct {
            uint64_t sid : 4;
            uint64_t loop0Size : 20;
            uint64_t loop1Size : 20;
            uint64_t loop2Size : 20;
        };
    };

    union {
        uint64_t xtValue;
        struct {
            uint64_t loop3Size : 20;
            uint64_t loop4Size : 20;
            uint64_t loop0LpSize : 8;
            uint64_t loop0RpSize : 8;
            uint64_t isConstantMode : 1;
            uint64_t reserved : 3;
            uint64_t l2Cache : 4;
        };
    };
    DataCopyNDDMAEncoding(uint8_t typeIn, uint8_t sidIn, uint32_t loop0SizeIn, uint32_t loop1SizeIn, uint32_t loop2SizeIn,
        uint32_t loop3SizeIn, uint32_t loop4SizeIn, uint8_t loop0LpSizeIn, uint8_t loop0RpSizeIn, bool constantPaddingCtl,
        uint8_t l2CacheCtl)
        : type(typeIn),
          xt(0b00100),
          xm(0b00001),
          xn(0b00010),
          xd(0b00011),
          path(0b11001),
          op1(0b01),
          op0(0b011),

          sid(sidIn),
          loop0Size(loop0SizeIn),
          loop1Size(loop1SizeIn),
          loop2Size(loop2SizeIn),

          loop3Size(loop3SizeIn),
          loop4Size(loop4SizeIn),
          loop0LpSize(loop0LpSizeIn),
          loop0RpSize(loop0RpSizeIn),
          isConstantMode(constantPaddingCtl),
          reserved(0),
          l2Cache(l2CacheCtl)
    {}
};
struct VcopyEncoding {
    union {
        uint32_t instrValue;
        struct {
            uint32_t reserved0 : 1;
            uint32_t reserved1 : 1; // 0b0
            uint32_t xt : 5;
            uint32_t reserved2 : 5; // 0b01110
            uint32_t xn : 5;
            uint32_t xd : 5;
            uint32_t datatype : 3;
            uint32_t op1 : 4; // 0b0001
            uint32_t op0 : 3; // 0b100
        };
    };

    union {
        uint64_t xtValue;
        struct {
            uint64_t xdBlockStride : 16;  // Xt[15:0]
            uint64_t xnBlockStride : 16;  // Xt[31:16]
            uint64_t xdRepeatStride0 : 8; // Xt[39:32]
            uint64_t xnRepeatStride : 12; // Xt[51:40]
            uint64_t xdRepeatStride1 : 4; // Xt[55:52]
            uint64_t repeatTimes : 8;     // Xt[63:56]
        };
    };

    VcopyEncoding(std::string dataType, uint8_t repeat, uint16_t dstStride, uint16_t srcStride, uint16_t dstRepeatSize,
        uint16_t srcRepeatSize)
        : reserved0(0b0),
          reserved1(0b0),
          reserved2(0b01110),
          xt(0b00001),
          xn(0b00011),
          xd(0b00100),
          op1(0b0001),
          op0(0b100),
          xdBlockStride(dstStride),
          xnBlockStride(srcStride),
          xdRepeatStride0(dstRepeatSize),
          xdRepeatStride1(0),
          xnRepeatStride(srcRepeatSize),
          repeatTimes(repeat)
    {
        datatype = GlobalParams::Instance().vcopyDataTypeMap.at(dataType);
    }
};

struct VecPltEncoding {
    union {
        uint32_t instrValue;
        struct {
            uint32_t op3 : 7;
            uint32_t btype : 2;
            uint32_t reserved0 : 11;
            uint32_t snIndex1 : 5;
            uint32_t pdIndex : 3;
            uint32_t snIndex2 : 2;
            uint32_t op1 : 2;
        };
    };
    VecPltEncoding(std::string dataType, uint8_t pdIndexIn, uint8_t snIndex)
        : op3(0b1010000),
          reserved0(0b11000000000),
          pdIndex(pdIndexIn),
          op1(0b10)
    {
        btype = GlobalParams::Instance().dataBtypeMap.at(dataType);
        snIndex = Sreg7bitEncoding(snIndex);
        snIndex1 = snIndex & 0b11111;
        snIndex2 = snIndex >> SHIFT_5_BIT;
    }
};

struct VecPregEncoding {
    union {
        uint32_t instrValue;
        struct {
            uint32_t op3 : 7;
            uint32_t reserved0 : 3;
            uint32_t pgIndex : 3;
            uint32_t pmIndex : 3;
            uint32_t reserved1 : 2;
            uint32_t op2 : 2;
            uint32_t pnIndex : 3;
            uint32_t reserved2 : 2;
            uint32_t pdIndex : 3;
            uint32_t reserved3 : 2;
            uint32_t op1 : 2;
        };
    };
    VecPregEncoding(const std::string &intriName, uint8_t pdIndexIn, uint8_t pnIndexIn, uint8_t pmIndexIn, uint8_t pgIndexIn)
        : pdIndex(pdIndexIn),
          pnIndex(pnIndexIn),
          pmIndex(pmIndexIn),
          pgIndex(pgIndexIn),
          op1(0b10),
          reserved0(0),
          reserved1(0),
          reserved2(0),
          reserved3(0)
    {
        op3 = GlobalParams::Instance().pregOp3Map.at(intriName);
        op2 = GlobalParams::Instance().pregOp2Map.at(intriName);
    }
};

struct MoveMaskEncoding {
    union {
        uint32_t instrValue;
        struct {
            uint32_t op1 : 5;
            uint32_t n : 1;
            uint32_t reserved0 : 10;
            uint32_t xn : 5;
            uint32_t op2 : 11;
        };
    };
    explicit MoveMaskEncoding(uint8_t maskN)
        : op2(0b00010101110),
          xn(0b00011),
          reserved0(0b0000000000),
          n(maskN),
          op1(0b10011)
    {}
};

struct VecMovEncoding {
    union {
        uint32_t instrValue;
        struct {
            uint32_t grp : 7;
            uint32_t reserved0 : 13;
            uint32_t vn : 5;
            uint32_t vd : 5;
            uint32_t op2 : 2;
        };
    };
    VecMovEncoding(uint8_t dstIndex, uint8_t srcIndex)
        : grp(0b1010011),
          reserved0(0b0000000000000),
          vn(srcIndex),
          vd(dstIndex),
          op2(0b10)
    {}
};
struct Dhistv2Encoding {
    union {
        uint32_t instrValue;
        struct {
            uint32_t op3 : 7;
            uint32_t reserved0 : 3;
            uint32_t pgIndex : 3;
            uint32_t tagB : 4;
            uint32_t reserved1 : 1;
            uint32_t op2 : 2;
            uint32_t vnIndex : 5;
            uint32_t vdIndex : 5;
            uint32_t op1 : 2;
        };
    };
 
    Dhistv2Encoding(uint8_t vdIndexIn, uint8_t vnIndexIn, uint8_t pgIndexIn, uint32_t mode):
        op3(0b1011110),
        reserved0(0b000),
        pgIndex(pgIndexIn),
        reserved1(0b0),
        op2(0b00),
        op1(0b10),
        vdIndex(vdIndexIn),
        vnIndex(vnIndexIn)
    {
        tagB = static_cast<uint8_t>(mode);
    }       
};
 
struct Chistv2Encoding {
    union {
        uint32_t instrValue;
        struct {
            uint32_t op3 : 7;
            uint32_t reserved0 : 3;
            uint32_t pgIndex : 3;
            uint32_t tagB : 4;
            uint32_t reserved1 : 1;
            uint32_t op2 : 2;
            uint32_t vnIndex : 5;
            uint32_t vdIndex : 5;
            uint32_t op1 : 2;
        };
    };
 
    Chistv2Encoding(uint8_t vdIndexIn, uint8_t vnIndexIn, uint8_t pgIndexIn, uint32_t mode):
        op3(0b1011110),
        reserved0(0b000),
        pgIndex(pgIndexIn),
        reserved1(0b0),
        op2(0b01),
        op1(0b10),
        vdIndex(vdIndexIn),
        vnIndex(vnIndexIn)
    {
        tagB = static_cast<uint8_t>(mode);
    }   
};
 
struct MovpEncoding {
    union {
        uint32_t instrValue;
        struct {
            uint32_t op0 : 7;
            uint32_t btype : 2;
            uint32_t reserved2 : 9;
            uint32_t op1 : 2;
            uint32_t reserved1 : 5;
            uint32_t pdIndex : 3;
            uint32_t reserved0 : 2;
            uint32_t op2 : 2;
        };
    };
    MovpEncoding(std::string dataType, uint8_t pdIndexIn)
        : op2(0b10),
          reserved0(0b00),
          pdIndex(pdIndexIn),
          reserved1(0b00000),
          op1(0b01),
          reserved2(0b000000000),
          op0(0b1010110)
    {
        btype = GlobalParams::Instance().dataBtypeMap.at(dataType);
    }
};

struct VecPldsEncoding {
    union {
        uint32_t instrValue;
        struct {
            uint32_t op3 : 3;
            uint32_t offsetType : 2;
            uint32_t tagP : 1;
            uint32_t tagDist : 2;
            uint32_t reserved0 : 3;
            uint32_t smIndex : 6;
            uint32_t reserved1 : 2;
            uint32_t snIndex : 6;
            uint32_t pdIndex : 3;
            uint32_t reserved2 : 2;
            uint32_t op1 : 2;
        };
    };
    VecPldsEncoding(std::string intriName, std::string dataType, uint8_t pdIndexIn, uint8_t snIndexIn,
        uint8_t smIndexIn, Literal tagDistIn, uint8_t tagPIn)
        : op3(0b100),
          offsetType(0b10),
          tagP(tagPIn),
          reserved0(0b000),
          reserved1(0b00),
          pdIndex(pdIndexIn),
          reserved2(0b00),
          op1(0b00)
    {
        (void)(intriName);
        (void)(dataType);
        snIndex = Sreg6bitEncoding(snIndexIn);
        smIndex = Sreg6bitEncoding(smIndexIn);
        tagDist = GlobalParams::Instance().pldsDistMap.at(static_cast<uint8_t>(tagDistIn));
    }
    VecPldsEncoding(std::string intriName, std::string dataType, uint8_t pdIndexIn, uint8_t snIndexIn,
        uint8_t smIndexIn, int32_t tagDistIn, uint8_t tagPIn)
        : op3(0b100),
          offsetType(0b10),
          tagP(tagPIn),
          reserved0(0b000),
          reserved1(0b00),
          pdIndex(pdIndexIn),
          reserved2(0b00),
          op1(0b00)
    {
        (void)(intriName);
        (void)(dataType);
        snIndex = Sreg6bitEncoding(snIndexIn);
        smIndex = Sreg6bitEncoding(smIndexIn);
        tagDist = static_cast<uint8_t>(tagDistIn);
    }
};

struct VecPstsEncoding {
    union {
        uint32_t instrValue;
        struct {
            uint32_t offsetType : 2;
            uint32_t tagDist : 1;
            uint32_t op1 : 4;
            uint32_t tagP : 1;
            uint32_t reserved0 : 3;
            uint32_t smIndex : 6;
            uint32_t reserved1 : 2;
            uint32_t snIndex : 6;
            uint32_t pdIndex : 3;
            uint32_t reserved2 : 2;
            uint32_t op2 : 2;
        };
    };
    VecPstsEncoding(std::string intriName, std::string dataType, uint8_t pdIndexIn, uint8_t snIndexIn,
        uint8_t smIndexIn, uint8_t tagDistIn, uint8_t tagPIn)
        : offsetType(0b01),
          op1(0b1000),
          tagDist(tagDistIn),
          tagP(tagPIn),
          reserved0(0b000),
          reserved1(0b00),
          pdIndex(pdIndexIn),
          reserved2(0b00),
          op2(0b01)
    {
        (void)(intriName);
        (void)(dataType);
        snIndex = Sreg6bitEncoding(snIndexIn);
        smIndex = Sreg6bitEncoding(smIndexIn);
    }
};


struct VecPstuEncoding {
    union {
        uint32_t instrValue;
        struct {
            uint32_t offsetType : 2;
            uint32_t type : 2;
            uint32_t op1 : 4;
            uint32_t udIndex : 2;
            uint32_t reserved0 : 1;
            uint32_t reserved1 : 8;
            uint32_t snIndex : 6;
            uint32_t pdIndex : 3;
            uint32_t reserved2 : 2;
            uint32_t op2 : 2;
        };
    };
    VecPstuEncoding(std::string dataType, uint8_t pdIndexIn, uint8_t snIndexIn, uint8_t udIndexIn)
        : offsetType(0b10),
          op1(0b1110),
          udIndex(udIndexIn),
          reserved0(0b0),
          reserved1(0b00000000),
          pdIndex(pdIndexIn),
          reserved2(0b00),
          op2(0b01)
    {
        snIndex = Sreg6bitEncoding(snIndexIn);
        type = GlobalParams::Instance().dataBtypeMap.at(dataType);
    }
};

struct VecVldsEncoding {
    union {
        uint32_t instrValue;
        struct {
            uint32_t op3 : 3;
            uint32_t offsetType : 2;
            uint32_t tagP : 1;
            uint32_t tagDist : 5;
            uint32_t smIndex : 6;
            uint32_t reserved0 : 2;
            uint32_t snIndex : 6;
            uint32_t vdIndex : 5;
            uint32_t op1 : 2;
        };
    };

    VecVldsEncoding(uint8_t vdIndexIn, uint8_t snIndexIn, uint8_t smIndexIn, Literal dist, Literal p)
        : op3(0b000),
          offsetType(0b10),
          reserved0(0b00),
          vdIndex(vdIndexIn),
          op1(0b00)
    {
        snIndex = Sreg6bitEncoding(snIndexIn);
        smIndex = Sreg6bitEncoding(smIndexIn);
        tagP = GlobalParams::Instance().postUpdateMap.at(p);
        tagDist = GlobalParams::Instance().vldsDistMap.at(dist);
    }

    VecVldsEncoding(uint8_t vdIndexIn, uint8_t snIndexIn, uint8_t smIndexIn, Literal dist, int32_t p)
        : op3(0b000),
          offsetType(0b10),
          reserved0(0b00),
          vdIndex(vdIndexIn),
          op1(0b00)
    {
        snIndex = Sreg6bitEncoding(snIndexIn);
        smIndex = Sreg6bitEncoding(smIndexIn);
        tagP = static_cast<uint8_t>(p);
        tagDist = GlobalParams::Instance().vldsDistMap.at(dist);
    }

    VecVldsEncoding(uint8_t vdIndexIn, uint8_t snIndexIn, uint8_t smIndexIn, int32_t dist, int32_t p)
        : op3(0b000),
          offsetType(0b10),
          reserved0(0b00),
          vdIndex(vdIndexIn),
          op1(0b00)
    {
        snIndex = Sreg6bitEncoding(snIndexIn);
        smIndex = Sreg6bitEncoding(smIndexIn);
        tagP = static_cast<uint8_t>(p);
        tagDist = static_cast<uint8_t>(dist);
    }
};

struct VecVstsEncoding {
    union {
        uint32_t instrValue;
        struct {
            uint32_t op2 : 2;
            uint32_t tagDist : 4;
            uint32_t reserved0 : 1;
            uint32_t tagP : 1;
            uint32_t pgIndex : 3;
            uint32_t smIndex : 6;
            uint32_t reserved1 : 2;
            uint32_t snIndex : 6;
            uint32_t vdIndex : 5;
            uint32_t op1 : 2;
        };
    };

    VecVstsEncoding(uint8_t vdIndexIn, uint8_t snIndexIn, uint8_t smIndexIn, Literal dist, uint8_t pgIndexIn, Literal p)
        : op2(0b01),
          reserved0(0b0),
          pgIndex(pgIndexIn),
          reserved1(0b00),
          vdIndex(vdIndexIn),
          op1(0b01)
    {
        snIndex = Sreg6bitEncoding(snIndexIn);
        smIndex = Sreg6bitEncoding(smIndexIn);
        tagP = GlobalParams::Instance().postUpdateMap.at(p);
        tagDist = GlobalParams::Instance().vstsDistMap.at(static_cast<uint8_t>(dist));
    }

    VecVstsEncoding(uint8_t vdIndexIn, uint8_t snIndexIn, uint8_t smIndexIn, Literal dist, uint8_t pgIndexIn, int32_t p)
        : op2(0b01),
          reserved0(0b0),
          pgIndex(pgIndexIn),
          reserved1(0b00),
          vdIndex(vdIndexIn),
          op1(0b01)
    {
        snIndex = Sreg6bitEncoding(snIndexIn);
        smIndex = Sreg6bitEncoding(smIndexIn);
        tagP = static_cast<uint8_t>(p);
        tagDist = GlobalParams::Instance().vstsDistMap.at(static_cast<uint8_t>(dist));
    }

    VecVstsEncoding(uint8_t vdIndexIn, uint8_t snIndexIn, uint8_t smIndexIn, int32_t dist, uint8_t pgIndexIn, int32_t p)
        : op2(0b01),
          reserved0(0b0),
          pgIndex(pgIndexIn),
          reserved1(0b00),
          vdIndex(vdIndexIn),
          op1(0b01)
    {
        snIndex = Sreg6bitEncoding(snIndexIn);
        smIndex = Sreg6bitEncoding(smIndexIn);
        tagP = static_cast<uint8_t>(p);
        tagDist = static_cast<uint8_t>(dist);
    }
};

struct VecVsldbEncoding {
    union {
        uint32_t instrValue;
        struct {
            uint32_t op3 : 3;
            uint32_t offsetType : 2;
            uint32_t tagP : 1;
            uint32_t reserved0 : 2;
            uint32_t pgIndex : 3;
            uint32_t smIndex : 6;
            uint32_t reserved1 : 2;
            uint32_t snIndex : 6;
            uint32_t vdIndex : 5;
            uint32_t op1 : 2;
        };
    };
 
    VecVsldbEncoding(uint8_t vdIndexIn, uint8_t snIndexIn, uint8_t smIndexIn, uint8_t pgIndexIn, int32_t p)
        : op3(0b011),
          offsetType(0b10),
          reserved0(0b00),
          pgIndex(pgIndexIn),
          reserved1(0b00),
          vdIndex(vdIndexIn),
          op1(0b00)
    {
        tagP = static_cast<uint8_t>(p);
        snIndex = Sreg6bitEncoding(snIndexIn);
        smIndex = Sreg6bitEncoding(smIndexIn);
    }
};
 
struct VecVsstbEncoding {
    union {
        uint32_t instrValue;
        struct {
            uint32_t offsetType : 2;
            uint32_t op1 : 5;
            uint32_t tagP : 1;
            uint32_t pgIndex : 3;
            uint32_t smIndex : 6;
            uint32_t btype : 2;
            uint32_t snIndex : 6;
            uint32_t vdIndex : 5;
            uint32_t op2 : 2;
        };
    };

    VecVsstbEncoding(std::string dataType, uint8_t vdIndexIn, uint8_t snIndexIn, uint8_t smIndexIn, uint8_t pgIndexIn,
        int32_t p)
        : offsetType(0b01), op1(0b10100), pgIndex(pgIndexIn), vdIndex(vdIndexIn), op2(0b01)
    {
        tagP = static_cast<uint8_t>(p);
        snIndex = Sreg6bitEncoding(snIndexIn);
        smIndex = Sreg6bitEncoding(smIndexIn);
        btype = GlobalParams::Instance().dataBtypeMap.at(dataType);
    }
};

// ppack / punpack
struct VecPPackEncoding {
    union {
        uint32_t instrValue;
        struct {
            uint32_t op1 : 5;
            uint32_t reserved0 : 5;
            uint32_t tagPart : 1;
            uint32_t reserved1 : 9;
            uint32_t pnIndex : 3;
            uint32_t reserved2 : 2;
            uint32_t pdIndex : 3;
            uint32_t reserved3 : 2;
            uint32_t op2 : 2;
        };
    };
 
    VecPPackEncoding(std::string intriName, uint8_t pdIndexIn, uint8_t pnIndexIn, uint8_t part)
        : reserved0(0b00011),
          reserved1(0b000000000),
          pnIndex(pnIndexIn),
          reserved2(0b00),
          pdIndex(pdIndexIn),
          reserved3(0b00),
          op2(0b10)
    {
        op1 = GlobalParams::Instance().ppackOp1Map.at(intriName);
        tagPart = GlobalParams::Instance().partMap.at(part);
    }
};

// vpack / vunpack
struct VecVPackVunPackEncoding {
    union {
        uint32_t instrValue;
        struct {
            uint32_t op1 : 4;
            uint32_t gpr2gpr1 : 3;
            uint32_t type : 3;
            uint32_t tagPart : 1;
            uint32_t reserved1 : 9;
            uint32_t vnIndex : 5;
            uint32_t vdIndex : 5;
            uint32_t op2 : 2;
        };
    };
 
    VecVPackVunPackEncoding(std::string intriName, std::string dataType, uint8_t vdIndexIn, uint8_t vnIndexIn, uint8_t part)
        : gpr2gpr1(0b110),
          reserved1(0b000000000),
          vnIndex(vnIndexIn),
          vdIndex(vdIndexIn),
          op2(0b10)
    {
        op1 = GlobalParams::Instance().vpackOp1Map.at(intriName);
        if (intriName == "vpack" or intriName == "vzunpack") {
            type = GlobalParams::Instance().dataBtypeMap.at(dataType);
        } else if (intriName == "vsunpack") {
            type = GlobalParams::Instance().dataTypeMap.at(dataType);
        }
        tagPart = GlobalParams::Instance().partMap.at(part);
    }
};

// vintlv / vdintlv / pintlv_bxx / pdintlv_bxx
struct VecIntlvEncoding {
    union {
        uint32_t instrValue;
        struct {
            uint32_t op1 : 5;
            uint32_t reserved0 : 2;
            uint32_t btype : 2;
            uint32_t reserved1 : 4;
            uint32_t src1Index : 5;
            uint32_t reserved2 : 2;
            uint32_t src0Index : 5;
            uint32_t dstIndex : 5;
            uint32_t op2 : 2;
        };
    };
 
    VecIntlvEncoding(std::string intriName, std::string dataType,
        uint8_t dstIndexIn, uint8_t src0IndexIn, uint8_t src1IndexIn)
        : reserved0(0b11),
          reserved1(0b0000),
          src1Index(src1IndexIn),
          reserved2(0b00),
          src0Index(src0IndexIn),
          dstIndex(dstIndexIn),
          op2(0b10)
    {
        op1 = GlobalParams::Instance().intlvOp1Map.at(intriName);
        btype = GlobalParams::Instance().dataBtypeMap.at(dataType);
    }
};

struct VecVstusEncoding {
    union {
        uint32_t instrValue;
        struct {
            uint32_t offsetType : 2;
            uint32_t op1 : 6;
            uint32_t udIndex : 2;
            uint32_t reserved0 : 1;
            uint32_t smIndex : 6;
            uint32_t reserved1 : 2;
            uint32_t snIndex : 6;
            uint32_t vdIndex : 5;
            uint32_t op2 : 2;
        };
    };
 
    VecVstusEncoding(uint8_t vdIndexIn, uint8_t snIndexIn, uint8_t smIndexIn, uint8_t udIndexIn)
        : offsetType(0b01),
          op1(0b110011),
          udIndex(udIndexIn),
          reserved0(0b0),
          reserved1(0b00),
          vdIndex(vdIndexIn),
          op2(0b01)
    {
        snIndex = Sreg6bitEncoding(snIndexIn);
        smIndex = Sreg6bitEncoding(smIndexIn);
    }
};
struct VecVstuiEncoding {
    union {
        uint32_t instrValue;
        struct {
            uint32_t offsetType : 2;
            uint32_t op1 : 6;
            uint32_t udIndex : 2;
            uint32_t offset : 9;
            uint32_t snIndex : 6;
            uint32_t vdIndex : 5;
            uint32_t op2 : 2;
        };
    };
 
    VecVstuiEncoding(uint8_t vdIndexIn, uint8_t snIndexIn, uint8_t offsetIn, uint8_t udIndexIn)
        : offsetType(0b10),
          op1(0b110011),
          udIndex(udIndexIn),
          offset(offsetIn),
          snIndex(snIndexIn),
          vdIndex(vdIndexIn),
          op2(0b01)
    {}
};


struct VecVstasEncoding {
    union {
        uint32_t instrValue;
        struct {
            uint32_t offsetType : 2;
            uint32_t op1 : 5;
            uint32_t tagP : 1;
            uint32_t udIndex : 2;
            uint32_t reserved0 : 1;
            uint32_t smIndex : 6;
            uint32_t reserved1 : 2;
            uint32_t snIndex : 6;
            uint32_t reserved2 : 5;
            uint32_t op2 : 2;
        };
    };
 
    VecVstasEncoding(uint8_t snIndexIn, uint8_t smIndexIn, uint8_t udIndexIn, uint8_t postTag)
        : offsetType(0b01),
          op1(0b10010),
          tagP(postTag),
          udIndex(udIndexIn),
          reserved0(0b0),
          reserved1(0b00),
          reserved2(0b00000),
          op2(0b01)
    {
        snIndex = Sreg6bitEncoding(snIndexIn);
        smIndex = Sreg6bitEncoding(smIndexIn);
    }
};

struct VecVstaiEncoding {
    union {
        uint32_t instrValue;
        struct {
            uint32_t offsetType : 2;
            uint32_t op1 : 5;
            uint32_t tagP : 1;
            uint32_t udIndex : 2;
            uint32_t offset : 9;
            uint32_t snIndex : 6;
            uint32_t reserved2 : 5;
            uint32_t op2 : 2;
        };
    };
 
    VecVstaiEncoding(uint8_t snIndexIn, uint8_t offsetIn, uint8_t udIndexIn, uint8_t postTag)
        : offsetType(0b10),
          op1(0b10010),
          tagP(postTag),
          udIndex(udIndexIn),
          offset(offsetIn),
          snIndex(snIndexIn),
          reserved2(0b00000),
          op2(0b01)
    {}
};
struct VecReduceEncoding {
    union {
        uint32_t instrValue;
        struct {
            uint32_t op3 : 4;
            uint32_t grp2 : 2;
            uint32_t grp1 : 1;
            uint32_t type : 3;
            uint32_t pgIndex : 3;
            uint32_t reserved0 : 5;
            uint32_t reserved1 : 1;
            uint32_t op2Type : 1;
            uint32_t vnIndex : 5;
            uint32_t vdIndex : 5;
            uint32_t op2 : 2;
        };
    };

    VecReduceEncoding(std::string intriName, std::string dataType, uint8_t dstIndex, uint8_t srcIndex,
        uint8_t pgIndexIn, uint8_t reduceType)
        : op3(reduceType),
          grp2(0b11),
          grp1(0b1),
          pgIndex(pgIndexIn),
          reserved0(0b00000),
          reserved1(0b0),
          op2Type(0b0),
          vnIndex(srcIndex),
          vdIndex(dstIndex),
          op2(0b10)
    {
        (void)(intriName);
        type = GlobalParams::Instance().dataTypeMap.at(dataType);
    }
};

struct VecVcvtEncoding {
    union {
        uint32_t instrValue;
        struct {
            uint32_t op1 : 2;
            uint32_t tagRnd0 : 2;
            uint32_t reserved0 : 3;
            uint32_t tagSat : 1;
            uint32_t tagPpPart : 2;
            uint32_t pgIndex : 3;
            uint32_t tagRnd1Type : 6;
            uint32_t reserved1 : 1;
            uint32_t vnIndex : 5;
            uint32_t vdIndex : 5;
            uint32_t op2 : 2;
        };
    };
 
    VecVcvtEncoding(std::string dataType, uint8_t vdIndexIn, uint8_t vnIndexIn, uint8_t pgIndexIn,
        uint8_t rnd, uint8_t sat, uint8_t ppPart)
        : op1(0b00),
          reserved0(0b001),
          pgIndex(pgIndexIn),
          tagRnd1Type(0b000000),
          reserved1(0b1),
          vnIndex(vnIndexIn),
          vdIndex(vdIndexIn),
          op2(0b10)
    {
        tagSat = GlobalParams::Instance().castSatMap.at(sat);
        tagPpPart = GlobalParams::Instance().castPpPartMap.at(ppPart);
        uint8_t tagRnd = GlobalParams::Instance().castRndMap.at(rnd);
        tagRnd0 = tagRnd & 0b11;
        tagRnd1Type = (tagRnd >> SHIFT_2_BIT) << SHIFT_5_BIT;
        if (GlobalParams::Instance().vcvtFIDataTypeMap.count(dataType) != 0) {
            tagRnd1Type |= GlobalParams::Instance().vcvtFIDataTypeMap.at(dataType);
            op1 = GlobalParams::Instance().vcvtOp1Map.at("VCVTFI");
        } else if (GlobalParams::Instance().vcvtFF2DataTypeMap.count(dataType) != 0) {
            reserved0 = 0b011;
            tagRnd0 = 0b00;
            uint32_t ff2TagRnd0 = (tagRnd & 0b11)<<3;
            tagRnd1Type |= ff2TagRnd0;
            tagRnd1Type |= GlobalParams::Instance().vcvtFF2DataTypeMap.at(dataType);
            op1 = GlobalParams::Instance().vcvtOp1Map.at("VCVTFF2");
        } else if (GlobalParams::Instance().vcvtFFDataTypeMap.count(dataType) != 0) {
            tagRnd1Type |= GlobalParams::Instance().vcvtFFDataTypeMap.at(dataType);
            op1 = GlobalParams::Instance().vcvtOp1Map.at("VCVTFF");
        } else if (GlobalParams::Instance().vcvtIFDataTypeMap.count(dataType) != 0) {
            tagRnd1Type |= GlobalParams::Instance().vcvtIFDataTypeMap.at(dataType);
            op1 = GlobalParams::Instance().vcvtOp1Map.at("VCVTIF");
        } else if (GlobalParams::Instance().vcvtIIDataTypeMap.count(dataType) != 0) {
            tagRnd1Type |= GlobalParams::Instance().vcvtIIDataTypeMap.at(dataType);
            op1 = GlobalParams::Instance().vcvtOp1Map.at("VCVTII");
        }
    }
};

struct VecVtrcEncoding {
    union {
        uint32_t instrValue;
        struct {
            uint32_t op1 : 5;
            uint32_t reserved0 : 2;
            uint32_t type : 3;
            uint32_t pgIndex : 3;
            uint32_t tagRnd : 3;
            uint32_t reserved1 : 4;
            uint32_t vnIndex : 5;
            uint32_t vdIndex : 5;
            uint32_t op2 : 2;
        };
    };
 
    VecVtrcEncoding(std::string dataType, uint8_t vdIndexIn, uint8_t vnIndexIn, uint8_t pgIndexIn, uint8_t rnd)
        : op1(0b01100),
          reserved0(0b00),
          pgIndex(pgIndexIn),
          reserved1(0b1000),
          vnIndex(vnIndexIn),
          vdIndex(vdIndexIn),
          op2(0b10)
    {
        if (dataType == "bf162bf16") {
            reserved1 = 0b1100;
        }
        type = GlobalParams::Instance().vtrcDataTypeMap.at(dataType);
        tagRnd = GlobalParams::Instance().castRndMap.at(rnd);
    }
};
struct VecDupsEncoding {
    union {
        uint32_t instrValue;
        struct {
            uint32_t opa : 1;
            uint32_t grp3 : 3;
            uint32_t grp2 : 2;
            uint32_t grp1 : 1;
            uint32_t type : 2;
            uint32_t reserved0 : 1;
            uint32_t pgIndex : 3;
            uint32_t tagP : 1;
            uint32_t reserved1 : 2;
            uint32_t snIndex1 : 2;
            uint32_t opb : 1;
            uint32_t ndop : 1;
            uint32_t snIndex2 : 5;
            uint32_t vdIndex : 5;
            uint32_t op2 : 2;
        };
    };

    VecDupsEncoding(std::string dataType, uint8_t dstIndex, uint8_t snIndex,
        uint8_t pgIndexIn, uint8_t mode)
        : opa(0b0),
          grp3(0b000),
          grp2(0b01),
          grp1(0b1),
          reserved0(0b0),
          pgIndex(pgIndexIn),
          reserved1(0b00),
          opb(0b0),
          ndop(0x1),
          vdIndex(dstIndex),
          op2(0b10)
    {
        type = GlobalParams::Instance().dataBtypeMap.at(dataType);
        snIndex = Sreg7bitEncoding(snIndex);
        snIndex1 = snIndex & 0b11;
        snIndex2 = snIndex >> SHIFT_2_BIT;
        tagP = mode;
    }
};

struct VecDupEncoding {
    union {
        uint32_t instrValue;
        struct {
            uint32_t opa : 4;
            uint32_t grp2 : 2;
            uint32_t grp1 : 1;
            uint32_t type : 2;
            uint32_t reserved0 : 1;
            uint32_t pgIndex : 3;
            uint32_t pm : 1;
            uint32_t reserved1 : 5;
            uint32_t opb : 1;
            uint32_t vnIndex : 5;
            uint32_t vdIndex : 5;
            uint32_t op2 : 2;
        };
    };

    VecDupEncoding(std::string dataType, uint8_t dstIndex, uint8_t srcIndex, uint8_t pgIndexIn,
        uint8_t mode)
        : opa(0b0100),
          grp2(0b10),
          grp1(0b1),
          reserved0(0b0),
          pgIndex(pgIndexIn),
          reserved1(0b00000),
          opb(0b0),
          vnIndex(srcIndex),
          vdIndex(dstIndex),
          op2(0b10)
    {
        type = GlobalParams::Instance().dataBtypeMap.at(dataType);
        pm = mode;
    }
};


struct MovvpEncoding {
    union {
        uint32_t instrValue;
        struct {
            uint32_t opa : 4;
            uint32_t grp2 : 2;
            uint32_t grp1 : 1;
            uint32_t type : 2;
            uint32_t reserved0 : 1;
            uint32_t part : 5;
            uint32_t reserved1 : 3;
            uint32_t reserved2 : 1;
            uint32_t opb : 1;
            uint32_t vnIndex : 5;
            uint32_t pdIndex : 3;
            uint32_t reserved3 : 2;
            uint32_t op2 : 2;
        };
    };

    MovvpEncoding(std::string dataType, uint8_t dstIndex, uint8_t srcIndex, uint8_t partIn)
        : opa(0b0111),
          grp2(0b10),
          grp1(0b1),
          reserved0(0b0),
          part(partIn),
          reserved1(0b000),
          reserved2(0b0),
          opb(0b0),  
          vnIndex(srcIndex),
          pdIndex(dstIndex),
          reserved3(0b00),
          op2(0b10)
    {
        type = GlobalParams::Instance().dataBtypeMap.at(dataType);
    }
};


struct VecCmpEncoding {
    union {
        uint32_t instrValue;
        struct {
            uint32_t cmpOp : 3;
            uint32_t op3 : 2;
            uint32_t op1 : 1;
            uint32_t grp : 1;
            uint32_t type : 3;
            uint32_t pgIndex : 3;
            uint32_t vmIndex : 5;
            uint32_t dstRegType : 2;
            uint32_t vnIndex : 5;
            uint32_t pdIndex : 3;
            uint32_t reserved0 : 2;
            uint32_t op2 : 2;
        };
    };
    VecCmpEncoding(std::string intriName, std::string dataType, uint8_t dstIndex, uint8_t src1Index,
        uint8_t src2Index, uint8_t pgIndexIn)
        : op3(0b00),
          op1(0b0),
          grp(0b0),
          pgIndex(pgIndexIn),
          vmIndex(src2Index),
          dstRegType(0b01),
          vnIndex(src1Index),
          pdIndex(dstIndex),
          reserved0(0b00),
          op2(0b10)
    {
        cmpOp = GlobalParams::Instance().cmpOpMap.at(intriName);
        uint8_t dataTypeEncode = GlobalParams::Instance().dataTypeMap.at(dataType);
        type = dataTypeEncode & 0b111;
        // for bf16, type[3]->encode[28], type[2:0]->encode[9:7]
        reserved0 |= (dataTypeEncode >> SHIFT_3_BIT);
    }
};

struct VecCmpsEncoding {
    union {
        uint32_t instrValue;
        struct {
            uint32_t cmpOp : 3;
            uint32_t op3 : 2;
            uint32_t op1 : 1;
            uint32_t grp : 1;
            uint32_t type : 3;
            uint32_t pgIndex : 3;
            uint32_t smIndex : 7;
            uint32_t vnIndex : 5;
            uint32_t pdIndex : 3;
            uint32_t reserved0 : 2;
            uint32_t op2 : 2;
        };
    };
    VecCmpsEncoding(std::string intriName, std::string dataType, uint8_t dstIndex, uint8_t src1Index,
        uint8_t src2Index, uint8_t pgIndexIn)
        : op3(0b00),
          op1(0b1),
          grp(0b0),
          pgIndex(pgIndexIn),
          vnIndex(src1Index),
          pdIndex(dstIndex),
          reserved0(0b00),
          op2(0b10)
    {
        cmpOp = GlobalParams::Instance().cmpsOpMap.at(intriName);
        uint8_t dataTypeEncode = GlobalParams::Instance().dataTypeMap.at(dataType);
        type = dataTypeEncode & 0b111;
        // for bf16, type[3]->encode[28], type[2:0]->encode[9:7]
        reserved0 |= (dataTypeEncode >> SHIFT_3_BIT);
        smIndex = Sreg7bitEncoding(src2Index);
    }
};

struct VecVbrEncoding {
    union {
        uint32_t instrValue;
        struct {
            uint32_t op3 : 7;
            uint32_t btype : 2;
            uint32_t reserved0 : 7;
            uint32_t snIndex1 : 2;
            uint32_t op2 : 2;
            uint32_t snIndex0 : 5;
            uint32_t vdIndex : 5;
            uint32_t op1 : 2;
        };
    };
    VecVbrEncoding(std::string dataType, uint8_t dstIndex, uint8_t srcIndex)
        : op3(0b1010001),
          reserved0(0b0000000),
          op2(0b10),
          vdIndex(dstIndex),
          op1(0b10)
    {
        btype = GlobalParams::Instance().dataBtypeMap.at(dataType);
        srcIndex = Sreg7bitEncoding(srcIndex);
        snIndex1 = srcIndex & 0b11;
        snIndex0 = srcIndex >> SHIFT_2_BIT;
    }
};

struct VecVciEncoding {
    union {
        uint32_t instrValue;
        struct {
            uint32_t op3 : 7;
            uint32_t type : 3;
            uint32_t pgIndex : 3;
            uint32_t sn : 7;
            uint32_t vnIndex : 5;
            uint32_t vdIndex : 5;
            uint32_t op2 : 2;
        };
    };

    VecVciEncoding(std::string dataType, uint8_t dstIndex, uint8_t snIndex)
        : op3(0b0101100), pgIndex(0), vnIndex(0), vdIndex(dstIndex), op2(0b10)
    {
        type = GlobalParams::Instance().dataTypeMap.at(dataType);
        sn = Sreg7bitEncoding(snIndex);
    }
};

struct VecVciModeEncoding {
    union {
        uint32_t instrValue;
        struct {
            uint32_t op3 : 7;
            uint32_t type : 3;
            uint32_t pgIndex : 3;
            uint32_t sn : 7;
            uint32_t reverse : 1;
            uint32_t vnIndex : 4;
            uint32_t vdIndex : 5;
            uint32_t op2 : 2;
        };
    };

    VecVciModeEncoding(std::string dataType, uint8_t dstIndex, uint8_t snIndex, uint8_t mode)
        : op3(0b0101100), pgIndex(0), reverse(mode), vnIndex(0), vdIndex(dstIndex), op2(0b10)
    {
        type = GlobalParams::Instance().dataTypeMap.at(dataType);
        sn = Sreg7bitEncoding(snIndex);
    }
};

struct VecSelEncoding {
    union {
        uint32_t instrValue;
        struct {
            uint32_t op3 : 7;
            uint32_t type : 2;
            uint32_t reserved0 : 1;
            uint32_t pgIndex : 3;
            uint32_t vmIndex : 5;
            uint32_t op1 : 2;
            uint32_t vnIndex : 5;
            uint32_t vdIndex : 5;
            uint32_t op2 : 2;
        };
    };
    VecSelEncoding(std::string intriName, std::string dataType, uint8_t dstIndex, uint8_t src0Index,
        uint8_t src1Index, uint8_t pgIndexIn)
        : op3(0b1010010),
          reserved0(0b0),
          pgIndex(pgIndexIn),
          vmIndex(src1Index),
          op1(0b00),
          vnIndex(src0Index),
          vdIndex(dstIndex),
          op2(0b10)
    {
        (void)(intriName);
        type = GlobalParams::Instance().dataBtypeMap.at(dataType);
    }
};

struct VecSelrEncoding {
    union {
        uint32_t instrValue;
        struct {
            uint32_t op1 : 5;
            uint32_t reserved0 : 2;
            uint32_t btype : 2;
            uint32_t reserved1 : 4;
            uint32_t src1Index : 5;
            uint32_t reserved2 : 2;
            uint32_t src0Index : 5;
            uint32_t dstIndex : 5;
            uint32_t op2 : 2;
        };
    };

    VecSelrEncoding(std::string dataType, uint8_t dstIndexIn, uint8_t src0IndexIn, uint8_t src1IndexIn)
        : op1(0b00010),
          reserved0(0b11),
          reserved1(0b0000),
          src1Index(src1IndexIn),
          reserved2(0b00),
          src0Index(src0IndexIn),
          dstIndex(dstIndexIn),
          op2(0b10)
    {
        btype = GlobalParams::Instance().dataBtypeMap.at(dataType);
    }
};

struct VecPsetEncoding {
    union {
        uint32_t instrValue;
        struct {
            uint32_t op3 : 7;
            uint32_t type : 2;
            uint32_t reserved0 : 9;
            uint32_t op1 : 2;
            uint32_t pattern : 4;
            uint32_t reserved1 : 1;
            uint32_t pdIndex : 3;
            uint32_t reserved2 : 2;
            uint32_t op2 : 2;
        };
    };

    VecPsetEncoding(std::string dataType, uint8_t dstIndex, Literal dist)
        : op3(0b1010101),
          reserved0(0b000000000),
          op1(0b01),
          reserved1(0b0),
          pdIndex(dstIndex),
          reserved2(0b00),
          op2(0b10)
    {
        type = GlobalParams::Instance().dataBtypeMap.at(dataType);
        pattern = GlobalParams::Instance().psetDistMap.at(dist);
    }

    VecPsetEncoding(std::string dataType, uint8_t dstIndex, uint8_t dist)
        : op3(0b1010101),
          reserved0(0b000000000),
          op1(0b01),
          reserved1(0b0),
          pdIndex(dstIndex),
          reserved2(0b00),
          op2(0b10)
    {
        type = GlobalParams::Instance().dataBtypeMap.at(dataType);
        pattern = dist;
    }
};

struct VecSqzEncoding {
    union {
        uint32_t instrValue;
        struct {
            uint32_t op3 : 7;
            uint32_t type : 2;
            uint32_t st : 1;
            uint32_t pgIndex : 3;
            uint32_t reserved0 : 6;
            uint32_t op1 : 1;
            uint32_t vnIndex : 5;
            uint32_t vdIndex : 5;
            uint32_t op2 : 2;
        };
    };

    VecSqzEncoding(std::string intriName, std::string dataType, uint8_t dstIndex, uint8_t srcIndex,
                   uint8_t pgIndexIn, uint8_t store)
        : op3(0b1111001),
          st(store),
          pgIndex(pgIndexIn),
          reserved0(0b000000),
          op1(0b0),
          vnIndex(srcIndex),
          vdIndex(dstIndex),
          op2(0b10)
    {
        (void)(intriName);
        type = GlobalParams::Instance().dataBtypeMap.at(dataType);
    }
};

struct VecPandEncoding {
    union {
        uint32_t instrValue;
        struct {
            uint32_t op3 : 7;
            uint32_t reserved0 : 3;
            uint32_t pgIndex : 3;
            uint32_t pmIndex : 3;
            uint32_t reserved1 : 2;
            uint32_t op1 : 2;
            uint32_t pnIndex : 3;
            uint32_t reserved2 : 2;
            uint32_t pdIndex : 3;
            uint32_t reserved3 : 2;
            uint32_t op2 : 2;
        };
    };
    VecPandEncoding(std::string intrinName, uint8_t pdIndexIn, uint8_t pmIndexIn, uint8_t pnIndexIn, uint8_t pgIndexIn)
        : op3(0b1010010),
          reserved0(0b000),
          pgIndex(pgIndexIn),
          pmIndex(pmIndexIn),
          reserved1(0b00),
          op1(0b01),
          pnIndex(pnIndexIn),
          reserved2(0b00),
          pdIndex(pdIndexIn),
          reserved3(0b00),
          op2(0b10)
    {
        (void)(intrinName);
    }
};

struct VecSprclrEncoding {
    union {
        uint32_t instrValue;
        struct {
            uint32_t op3 : 8;
            uint32_t sprId1 : 2;
            uint32_t reserved0 : 15;
            uint32_t sprId0 : 5;
            uint32_t op2 : 2;
        };
    };
    explicit VecSprclrEncoding(uint8_t sprId)
        : op3(0b00010011),
          reserved0(0b000000000000000),
          op2(0b01)
    {
        (void)sprId;
        sprId1 = 0b10;
        sprId0 = 0b10010;
    }
};

struct VecVsturEncoding {
    union {
        uint32_t instrValue;
        struct {
            uint32_t offsetType : 2;
            uint32_t op1 : 5;
            uint32_t tagP : 1;
            uint32_t udIndex : 2;
            uint32_t reserved0 : 9;
            uint32_t snIndex : 6;
            uint32_t vdIndex : 5;
            uint32_t op2 : 2;
        };
    };
 
    VecVsturEncoding(uint8_t vdIndexIn, uint8_t snIndexIn, uint8_t udIndexIn, uint8_t postTag)
        : offsetType(0b11),
          op1(0b10011),
          tagP(postTag),
          udIndex(udIndexIn),
          reserved0(0b000000000),
          vdIndex(vdIndexIn),
          op2(0b01)
    {
        snIndex = Sreg6bitEncoding(snIndexIn);
    }
};

struct VecVstarEncoding {
    union {
        uint32_t instrValue;
        struct {
            uint32_t offsetType : 2;
            uint32_t op1 : 6;
            uint32_t udIndex : 2;
            uint32_t reserved0 : 9;
            uint32_t snIndex : 6;
            uint32_t reserved1 : 5;
            uint32_t op2 : 2;
        };
    };
 
    VecVstarEncoding(uint8_t snIndexIn, uint8_t udIndexIn)
        : offsetType(0b11),
          op1(0b010010),
          udIndex(udIndexIn),
          reserved0(0b000000000),
          reserved1(0b00000),
          op2(0b01)
    {
        snIndex = Sreg6bitEncoding(snIndexIn);
    }
};

struct VecVldasEncoding {
    union {
        uint32_t instrValue;
        struct {
            uint32_t op3 : 3;
            uint32_t offsetType : 2;
            uint32_t reserved0 : 14;
            uint32_t snIndex : 6;
            uint32_t udIndex : 2;
            uint32_t reserved1 : 3;
            uint32_t op1 : 2;
        };
    };
 
    VecVldasEncoding(uint8_t snIndexIn, uint8_t udIndexIn)
        : op3(0b001),
          offsetType(0b11),
          reserved0(0b00000000000000),
          udIndex(udIndexIn),
          reserved1(0b000),
          op1(0b00)
    {
        snIndex = Sreg6bitEncoding(snIndexIn);
    }
};

struct VecVldusEncoding {
    union {
        uint32_t instrValue;
        struct {
            uint32_t op3 : 3;
            uint32_t offsetType : 2;
            uint32_t tagP : 1;
            uint32_t udIndex : 2;
            uint32_t reserved0 : 3;
            uint32_t stIndex : 6;
            uint32_t reserved1 : 2;
            uint32_t snIndex : 6;
            uint32_t vdIndex : 5;
            uint32_t op1 : 2;
        };
    };
 
    VecVldusEncoding(uint8_t vdIndexIn, uint8_t snIndexIn, uint8_t stIndexIn, uint8_t udIndexIn)
        : op3(0b010),
          offsetType(0b10),
          tagP(0b1),
          udIndex(udIndexIn),
          reserved0(0b000),
          reserved1(0b00),
          op1(0b00)
    {
        stIndex = Sreg6bitEncoding(stIndexIn);
        snIndex = Sreg6bitEncoding(snIndexIn);
        vdIndex = Sreg6bitEncoding(vdIndexIn);
    }
};

struct VecVgather2Encoding {
    union {
        uint32_t instrValue;
        struct {
            uint32_t op3 : 6;
            uint32_t type : 2;
            uint32_t pg : 3;
            uint32_t vn : 5;
            uint32_t reserved0 : 3;
            uint32_t sn : 6;
            uint32_t vd : 5;
            uint32_t op1 : 2;
        };
    };

    VecVgather2Encoding(std::string dataType, uint8_t pgIn, uint8_t vnIn, uint8_t snIn, uint8_t vdIn)
        : op3(0b000000), pg(pgIn), vn(vnIn), vd(vdIn), reserved0(0b000), op1(0b00)
    {
        sn = Sreg6bitEncoding(snIn);
        type = GlobalParams::Instance().dataBtypeMap.at(dataType);
    }
};

struct VecVgatherbEncoding {
    union {
        uint32_t instrValue;
        struct {
            uint32_t op3 : 6;
            uint32_t type : 2;
            uint32_t pg : 3;
            uint32_t vn : 5;
            uint32_t reserved0 : 3;
            uint32_t sn : 6;
            uint32_t vd : 5;
            uint32_t op1 : 2;
        };
    };

    VecVgatherbEncoding(uint8_t pgIn, uint8_t vnIn, uint8_t snIn, uint8_t vdIn)
        : op3(0b000010), type(0b00), pg(pgIn), vn(vnIn), sn(snIn), vd(vdIn), reserved0(0b000), op1(0b00)
    {
    }
};

struct VecVscatterEncoding {
    union {
        uint32_t instrValue;
        struct {
            uint32_t op3 : 2;
            uint32_t type : 2;
            uint32_t other : 4;
            uint32_t pg : 3;
            uint32_t vn : 5;
            uint32_t reserved0 : 3;
            uint32_t sn : 6;
            uint32_t vd : 5;
            uint32_t op1 : 2;
        };
    };

    VecVscatterEncoding(std::string dataType, uint8_t pgIn, uint8_t vnIn, uint8_t snIn, uint8_t vdIn)
        : op3(0b11), other(0b0000), pg(pgIn), vn(vnIn), reserved0(0b000), sn(snIn), vd(vdIn), op1(0b01)
    {
        type = GlobalParams::Instance().dataBtypeMap.at(dataType);
    }
};

struct LoadSrcToDst2DTransEncoding {
    union {
        uint32_t instrValue;
        struct {
            uint32_t dstID : 1;
            uint32_t reserved0 : 1;
            uint32_t xt : 5;
            uint32_t xm : 5;
            uint32_t xn : 5;
            uint32_t xd : 5;
            uint32_t dtype : 2;
            uint32_t op3 : 3;
            uint32_t op2 : 2;
            uint32_t op1 : 3;
        };
    };

    union {
        uint64_t xmValue;
        struct {
            uint64_t indexID : 16;
            uint64_t repeatTimes : 8;
            uint64_t xnSourceStride : 16;
            uint64_t xmReserved1 : 4;
            uint64_t dstGap : 16;
            uint64_t xmReserved2 : 3;
            uint64_t addrMode : 1;
        };
    };

    union {
        uint64_t xtValue;
        struct {
            uint64_t dstFracGap : 16;
            uint64_t xtReserved1 : 48;
        };
    };

    LoadSrcToDst2DTransEncoding(uint32_t dstIDIn, uint32_t dataType, uint32_t addrCalMode,
        const LoadData2dTransposeParams& intriParams)
        : dstID(dstIDIn),
          reserved0(0),
          xt(0b00001),
          xm(0b00010),
          xn(0b00011),
          xd(0b00100),
          dtype(dataType),
          op3(0b101),
          op2(0b01),
          op1(0b011),
          indexID(intriParams.startIndex),
          repeatTimes(intriParams.repeatTimes),
          xnSourceStride(intriParams.srcStride),
          xmReserved1(0),
          dstGap(intriParams.dstGap),
          xmReserved2(0),
          addrMode(addrCalMode),
          dstFracGap(intriParams.dstFracGap),
          xtReserved1(0)
    {}
};

struct LoadSrcToDst2DTransV2Encoding {
    union {
        uint32_t instrValue;
        struct {
            uint32_t dstID : 1;
            uint32_t reserved0 : 1;
            uint32_t xt : 5;
            uint32_t xm : 5;
            uint32_t xn : 5;
            uint32_t xd : 5;
            uint32_t dtype : 2;
            uint32_t op3 : 3;
            uint32_t op2 : 2;
            uint32_t op1 : 3;
        };
    };
 
    union {
        uint64_t xmValue;
        struct {
            uint64_t indexID : 16;
            uint64_t repeatTimes : 8;
            uint64_t xnSourceStride : 16;
            uint64_t xmReserved1 : 4;
            uint64_t dstGap : 16;
            uint64_t xmReserved2 : 1;
            uint64_t xmReserved3 : 2;
            uint64_t addrMode : 1;
        };
    };
 
    union {
        uint64_t xtValue;
        struct {
            uint64_t dstFracGap : 16;
            uint64_t srcFracGap : 16;
            uint64_t xtReserved1 : 32;
        };
    };
 
    LoadSrcToDst2DTransV2Encoding(uint32_t dstIDIn, uint32_t dataType, uint32_t addrCalMode,
        const LoadData2dTransposeParamsV2& intriParams)
        : dstID(dstIDIn),
          reserved0(0),
          xt(0b00001),
          xm(0b00010),
          xn(0b00011),
          xd(0b00100),
          dtype(dataType),
          op3(0b101),
          op2(0b01),
          op1(0b011),
          indexID(intriParams.startIndex),
          repeatTimes(intriParams.repeatTimes),
          xnSourceStride(intriParams.srcStride),
          xmReserved1(0),
          dstGap(intriParams.dstGap),
          xmReserved2(0),
          xmReserved3(0),
          addrMode(addrCalMode),
          dstFracGap(intriParams.dstFracGap),
          srcFracGap(intriParams.srcFracGap),
          xtReserved1(0)
    {}
};

template <typename T>
struct LoadL1ToDst3Dv1Encoding {
    union {
        uint32_t instrValue;
        struct {
            uint32_t cSize : 1;
            uint32_t dst0 : 1;
            uint32_t xt : 5;
            uint32_t xm : 5;
            uint32_t xn : 5;
            uint32_t xd : 5;
            uint32_t dataType : 1;
            uint32_t dst1 : 1;
            uint32_t reserved : 3;
            uint32_t op1 : 2;
            uint32_t op2 : 3;
        };
    };

    union {
        uint64_t xmValue;
        struct {
            uint64_t cDimensionIndex : 12;
            uint64_t xmReserved : 4;
            uint64_t fetchPositionInFilterW : 8;
            uint64_t fetchPositionInFilterH : 8;
            uint64_t startLftTopW : 16;
            uint64_t startLftTopH : 16;
        };
    };

    union {
        uint64_t fmatrixValue;
        struct {
            uint64_t featureMapSizeW : 16;
            uint64_t featureMapSizeH : 16;
            uint64_t paddingSizeLeft : 8;
            uint64_t paddingSizeRight : 8;
            uint64_t paddingSizeTop : 8;
            uint64_t paddingSizeBottom : 8;
        };
    };

    union {
        uint64_t xtValue;
        struct {
            uint64_t strideSizeW : 6;
            uint64_t strideSizeH : 6;
            uint64_t filterSizeW : 8;
            uint64_t filterSizeH : 8;
            uint64_t dilationSizeW : 8;
            uint64_t dilationSizeH : 8;
            uint64_t jumpOffsetSizeDst : 8;
            uint64_t repeatMode : 1;
            uint64_t xtReserved : 3;
            uint64_t repeatTime : 8;
        };
    };

    LoadL1ToDst3Dv1Encoding(uint32_t dst0In, uint32_t dst1In, uint32_t dstType, const LoadData3DParamsV1<T>& intriParams)
        : dst0(dst0In),
          dst1(dst1In),
          cSize(intriParams.cSize),
          xt(0b00100),
          xm(0b00001),
          xn(0b00010),
          xd(0b00011),
          dataType(dstType),
          reserved(0b11),
          op1(0),
          op2(0b11),

          cDimensionIndex(intriParams.c1Index),
          xmReserved(0),
          fetchPositionInFilterW(intriParams.fetchFilterW),
          fetchPositionInFilterH(intriParams.fetchFilterH),
          startLftTopW(intriParams.leftTopW),
          startLftTopH(intriParams.leftTopH),

          featureMapSizeW(intriParams.l1W),
          featureMapSizeH(intriParams.l1H),
          paddingSizeLeft(intriParams.padList[PDDING_SIZE_LEFT_INDEX]),
          paddingSizeRight(intriParams.padList[PDDING_SIZE_RIGHT_INDEX]),
          paddingSizeTop(intriParams.padList[PDDING_SIZE_TOP_INDEX]),
          paddingSizeBottom(intriParams.padList[PDDING_SIZE_BOTTOM_INDEX]),

          strideSizeW(intriParams.strideW),
          strideSizeH(intriParams.strideH),
          filterSizeW(intriParams.filterW),
          filterSizeH(intriParams.filterH),
          dilationSizeW(intriParams.dilationFilterW),
          dilationSizeH(intriParams.dilationFilterH),
          jumpOffsetSizeDst(intriParams.jumpStride),
          repeatMode(intriParams.repeatMode),
          xtReserved(0),
          repeatTime(intriParams.repeatTime)
    {}
};


template <typename T>
struct LoadL1ToDst3Dv2Encoding {
    union {
        uint32_t instrValue;
        struct {
            uint32_t reserved : 1;
            uint32_t dst0 : 1;
            uint32_t xt : 5;
            uint32_t xm : 5;
            uint32_t xn : 5;
            uint32_t xd : 5;
            uint32_t dataType0 : 1;
            uint32_t dst1 : 1;
            uint32_t reserved0 : 1;
            uint32_t dataType1 : 1;
            uint32_t reserved1 : 1;
            uint32_t op1 : 2;
            uint32_t op2 : 3;
        };
    };

    union {
        uint64_t xmValue;
        struct {
            uint64_t kDirectionExtensionSteps : 16;
            uint64_t mDirectionExtensionSteps : 16;
            uint64_t kDirectionStartPosition : 16;
            uint64_t mDirectionStartPosition : 16;
        };
    };

    union {
        uint64_t fmatrixValue;
        struct {
            uint64_t featureMapSizeW : 16;
            uint64_t featureMapSizeH : 16;
            uint64_t paddingSizeLeft : 8;
            uint64_t paddingSizeRight : 8;
            uint64_t paddingSizeTop : 8;
            uint64_t paddingSizeBottom : 8;
        };
    };

    union {
        uint64_t xtValue;
        struct {
            uint64_t strideSizeW : 6;
            uint64_t strideSizeH : 6;
            uint64_t filterW : 8;
            uint64_t filterH : 8;
            uint64_t dilationSizeW : 8;
            uint64_t dilationSizeH : 8;
            bool filterSizeW : 1;
            bool filterSizeH : 1;
            bool transpose : 1;
            bool fmatrixCtrl : 1;
            uint64_t channelSize : 16;
        };
    };

    LoadL1ToDst3Dv2Encoding(uint32_t dst0In, uint32_t dst1In, uint32_t dataType0In, uint32_t dataType1In,
        const LoadData3DParamsV2<T>& intriParams)
        : dst0(dst0In),
          dst1(dst1In),
          dataType0(dataType0In),
          dataType1(dataType1In),
          reserved(0),
          xt(0b00100),
          xm(0b00001),
          xn(0b00010),
          xd(0b00011),
          reserved0(1),
          reserved1(1),
          op1(0),
          op2(0b011),

          kDirectionExtensionSteps(intriParams.kExtension),
          mDirectionExtensionSteps(intriParams.mExtension),
          kDirectionStartPosition(intriParams.kStartPt),
          mDirectionStartPosition(intriParams.mStartPt),

          featureMapSizeW(intriParams.l1W),
          featureMapSizeH(intriParams.l1H),
          paddingSizeLeft(intriParams.padList[PDDING_SIZE_LEFT_INDEX]),
          paddingSizeRight(intriParams.padList[PDDING_SIZE_RIGHT_INDEX]),
          paddingSizeTop(intriParams.padList[PDDING_SIZE_TOP_INDEX]),
          paddingSizeBottom(intriParams.padList[PDDING_SIZE_BOTTOM_INDEX]),

          strideSizeW(intriParams.strideW),
          strideSizeH(intriParams.strideH),
          filterW(intriParams.filterW),
          filterH(intriParams.filterH),
          dilationSizeW(intriParams.dilationFilterW),
          dilationSizeH(intriParams.dilationFilterH),
          filterSizeW(intriParams.filterSizeW),
          filterSizeH(intriParams.filterSizeH),
          transpose(intriParams.enTranspose),
          fmatrixCtrl(intriParams.fMatrixCtrl),
          channelSize(intriParams.channelSize)
    {}
};


struct MmadMmadEncoding {
    union {
        uint32_t instrValue;
        struct {
            uint32_t dataType0 : 1;
            uint32_t reserved0 : 1; // 0b0
            uint32_t xt : 5;
            uint32_t xm : 5;
            uint32_t xn : 5;
            uint32_t xd : 5;
            uint32_t dataType1 : 3;
            uint32_t op1 : 4;       // 0b1000
            uint32_t op0 : 3;       // 0b111
        };
    };

    union {
        uint64_t xtValue;
        struct {
            uint64_t m : 12;
            uint64_t k : 12;
            uint64_t n : 12;
            uint64_t featOffset : 8; // not support in 1982
            uint64_t smaskOffset : 7; // reserved
            uint64_t xtReserved0 : 4;
            uint64_t unitFlag : 2;
            uint64_t xtReserved1 : 1;
            uint64_t xtReserved2 : 1;
            uint64_t dTypeControl : 1;   // not support in 1982
            uint64_t isWeightOffset : 1; // not support in 1982
            uint64_t gemvCtrl : 1;
            uint64_t cmatrixSource : 1;
            uint64_t initValControlC : 1; // [63]
        };
    };

    MmadMmadEncoding(uint32_t dstType, uint16_t inputM, uint16_t inputK, uint16_t inputN, uint8_t unitFlagIn,
        bool gemvCtrlIn, bool cmatrixSourceIn, bool cmatrixInitVal)
        : reserved0(0),
          xt(0b00100),
          xm(0b00001),
          xn(0b00010),
          xd(0b00011),
          op1(0b1000),
          op0(0b111),

          m(inputM),
          k(inputK),
          n(inputN),
          featOffset(0),
          smaskOffset(0),
          xtReserved0(0),
          unitFlag(unitFlagIn),
          xtReserved1(0),
          gemvCtrl(gemvCtrlIn),
          xtReserved2(0),
          dTypeControl(0),
          isWeightOffset(0),
          cmatrixSource(cmatrixSourceIn),
          initValControlC(cmatrixInitVal)
    {
        dataType0 = (dstType >> 3) & 0b1; // data_type[3]
        dataType1 = dstType & 0b111;      // data_type[2:0]
    }
};


struct MmadMxEncoding {
    union {
        uint32_t instrValue;
        struct {
            uint32_t reserved0 : 2; // 0b00
            uint32_t xt : 5;
            uint32_t xm : 5;
            uint32_t xn : 5;
            uint32_t xd : 5;
            uint32_t dataType : 3;
            uint32_t op1 : 4;       // 0b1001
            uint32_t op0 : 3;       // 0b111
        };
    };

    union {
        uint64_t xtValue;
        struct {
            uint64_t m : 12;
            uint64_t k : 12;
            uint64_t n : 12;
            uint64_t xtReserved0 : 8;
            uint64_t xtReserved1 : 7;
            uint64_t xtReserved2 : 4;
            uint64_t unitFlag : 2;
            uint64_t xtReserved3 : 1;
            uint64_t xtReserved4 : 1;
            uint64_t xtReserved5 : 1;
            uint64_t xtReserved6 : 1;
            uint64_t gemvDisable : 1;
            uint64_t cmatrixSource : 1;
            uint64_t initValControlC : 1; // [63]
        };
    };

    MmadMxEncoding(uint32_t dataTypeIn, uint16_t inputM, uint16_t inputK, uint16_t inputN, uint8_t unitFlagIn,
        bool gemvDisableIn, bool cmatrixSourceIn, bool cmatrixInitVal)
        : reserved0(0b00),
          xt(0b00100),
          xm(0b00001),
          xn(0b00010),
          xd(0b00011),
          dataType(dataTypeIn),
          op1(0b1001),
          op0(0b111),

          m(inputM),
          k(inputK),
          n(inputN),
          xtReserved0(0),
          xtReserved1(0),
          xtReserved2(0),
          unitFlag(unitFlagIn),
          xtReserved3(0),
          xtReserved4(0),
          xtReserved5(0),
          xtReserved6(0),
          gemvDisable(gemvDisableIn),
          cmatrixSource(cmatrixSourceIn),
          initValControlC(cmatrixInitVal)
    {}
};


struct BrcUbToDstEncoding {
    union {
        uint32_t instrValue;
        struct {
            uint32_t dstID : 1;
            uint32_t conversion : 1;
            uint32_t reserved : 5;
            uint32_t xm : 5;
            uint32_t xn : 5;
            uint32_t xd : 5;
            uint32_t reserved1 : 5;
            uint32_t op1 : 2;
            uint32_t op2 : 3;
        };
    };

    union {
        uint64_t xmValue;
        struct {
            uint64_t bursts : 8;
            uint64_t transferLength : 8;
            uint64_t sourceGapSize : 8;
            uint64_t destinationGapSize : 8;
            uint64_t xmReserved : 32;
        };
    };

    BrcUbToDstEncoding(uint32_t idType, uint32_t isConversion, uint64_t nburst, uint64_t burstLen,
        uint64_t sourceGapSizeIn, uint64_t destinationGapSizeIn)
        : dstID(idType),
          conversion(isConversion),
          reserved(0),
          xm(0b00001),
          xn(0b00010),
          xd(0b00011),
          reserved1(0b00011),
          op1(0),
          op2(0b011),

          bursts(nburst),
          transferLength(burstLen),
          sourceGapSize(sourceGapSizeIn),
          destinationGapSize(destinationGapSizeIn),
          xmReserved(0)
    {}
};

struct VBS32Encoding {
    union {
        uint32_t instrValue;
        struct {
            uint32_t reserved1 : 1;
            uint32_t regType : 1;
            uint32_t xt : 5;
            uint32_t xm : 5;
            uint32_t xn : 5;
            uint32_t xd : 5;
            uint32_t dataType : 3;
            uint32_t op1 : 4; // 0b0010
            uint32_t op2 : 3; // 0b100
        };
    };

    union {
        uint64_t xtValue;
        struct {
            uint64_t reserved2 : 56;
            uint64_t repeatTime : 8; // Xt[63:56]: repeat_times
        };
    };

    VBS32Encoding(uint64_t dataTypeIn, uint64_t repeat)
        : dataType(dataTypeIn),
          reserved1(0),
          regType(1),
          xm(0b00010),
          op1(0b0010),
          op2(0b100),
          xt(0b00001),
          xn(0b00011),
          xd(0b00100),
          repeatTime(repeat)
    {}
};

struct MrgSortEncoding {
    union {
        uint32_t instrValue;
        struct {
            uint32_t reserved1 : 1;
            uint32_t dstID : 1;
            uint32_t xt : 5;
            uint32_t xm : 5;
            uint32_t xn : 5;
            uint32_t xd : 5;
            uint32_t dataType : 3;
            uint32_t op1 : 4; // 0b0010
            uint32_t op2 : 3; // 0b100
        };
    };

    union {
        uint64_t xnValue;
        struct {
            uint64_t list1 : 16;
            uint64_t list2 : 16;
            uint64_t list3 : 16;
            uint64_t list4 : 16;
        };
    };

    union {
        uint64_t xmValue;
        struct {
            uint64_t list1Len : 16;
            uint64_t list2Len : 16;
            uint64_t list3Len : 16;
            uint64_t list4Len : 16;
        };
    };

    union {
        uint64_t xtValue;
        struct {
            uint64_t repeatTime : 8;
            uint64_t validBit : 4; // 4'b1111, 4'b0111, 4'b0011, 4'b0001
            uint64_t ifExhaustedSuspension : 1;
            uint64_t reserved : 51;
        };
    };

    MrgSortEncoding(uint64_t dataTypeIn, uint64_t proposalSize, const std::vector<uint64_t>& srcs,
        const MrgSort4Info& params)
        : reserved1(1),
          dstID(1),
          xm(0b00010),
          dataType(dataTypeIn),
          op1(0b0010),
          op2(0b100),
          xt(0b00001),
          xn(0b00011),
          xd(0b00100),

          repeatTime(params.repeatTimes),
          validBit(params.validBit),
          ifExhaustedSuspension(params.ifExhaustedSuspension),

          list1(srcs[MRG4_SORT_REGION_PROPOSALS_QUE1] / proposalSize),
          list2(srcs[MRG4_SORT_REGION_PROPOSALS_QUE2] / proposalSize),
          list3(srcs[MRG4_SORT_REGION_PROPOSALS_QUE3] / proposalSize),
          list4(srcs[MRG4_SORT_REGION_PROPOSALS_QUE4] / proposalSize),
          list1Len(params.elementLengths[MRG4_SORT_REGION_PROPOSALS_QUE1]),
          list2Len(params.elementLengths[MRG4_SORT_REGION_PROPOSALS_QUE2]),
          list3Len(params.elementLengths[MRG4_SORT_REGION_PROPOSALS_QUE3]),
          list4Len(params.elementLengths[MRG4_SORT_REGION_PROPOSALS_QUE4])
    {}
};

struct CreateCxMatrixEncoding {
    union {
        uint32_t instrValue;
        struct {
            uint32_t dstID : 2;
            uint32_t type : 1;
            uint32_t reserved : 4;
            uint32_t xm : 5;
            uint32_t reserved1 : 5;
            uint32_t xd : 5;
            uint32_t reserved2 : 5;
            uint32_t op1 : 2;
            uint32_t op0 : 3;
        };
    };

    union {
        uint64_t xmValue;
        struct {
            uint64_t repeatTimes : 15;
            uint64_t xmReserved : 1;
            uint64_t blockNumber : 15;
            uint64_t xmReserved1 : 1;
            uint64_t repeatGap : 15;
            uint64_t xmReserved2 : 17;
        };
    };

    CreateCxMatrixEncoding(uint32_t idType, uint64_t repeat, int32_t typeSize)
        : dstID(idType),
          reserved(0),
          xm(0b00001),
          reserved1(0b00000),
          xd(0b00011),
          reserved2(0b00001),
          op1(0),
          op0(0b011),

          xmReserved(0b0),
          xmReserved1(0b0),
          xmReserved2(0)
    {
        // b16:0, b32:1
        if (typeSize == sizeof(float)) {
            type = 1;
        } else {
            type = 0;
        }
        repeatTimes = repeat & 0x7FFF;
        blockNumber = (repeat >> 16) & 0x7FFF; // Xt[16:30]
        repeatGap = (repeat >> 32) & 0x7FFF;  // Xt[32:46]
    }
};

struct LoadSrcToDst2DEncoding {
    union {
        uint32_t instrValue;
        struct {
            uint32_t dstID0 : 1;
            uint32_t dstID1DataType1 : 1;
            uint32_t transpose : 1;
            uint32_t dataType : 1;
            uint32_t srcID : 1;
            uint32_t addrCalMode : 1;
            uint32_t reserved1 : 1;
            uint32_t xm : 5;
            uint32_t xn : 5;
            uint32_t xd : 5;
            uint32_t reserved : 5;
            uint32_t op1 : 2;
            uint32_t op2 : 3;
        };
    };

    union {
        uint64_t xmValue;
        struct {
            uint64_t indexID : 16;
            uint64_t repeatTimes : 8;
            uint64_t xnSourceStride : 16;
            uint64_t sidNum : 4;
            uint64_t xdDstStride : 16;
            uint64_t xmReserved : 4;
        };
    };

    LoadSrcToDst2DEncoding(uint32_t dstID, uint32_t dataTypeIn, uint32_t srcIDIn, uint32_t addrCalModeIn,
        const LoadData2dParams& intriParams)
        : dstID0(dstID),
          transpose(intriParams.ifTranspose),
          dataType(dataTypeIn),
          srcID(srcIDIn),
          addrCalMode(addrCalModeIn),
          reserved1(0),
          xm(0b00001),
          xn(0b00010),
          xd(0b00011),
          reserved(0),
          op1(0),
          op2(0b011),
          indexID(intriParams.startIndex),
          repeatTimes(intriParams.repeatTimes),
          xnSourceStride(intriParams.srcStride),
          sidNum(intriParams.sid),
          xdDstStride(intriParams.dstGap),
          xmReserved(0)
    {
        if (intriParams.ifTranspose) {
            dstID1DataType1 = dataType >> 1;
        } else {
            dstID1DataType1 = dstID >> 1;
        }
    }
};

struct LoadOutToDst2DV2Encoding {
    union {
        uint32_t instrValue;
        struct {
            uint32_t type : 2;
            uint32_t xt : 5;
            uint32_t xm : 5;
            uint32_t xn : 5;
            uint32_t xd : 5;
            uint32_t instrType : 5;
            uint32_t op1 : 2;
            uint32_t op0 : 3;
        };
    };
 
    union {
        uint64_t xmValue;
        struct {
            uint64_t mStartPosition : 32;
            uint64_t kStartPosition : 32;
        };
    };
 
    union {
        uint64_t xtValue;
        struct {
            uint64_t dstStride : 8;
            uint64_t reserved0 : 4;
            uint64_t mStep : 8;
            uint64_t reserved1 : 4;
            uint64_t kStep : 8;
            uint64_t reserved2 : 4;
            uint64_t sid : 4;
            uint64_t reserved3 : 20;
            uint64_t l2CacheCtrl : 4;
        };
    };
 
    LoadOutToDst2DV2Encoding(uint32_t dstID, const LoadData2DParamsV2 &intriParams)
        : type(dstID),
          xt(0b00100),
          xm(0b00001),
          xn(0b00010),
          xd(0b00011),
          instrType(0b11000),
          op1(0),
          op0(0b011),
          mStartPosition(intriParams.mStartPosition),
          kStartPosition(intriParams.kStartPosition),
          l2CacheCtrl(0),
          sid(intriParams.sid),
          reserved3(0),
          kStep(intriParams.kStep),
          mStep(intriParams.mStep),
          dstStride(intriParams.dstStride)
    {
        if (dstID == HALF_FACTOR) { // dst is L1
            reserved0 = intriParams.dstStride >> ONE_BYTE_BIT_SIZE; // if L1, Xt[11 : 0]
            reserved1 = intriParams.mStep >> ONE_BYTE_BIT_SIZE; // if L1, Xt[23 : 12]
            reserved2 = intriParams.kStep >> ONE_BYTE_BIT_SIZE; // if L1, Xt[35 : 24]
        } else { // dst is L0A/L0B
            reserved0 = 0;
            reserved1 = 0;
            reserved2 = 0;
        }
    }
};

struct LoadL1ToDst2DV2Encoding {
    union {
        uint32_t instrValue;
        struct {
            uint32_t type : 1;
            uint32_t transpose : 1;
            uint32_t xt : 5;
            uint32_t xm : 5;
            uint32_t xn : 5;
            uint32_t xd : 5;
            uint32_t instrType : 2;
            uint32_t op2 : 3;
            uint32_t op1 : 2;
            uint32_t op0 : 3;
        };
    };

    union {
        uint64_t xmValue;
        struct {
            uint64_t mStartPosition : 16;
            uint64_t kStartPosition : 16;
            uint64_t mStep : 8;
            uint64_t kStep : 8;
            uint64_t reserved : 16;
        };
    };

    union {
        uint64_t xtValue;
        struct {
            uint64_t srcStride : 16;
            uint64_t dstStride : 16;
            uint64_t reserved0 : 32;
        };
    };

    LoadL1ToDst2DV2Encoding(uint32_t dstID, uint32_t dataType, const LoadData2DParamsV2 &intriParams)
        : type(dstID),
          transpose(intriParams.ifTranspose),
          xt(0b00100),
          xm(0b00001),
          xn(0b00010),
          xd(0b00011),
          instrType(dataType),
          op2(0b100),
          op1(0b01),
          op0(0b011),
          mStartPosition(intriParams.mStartPosition),
          kStartPosition(intriParams.kStartPosition),
          mStep(intriParams.mStep),
          kStep(intriParams.kStep),
          reserved(0),
          srcStride(intriParams.srcStride),
          dstStride(intriParams.dstStride),
          reserved0(0)
    {}
};


struct LoadL1ToDstMx2DV2Encoding {
    union {
        uint32_t instrValue;
        struct {
            uint32_t dstID : 1;
            uint32_t reserved : 1;
            uint32_t xt : 5;
            uint32_t xm : 5;
            uint32_t xn : 5;
            uint32_t xd : 5;
            uint32_t packed : 5;
            uint32_t op1 : 2;
            uint32_t op0 : 3;
        };
    };

    union {
        uint64_t xmValue;
        struct {
            uint64_t xStartPosition : 16;
            uint64_t yStartPosition : 16;
            uint64_t xStep : 8;
            uint64_t yStep : 8;
            uint64_t xmReserved : 16;
        };
    };

    union {
        uint64_t xtValue;
        struct {
            uint64_t srcStride : 16;
            uint64_t dstStride : 16;
            uint64_t xtReserved : 32;
        };
    };

    LoadL1ToDstMx2DV2Encoding(uint32_t dstIDIn, const LoadData2DMxParams &intriParams)
        : dstID(dstIDIn),
          xt(0b00100),
          xm(0b00001),
          xn(0b00010),
          xd(0b00011),
          packed(0b11000),
          op1(0b10),
          op0(0b011),
          xStartPosition(intriParams.xStartPosition),
          yStartPosition(intriParams.yStartPosition),
          xStep(intriParams.xStep),
          yStep(intriParams.yStep),
          xmReserved(0),
          srcStride(intriParams.srcStride),
          dstStride(intriParams.dstStride),
          xtReserved(0)
    {}
};

// dst scope for OUT/L1
struct FixL0cToDstEncoding {
    union {
        uint32_t instrValue;
        struct {
            uint32_t dataType : 2;
            uint32_t xt : 5;
            uint32_t xm : 5;
            uint32_t xn : 5;
            uint32_t xd : 5;
            uint32_t reserved0 : 2;
            uint32_t dstPos : 2;    // 0b10->OUT, 0b11->L1, 0b01->UB
            uint32_t reserved1 : 3; // 0b000
            uint32_t op0 : 3;       // 0b110
        };
    };
    union {
        uint64_t xmValue;
        struct {
            uint64_t sid : 4;        // Xm[3:0]
            uint64_t n : 12;         // Xm[15:4]
            uint64_t m : 16;         // Xm[31:16]
            uint64_t dstStride : 32; // Xm[63:32]
        };
    };

    union {
        uint64_t xtValue;
        struct {
            uint64_t srcStride : 16;          // Xt[15:0]
            uint64_t l2CacheCtl : 4;          // Xt[19:16]
            uint64_t xtReserved0 : 9;         // Xt[28:20]
            uint64_t signBitForQuantPre : 1;  // Xt[29]
            uint64_t clipReluPre : 2;         // Xt[31:30]
            uint64_t unitFlag : 2;            // Xt[33:32]
            uint64_t quantPreMode : 5;        // Xt[38:34]
            uint64_t reluMode : 3;            // Xt[41:39]
            uint64_t splitEn : 1;             // Xt[42]
            uint64_t nz2ndEn : 1;             // Xt[43]
            uint64_t quantPost : 5;           // Xt[48:44]
            uint64_t reluPost : 3;            // Xt[51:49]
            uint64_t clipReluPost : 1;        // Xt[52]
            uint64_t loopEnhanceEn : 1;       // Xt[53]
            uint64_t eltwiseOp : 3;           // Xt[56:54]
            uint64_t eltwiseAntqEn : 1;       // Xt[57]
            uint64_t loopEnhanceMergeEn : 1;  // Xt[58]
            uint64_t c0PadEn : 1;             // Xt[59]
            uint64_t winoPostEn : 1;          // Xt[60]
            uint64_t broadcastEn : 1;         // Xt[61]
            uint64_t nz2dnEn : 1;             // Xt[62]
            uint64_t xtReserved1 : 1;         // Xt[63]
        };
    };

    FixL0cToDstEncoding(uint32_t srcType, uint8_t dstPosIn, uint8_t sidIn, uint16_t inputN, uint16_t inputM,
        uint32_t dstStrideIn, uint16_t srcStrideIn, uint8_t quantPreModeIn, uint8_t reluModeIn,
        bool splitEnIn, bool nz2ndEnIn, bool nz2dnEnIn)
        : dataType(srcType),
          xt(0b00100),
          xm(0b00001),
          xn(0b00010),
          xd(0b00011),
          reserved0(0b00),
          dstPos(dstPosIn),
          reserved1(0b000),
          op0(0b110),

          sid(sidIn),
          n(inputN),
          m(inputM),
          dstStride(dstStrideIn),
          srcStride(srcStrideIn),
          l2CacheCtl(0),
          xtReserved0(0),
          clipReluPre(0),
          unitFlag(0),
          reluMode(reluModeIn),
          splitEn(splitEnIn),
          nz2ndEn(nz2ndEnIn),
          quantPost(0),
          reluPost(0),
          clipReluPost(0),
          loopEnhanceEn(0),
          eltwiseOp(0),
          eltwiseAntqEn(0),
          loopEnhanceMergeEn(0),
          c0PadEn(0),
          winoPostEn(0),
          broadcastEn(0),
          nz2dnEn(nz2dnEnIn),
          xtReserved1(0)
    {
        quantPreMode = quantPreModeIn & 0b11111;           // quantPreMode[4:0]
        signBitForQuantPre = (quantPreModeIn >> 5) & 0b1;  // quantPreMode[5]
    }
};

// dst scope for UB
struct FixL0cToUbEncoding {
    union {
        uint32_t instrValue;
        struct {
            uint32_t dataType : 2;
            uint32_t xt : 5;
            uint32_t xm : 5;
            uint32_t xn : 5;
            uint32_t xd : 5;
            uint32_t reserved0 : 2;
            uint32_t dstPos : 2;    // 0b10->OUT, 0b11->L1, 0b01->UB
            uint32_t reserved1 : 3; // 0b000
            uint32_t op0 : 3;       // 0b110
        };
    };
    union {
        uint64_t xmValue;
        struct {
            uint64_t sid : 4;        // Xm[3:0]
            uint64_t n : 12;         // Xm[15:4]
            uint64_t m : 16;         // Xm[31:16]
            uint64_t dstStride : 32; // Xm[63:32]
        };
    };

    union {
        uint64_t xtValue;
        struct {
            uint64_t srcStride : 16;          // Xt[15:0]
            uint64_t dualDstCtl : 2;          // Xt[17:16]
            uint64_t subBlockId : 1;          // Xt[18]
            uint64_t xtReserved0 : 10;        // Xt[28:19]
            uint64_t signBitForQuantPre : 1;  // Xt[29]
            uint64_t clipReluPre : 2;         // Xt[31:30]
            uint64_t unitFlag : 2;            // Xt[33:32]
            uint64_t quantPreMode : 5;        // Xt[38:34]
            uint64_t reluMode : 3;            // Xt[41:39]
            uint64_t splitEn : 1;             // Xt[42]
            uint64_t nz2ndEn : 1;             // Xt[43]
            uint64_t quantPost : 5;           // Xt[48:44]
            uint64_t reluPost : 3;            // Xt[51:49]
            uint64_t clipReluPost : 1;        // Xt[52]
            uint64_t loopEnhanceEn : 1;       // Xt[53]
            uint64_t eltwiseOp : 3;           // Xt[56:54]
            uint64_t eltwiseAntqEn : 1;       // Xt[57]
            uint64_t loopEnhanceMergeEn : 1;  // Xt[58]
            uint64_t c0PadEn : 1;             // Xt[59]
            uint64_t winoPostEn : 1;          // Xt[60]
            uint64_t broadcastEn : 1;         // Xt[61]
            uint64_t nz2dnEn : 1;             // Xt[62]
            uint64_t xtReserved1 : 1;         // Xt[63]
        };
    };

    FixL0cToUbEncoding(uint32_t srcType, uint8_t dstPosIn, uint8_t sidIn, uint16_t inputN, uint16_t inputM,
        uint32_t dstStrideIn, uint16_t srcStrideIn, uint8_t dualDstCtlIn, bool subBlockIdIn,
        uint8_t quantPreModeIn, uint8_t reluModeIn, bool nz2ndEnIn, bool nz2dnEnIn)
        : dataType(srcType),
          xt(0b00100),
          xm(0b00001),
          xn(0b00010),
          xd(0b00011),
          reserved0(0b00),
          dstPos(dstPosIn),
          reserved1(0b000),
          op0(0b110),

          sid(sidIn),
          n(inputN),
          m(inputM),
          dstStride(dstStrideIn),
          srcStride(srcStrideIn),
          dualDstCtl(dualDstCtlIn),
          subBlockId(subBlockIdIn),
          xtReserved0(0),
          clipReluPre(0),
          unitFlag(0),
          reluMode(reluModeIn),
          splitEn(0),
          nz2ndEn(nz2ndEnIn),
          quantPost(0),
          reluPost(0),
          clipReluPost(0),
          loopEnhanceEn(0),
          eltwiseOp(0),
          eltwiseAntqEn(0),
          loopEnhanceMergeEn(0),
          c0PadEn(0),
          winoPostEn(0),
          broadcastEn(0),
          nz2dnEn(nz2dnEnIn),
          xtReserved1(0)
    {
        quantPreMode = quantPreModeIn & 0b11111;           // quantPreMode[4:0]
        signBitForQuantPre = (quantPreModeIn >> 5) & 0b1;  // quantPreMode[5]
    }
};

struct MoveVAEncoding {
    union {
        uint32_t instrValue;
        struct {
            uint32_t op1 : 5;
            uint32_t n : 3;
            uint32_t d : 3;
            uint32_t xm : 5;
            uint32_t xn : 5;
            uint32_t op2 : 3;
            uint32_t op3 : 5;
            uint32_t op4 : 3;
        };
    };

    MoveVAEncoding(uint32_t vaIndex, uint32_t elementIndex)
        : op1(0b10001),
          n(elementIndex),
          d(vaIndex),
          xm(0b00100),
          xn(0b00001),
          op2(0b101),
          op3(0b10101),
          op4(0b000)
    {}
};

struct VnchwconvEncoding {
    union {
        uint32_t instrValue;
        struct {
            uint32_t dstH : 1;
            uint32_t srcH : 1;
            uint32_t xt : 5;
            uint32_t reserved0 : 5;
            uint32_t vaN : 5;
            uint32_t vaD : 5;
            uint32_t dataType : 3;
            uint32_t op1 : 4;
            uint32_t op0 : 3;
        };
    };

    union {
        uint64_t xtValue;
        struct {
            uint16_t dstStride : 16; // Xt[15:0]
            uint16_t srcStride : 16; // Xt[31:16]
            uint32_t reserved1 : 24; // Xt[55:32]
            uint8_t repeat : 8;      // Xt[63:56]
        };
    };

    VnchwconvEncoding(uint16_t dstStrideIn, uint16_t srcStrideIn, uint8_t repeatIn, uint32_t dstHIn, uint32_t srcHIn,
        uint32_t vaNIn, uint32_t vaDIn, uint32_t dataTypeIn)
        : dstH(dstHIn),
          srcH(srcHIn),
          xt(0b00100),
          reserved0(0b01101),
          vaN(vaNIn),
          vaD(vaDIn),
          dataType(dataTypeIn),
          op1(0b0001),
          op0(0b100),
          dstStride(dstStrideIn),
          srcStride(srcStrideIn),
          reserved1(0),
          repeat(repeatIn)
    {}
};
struct VtransposeEncoding {
    union {
        uint32_t instrValue;
        struct {
            uint32_t reserved0 : 1;
            uint32_t reserved1 : 1;
            uint32_t reserved2 : 5;
            uint32_t reserved3 : 5;
            uint32_t xn : 5;
            uint32_t xd : 5;
            uint32_t dataType : 3;
            uint32_t op1 : 4;
            uint32_t op0 : 3;
        };
    };

    VtransposeEncoding()
        : reserved0(0b0),
          reserved1(0b0),
          reserved2(0b00000),
          reserved3(0b11000),
          xn(0b00010),
          xd(0b00011),
          dataType(0b001),
          op1(0b0001),
          op0(0b100)
    {}
};
} // namespace encoding
} // namespace AscendC
#endif // ASCENDC_ENCODING_DAV_C310_H
