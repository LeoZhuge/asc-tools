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
 * \file encoding_DAV_C100.h
 * \brief
 */
#ifndef ASCENDC_ENCODING_DAV_C100_H
#define ASCENDC_ENCODING_DAV_C100_H
#include <vector>
#include <string>
#include "kernel_utils.h"
#include "kernel_struct_mm.h"
#include "kernel_struct_proposal.h"

namespace AscendC {
namespace encoding {

class GlobalParams {
public:
    static GlobalParams &Instance()
    {
        static GlobalParams instance;
        return instance;
    }
    const std::map<std::string, uint8_t> dtypeMap{
        {"int32_t", 0b00},
        {"half", 0b01},
        {"int16_t", 0b10},
        {"float", 0b11},
        {"uint16_t", 0b10},
    };

    const std::map<std::string, uint8_t> dataTypeMapUnary{
        {"int8_t", 0b011},
        {"half", 0b101},
        {"float", 0b111},
        {"int32_t", 0b100},
        {"int16_t", 0b001},
        {"uint16_t", 0b001},
    };

    const std::map<std::string, uint8_t> dataCopyDstIDMap{
        {"L0C16", 0b0000},
        {"UB", 0b0001},
        {"L1", 0b0010},
        {"OUT", 0b0011},
        {"L0C32", 0b0100},
        {"L0CV16", 0b0101},
        {"L0CV32", 0b0110},
        {"L0CSC16", 0b1000},
        {"L0CSC32", 0b1001},
    };

    const std::map<std::string, uint8_t> dataCopySrcIDMap{
        {"L0C16", 0b0000},
        {"UB", 0b0001},
        {"OUT", 0b0010},
        {"L0C32", 0b0011},
        {"L1", 0b0100},
        {"L0CV16", 0b0101},
        {"L0CV32", 0b0110},
        {"L0CSC16", 0b0111},
        {"L0CSC32", 0b1000},
    };

    const std::map<std::string, uint8_t> vecUnaryReserved1Map{
        {"vexp", 0b00001},
        {"vrsqrt", 0b00010},
        {"vrelu", 0b00011},
        {"vrec", 0b00100},
        {"vln", 0b00101},
        {"vabs", 0b00110},
        {"vnot", 0b10000},
        {"vsqrt", 0b11001},
    };

    const std::map<std::string, uint8_t> dataTypeMap{
        {"b8", 0b000},
        {"b16", 0b001},
        {"b32", 0b010},
        {"s8", 0b011},
        {"s32", 0b100},
        {"f16", 0b101},
        {"fmix", 0b110},
        {"f32", 0b111},
    };

    const std::map<std::string, uint8_t> dataTypeMap1{
        {"int32_t", 0b100},
        {"half", 0b101},
        {"float", 0b111},
        {"fmix", 0b110},
        {"int16_t", 0b001},
        {"uint16_t", 0b001},
    };

    const std::map<std::string, uint8_t> vecBinaryScalarReserved0Map{
        {"vadds", 0b0},
        {"vmuls", 0b1},
    };

    const std::map<std::string, uint8_t> vecBinaryScalarRegTypeMap{
        {"vadds", 0b0},
        {"vmuls", 0b0},
    };

    const std::map<std::string, uint8_t> vecBinaryScalarOp1Map{
        {"vadds", 0b1011},
        {"vmuls", 0b1011},
    };

    const std::map<std::string, uint8_t> vecBinaryScalarOp0Map{
        {"vadds", 0b100},
        {"vmuls", 0b100},
    };

    const std::map<std::string, uint8_t> vecBinaryReserved0Map{
        {"vadd", 0b0},
        {"vsub", 0b1},
        {"vmul", 0b0},
        {"vdiv", 0b0},
        {"vmax", 0b0},
        {"vmin", 0b1},
        {"vand", 0b1},
        {"vor", 0b0},
    };

    const std::map<std::string, uint8_t> vecBinaryRegTypeMap{
        {"vadd", 0b0},
        {"vsub", 0b0},
        {"vmul", 0b0},
        {"vdiv", 0b0},
        {"vmax", 0b0},
        {"vmin", 0b0},
        {"vand", 0b0},
        {"vor", 0b0},
    };

    const std::map<std::string, uint8_t> vecBinaryOp1Map{
        {"vadd", 0b0010},
        {"vsub", 0b0010},
        {"vmul", 0b0100},
        {"vdiv", 0b0101},
        {"vmax", 0b0011},
        {"vmin", 0b0011},
        {"vand", 0b1101},
        {"vor", 0b1101},
    };

    const std::map<std::string, uint8_t> vecBinaryOp0Map{
        {"vadd", 0b100},
        {"vsub", 0b100},
        {"vmul", 0b100},
        {"vdiv", 0b100},
        {"vmax", 0b100},
        {"vmin", 0b100},
        {"vand", 0b100},
        {"vor", 0b100},
    };

    const std::map<std::string, uint8_t> convTypeMap{
        {"f322f16", 0b110000},
        {"f162f32", 0b110001},
        {"f162s8", 0b110010},
        {"f162u8", 0b110011},
        {"deq", 0b110100},
        {"f162s32f", 0b110101},
        {"f162s32c", 0b110110},
        {"f162s32r", 0b110111},
        {"u82f16", 0b111000},
        {"s82f16", 0b111001},
        {"f162s32a", 0b111010},
        {"f162s32z", 0b111011},
        {"f162s8a", 0b111100},
        {"f162s8f", 0b111101},
        {"f162s8c", 0b111110},
        {"f162s8z", 0b111111},
        {"f322s32a", 0b100000},
        {"f322s32f", 0b100001},
        {"f322s32c", 0b100010},
        {"f322s32z", 0b100011},
        {"f322s32r", 0b100100},
        {"f162u8a", 0b100101},
        {"f162u8f", 0b100110},
        {"f162u8c", 0b100111},
        {"f162u8z", 0b101000},
        {"s322f32", 0b101001},
        {"f322f16o", 0b101010},
        {"f322s16r", 0b101111},
        {"f322s16z", 0b010000},
        {"s162f32", 0b010001},
        {"s162f16", 0b101110},
        {"f162s16r", 0b101101},
        {"f162s4", 0b101011},
        {"deqs162b8", 0b101100},
        {"vdeqs162b8", 0b010010},
        {"f322f32r", 0b010011},
        {"f322f32a", 0b010100},
        {"f322f32f", 0b010101},
        {"f322f32c", 0b010110},
        {"s642s32", 0b010111},
        {"s642f32", 0b011000},
        {"bf162f32", 0b011001},
        {"bf162s32r", 0b011010},
        {"bf162s32a", 0b011011},
        {"bf162s32f", 0b011100},
        {"bf162s32c", 0b011101},
        {"bf162s32z", 0b011110},
    };

    const std::map<std::string, std::vector<int>> atomicMap{
        {"none", {0, 0}},
        {"f32", {1, 0}},
        {"f16", {0, 1}},
    };

    const std::map<AscendC::AtomicType, std::vector<int>> atomicOpTypeMap{
        {SUM, {0, 0}},
        {MAX, {1, 0}},
        {MIN, {0, 1}},
    };

private:
    GlobalParams() = default;
    ~GlobalParams() = default;
};

const uint32_t PDDING_SIZE_LEFT_INDEX = 0;
const uint32_t PDDING_SIZE_RIGHT_INDEX = 1;
const uint32_t PDDING_SIZE_TOP_INDEX = 2;
const uint32_t PDDING_SIZE_BOTTOM_INDEX = 3;

const uint32_t MRG4_SORT_REGION_PROPOSALS_QUE1 = 0;
const uint32_t MRG4_SORT_REGION_PROPOSALS_QUE2 = 1;
const uint32_t MRG4_SORT_REGION_PROPOSALS_QUE3 = 2;
const uint32_t MRG4_SORT_REGION_PROPOSALS_QUE4 = 3;

const uint32_t CONVERT_OFFSET_NUM_THREE = 3;
const uint32_t CONVERT_OFFSET_NUM_TWO = 2;

struct VecUnaryEncoding {
    union {
        uint32_t instrValue;
        struct {
            uint32_t reserved0 : 1;
            uint32_t regType : 1; // 0b0 Xd/Xn/Xm, 0b1 VAd/Vad/Vad
            uint32_t xt : 5;
            uint32_t reserved1 : 5;
            uint32_t xn : 5;
            uint32_t xd : 5;
            uint32_t datatype : 3;
            uint32_t op1 : 4;
            uint32_t op0 : 3;
        };
    };

    union {
        uint64_t xtValue;
        struct {
            uint16_t xdBlockStride : 16;  // Xt[15:0]
            uint16_t xnBlockStride : 16;  // Xt[31:16]
            uint8_t xdRepeatStride : 8;   // Xt[39:32]
            uint8_t xnRepeatStride : 8;   // Xt[47:40]
            uint8_t xtReserved1 : 6;      // Xt[53:48]
            uint8_t repeatStrideMode : 1; // Xt[54]
            uint8_t strideSizeMode : 1;   // Xt[55]
            uint8_t repeatTimes : 8;      // Xt[63:56]
        };
    };

    VecUnaryEncoding(std::string intriName, std::string dataType, uint8_t repeat, uint16_t dstBlockStride,
        uint16_t srcBlockStride, uint8_t dstRepeatStride, uint8_t srcRepeatStride, bool repeatStrideModeParam = 0,
        bool strideSizeModeParam = 0)
        : reserved0(0b0),
          regType(0b0),
          xt(0b00001),
          xn(0b00011),
          xd(0b00100),
          op1(0b0001),
          op0(0b100),
          xdBlockStride(dstBlockStride),
          xnBlockStride(srcBlockStride),
          xdRepeatStride(dstRepeatStride),
          xnRepeatStride(srcRepeatStride),
          xtReserved1(0),
          repeatStrideMode(repeatStrideModeParam),
          strideSizeMode(strideSizeModeParam),
          repeatTimes(repeat)
    {
        reserved1 = GlobalParams::Instance().vecUnaryReserved1Map.at(intriName);
        datatype = GlobalParams::Instance().dataTypeMapUnary.at(dataType);
    }
};

struct VecBinaryScalarEncoding {
    union {
        uint32_t instrValue;
        struct {
            uint32_t reserved0 : 1;
            uint32_t regType : 1; // 0b0 Xd/Xn/Xm, 0b1 VAd/Vad/Vad
            uint32_t xt : 5;
            uint32_t xm : 5;
            uint32_t xn : 5;
            uint32_t xd : 5;
            uint32_t dtype : 3;
            uint32_t op1 : 4;
            uint32_t op0 : 3;
        };
    };

    union {
        uint64_t xtValue;
        struct {
            uint16_t xdBlockStride : 16;  // Xt[15:0]
            uint16_t xnBlockStride : 16;  // Xt[31:16]
            uint8_t xdRepeatStride : 8;   // Xt[39:32]
            uint8_t xnRepeatStride : 8;   // Xt[47:40]
            uint8_t xtReserved1 : 6;      // Xt[53:48]
            uint8_t repeatStrideMode : 1; // Xt[54]
            uint8_t strideSizeMode : 1;   // Xt[55]
            uint8_t repeatTimes : 8;      // Xt[63:56]
        };
    };

    VecBinaryScalarEncoding(std::string intriName, std::string dataType, uint8_t repeat, uint16_t dstBlockStride,
        uint16_t srcBlockStride, uint8_t dstRepeatStride, uint8_t srcRepeatStride, bool repeatStrideModeParam = 0,
        bool strideSizeModeParam = 0, bool round = 0)
        : xt(0b00001),
          xm(0b00010),
          xn(0b00011),
          xd(0b00100),
          xdBlockStride(dstBlockStride),
          xnBlockStride(srcBlockStride),
          xdRepeatStride(dstRepeatStride),
          xnRepeatStride(srcRepeatStride),
          xtReserved1(0),
          repeatStrideMode(repeatStrideModeParam),
          strideSizeMode(strideSizeModeParam),
          repeatTimes(repeat)
    {
        (void)round;
        reserved0 = GlobalParams::Instance().vecBinaryScalarReserved0Map.at(intriName);
        regType = GlobalParams::Instance().vecBinaryScalarRegTypeMap.at(intriName);
        op1 = GlobalParams::Instance().vecBinaryScalarOp1Map.at(intriName);
        op0 = GlobalParams::Instance().vecBinaryScalarOp0Map.at(intriName);
        dtype = GlobalParams::Instance().dataTypeMap1.at(dataType);
    }
};

struct VecBinaryEncoding {
    union {
        uint32_t instrValue;
        struct {
            uint32_t reserved0 : 1;
            uint32_t regType : 1; // 0b0 Xd/Xn/Xm, 0b1 VAd/Vad/Vad
            uint32_t xt : 5;
            uint32_t xm : 5;
            uint32_t xn : 5;
            uint32_t xd : 5;
            uint32_t dtype : 3;
            uint32_t op1 : 4;
            uint32_t op0 : 3;
        };
    };

    union {
        uint64_t xtValue;
        struct {
            uint8_t xdBlockStride : 8;  // Xt[7:0]
            uint8_t xnBlockStride : 8;  // Xt[15:8]
            uint8_t xmBlockStride : 8;  // Xt[23:16]
            uint8_t xdRepeatStride : 8; // Xt[31:24]
            uint8_t xnRepeatStride : 8; // Xt[39:32]
            uint8_t xmRepeatStride : 8; // Xt[47:40]
            uint8_t xtReserved1 : 6;    // Xt[53:48]
            uint8_t xtReserved2 : 2;    // Xt[55:54]
            uint8_t repeatTimes : 8;    // Xt[63:56]
        };
    };
    VecBinaryEncoding(std::string intriName, std::string dataType, uint8_t repeat, uint8_t dstBlockStride,
        uint8_t src0BlockStride, uint8_t src1BlockStride, uint8_t dstRepeatStride, uint8_t src0RepeatStride,
        uint8_t src1RepeatStride)
        : xt(0b00001),
          xm(0b00010),
          xn(0b00011),
          xd(0b00100),
          xdBlockStride(dstBlockStride),
          xnBlockStride(src0BlockStride),
          xmBlockStride(src1BlockStride),
          xdRepeatStride(dstRepeatStride),
          xnRepeatStride(src0RepeatStride),
          xmRepeatStride(src1RepeatStride),
          xtReserved1(0),
          xtReserved2(0),
          repeatTimes(repeat)
    {
        reserved0 = GlobalParams::Instance().vecBinaryReserved0Map.at(intriName);
        regType = GlobalParams::Instance().vecBinaryRegTypeMap.at(intriName);
        op1 = GlobalParams::Instance().vecBinaryOp1Map.at(intriName);
        op0 = GlobalParams::Instance().vecBinaryOp0Map.at(intriName);
        dtype = GlobalParams::Instance().dataTypeMap1.at(dataType);
    }
};

struct AxpyEncoding {
    union {
        uint32_t instrValue;
        struct {
            uint32_t halfBlock : 1;
            uint32_t regType : 1; // 0b0 Xd/Xn/Xm, 0b1 VAd/Vad/Vad
            uint32_t xt : 5;
            uint32_t xm : 5;
            uint32_t xn : 5;
            uint32_t xd : 5;
            uint32_t dType : 3;
            uint32_t op1 : 4;
            uint32_t op0 : 3;
        };
    };

    union {
        uint64_t xtValue;
        struct {
            uint16_t xdBlockStride : 16; // Xt[15:0]
            uint16_t xnBlockStride : 16; // Xt[31:16]
            uint8_t xdRepeatStride : 8;  // Xt[39:32]
            uint8_t xnRepeatStride : 8;  // Xt[47:40]
            uint8_t xtReserved1 : 6;     // Xt[53:48]
            uint8_t xtReserved2 : 2;     // Xt[55:54]
            uint8_t repeatTimes : 8;     // Xt[63:56]
        };
    };

    AxpyEncoding(const std::string& dataType, uint8_t repeat, uint16_t dstBlockStride, uint16_t srcBlockStride,
        uint8_t dstRepeatStride, uint8_t srcRepeatStride)
        : regType(0),
          xt(0b00001),
          xm(0b00010),
          xn(0b00011),
          xd(0b00100),
          xdBlockStride(dstBlockStride),
          xnBlockStride(srcBlockStride),
          xdRepeatStride(dstRepeatStride),
          xnRepeatStride(srcRepeatStride),
          xtReserved1(0),
          xtReserved2(0),
          repeatTimes(repeat)
    {
        halfBlock = 0;
        op1 = 0b1010;
        op0 = 0b100;
        dType = GlobalParams::Instance().dataTypeMap.at(dataType);
    }
};

struct DuplicateEncoding {
    union {
        uint32_t instrValue;
        struct {
            uint32_t reserved2 : 2; // 0b00
            uint32_t xt : 5;
            uint32_t reserved1 : 5;
            uint32_t xn : 5;
            uint32_t xd : 5;
            uint32_t dataType : 3;
            uint32_t op1 : 4;
            uint32_t op0 : 3;
        };
    };

    union {
        uint64_t xtValue;
        struct {
            uint16_t xdBlockStride : 16; // Xt[15:0]
            uint16_t xnBlockStride : 16; // Xt[31:16]
            uint8_t xdRepeatStride : 8;  // Xt[39:32]
            uint8_t xnRepeatStride : 8;  // Xt[47:40]
            uint8_t xtReserved1 : 6;     // Xt[53:48]
            uint8_t xtReserved2 : 2;     // Xt[55:54]
            uint8_t repeatTimes : 8;     // Xt[63:56]
        };
    };

    DuplicateEncoding(const std::string& dataTypeDup, uint8_t repeat, uint16_t dstBlockStride, uint8_t dstRepeatStride)
        : reserved2(0b00),
          xt(0b00001),
          reserved1(0b00000),
          xn(0b00010),
          xd(0b00011),
          op1(0b0001),
          op0(0b100),
          xdBlockStride(dstBlockStride),
          xnBlockStride(0),
          xdRepeatStride(dstRepeatStride),
          xnRepeatStride(0),
          xtReserved1(0),
          xtReserved2(0),
          repeatTimes(repeat)
    {
        dataType = GlobalParams::Instance().dataTypeMap.at(dataTypeDup);
    }
};

struct VconvEncoding {
    union {
        uint32_t instrValue;
        struct {
            uint32_t halfBlock : 1;
            uint32_t regType : 1; // 0b0 Xd/Xn/Xm, 0b1 VAd/Vad/Vad
            uint32_t xt : 5;
            uint32_t convType0 : 3;
            uint32_t reserved : 2;
            uint32_t xn : 5;
            uint32_t xd : 5;
            uint32_t convType1 : 3;
            uint32_t op1 : 4;
            uint32_t op0 : 3;
        };
    };

    union {
        uint64_t xtValue;
        struct {
            uint16_t xdBlockStride : 16;  // Xt[15:0]
            uint16_t xnBlockStride : 16;  // Xt[31:16]
            uint8_t xdRepeatStride : 8;   // Xt[39:32]
            uint8_t xnRepeatStride : 8;   // Xt[47:40]
            uint8_t reserved1 : 6;        // Xt[53:48]
            uint8_t repeatStrideMode : 1; // Xt[54]
            uint8_t strideSizeMode : 1;   // Xt[55]
            uint8_t repeatTimes : 8;      // Xt[63:56]
        };
    };

    VconvEncoding(std::string convTypeStr, uint8_t repeat, uint16_t dstBlockStride, uint16_t srcBlockStride,
        uint8_t dstRepeatStride, uint8_t srcRepeatStride, uint8_t repeatStrideModeParam, uint8_t strideSizeModeParam,
        uint8_t halfBlockParam)
        : halfBlock(halfBlockParam),
          regType(0),
          xt(0b00001),
          reserved(0b11),
          xn(0b00010),
          xd(0b00011),
          op1(0b0001),
          op0(0b100),
          xdBlockStride(dstBlockStride),
          xnBlockStride(srcBlockStride),
          xdRepeatStride(dstRepeatStride),
          xnRepeatStride(srcRepeatStride),
          reserved1(0),
          repeatStrideMode(repeatStrideModeParam),
          strideSizeMode(strideSizeModeParam),
          repeatTimes(repeat)
    {
        uint8_t convTypeBits = GlobalParams::Instance().convTypeMap.at(convTypeStr);
        convType0 = convTypeBits >> CONVERT_OFFSET_NUM_THREE;
        convType1 = convTypeBits;
    }
};

struct LoadSrcToDst2DEncoding {
    union {
        uint32_t instrValue;
        struct {
            uint32_t dstID : 2;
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
            uint64_t xmReserved : 20;
        };
    };

    LoadSrcToDst2DEncoding(uint32_t dstIDParam, uint32_t dataTypeParam, uint32_t srcIDParam, uint32_t addrCalModeParam,
        const LoadData2DParams& intriParams)
        : dstID(dstIDParam),
          transpose(intriParams.ifTranspose),
          dataType(dataTypeParam),
          srcID(srcIDParam),
          addrCalMode(addrCalModeParam),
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
          xmReserved(0)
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

    LoadL1ToDst3Dv1Encoding(uint32_t dst0Param, uint32_t dst1Param, uint32_t dataTypeParam, const LoadData3DParamsV1<T>& intriParams)
        : dst0(dst0Param),
          dst1(dst1Param),
          cSize(intriParams.cSize),
          xt(0b00100),
          xm(0b00001),
          xn(0b00010),
          xd(0b00011),
          dataType(dataTypeParam),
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
            uint64_t filterSizeW : 8;
            uint64_t filterSizeH : 8;
            uint64_t dilationSizeW : 8;
            uint64_t dilationSizeH : 8;
            uint64_t smallK : 1;
            uint64_t xtReserved : 3;
            uint64_t channelSize : 16;
        };
    };

    LoadL1ToDst3Dv2Encoding(uint32_t dst0Param, uint32_t dst1Param, uint32_t dataType0Param, uint32_t dataType1Param,
        const LoadData3DParamsV2<T>& intriParams)
        : dst0(dst0Param),
          dst1(dst1Param),
          dataType0(dataType0Param),
          dataType1(dataType1Param),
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
          filterSizeW(intriParams.filterW),
          filterSizeH(intriParams.filterH),
          dilationSizeW(intriParams.dilationFilterW),
          dilationSizeH(intriParams.dilationFilterH),
          smallK(intriParams.enSmallK),
          xtReserved(0),
          channelSize(intriParams.channelSize)
    {}
};

struct MmadMmadEncoding {
    union {
        uint32_t instrValue;
        struct {
            uint32_t reserved : 2;
            uint32_t xt : 5;
            uint32_t xm : 5;
            uint32_t xn : 5;
            uint32_t xd : 5;
            uint32_t dataType : 3;
            uint32_t reserved0 : 1;
            uint32_t reserved1 : 2;
            uint32_t op1 : 1;
            uint32_t op0 : 3;
        };
    };

    union {
        uint64_t xtValue;
        struct {
            uint64_t m : 12;
            uint64_t k : 12;
            uint64_t n : 12;
            uint64_t featOffset : 8;
            uint64_t smaskOffset : 7;
            uint64_t xtReserved0 : 4;
            uint64_t unitFlag : 2;
            uint64_t hardwareSetControl : 1;
            uint64_t ctrlMatrixA : 1;
            uint64_t ctrlMatrixB : 1;
            uint64_t isWeightOffset : 1;
            uint64_t isSparsity : 1;
            uint64_t xtReserved1 : 1;
            uint64_t initValControlC : 1;
        };
    };

    MmadMmadEncoding(uint32_t dstType, uint16_t inputM, uint16_t inputK, uint16_t inputN, bool cmatrixInitVal)
        : reserved(0),
          xt(0b00100),
          xm(0b00001),
          xn(0b00010),
          xd(0b00011),
          dataType(dstType),
          reserved0(0),
          reserved1(0),
          op1(1),
          op0(0b111),

          m(inputM),
          k(inputK),
          n(inputN),
          featOffset(0),
          smaskOffset(0),
          xtReserved0(0),
          unitFlag(0),
          hardwareSetControl(0),
          ctrlMatrixA(0),
          ctrlMatrixB(0),
          isWeightOffset(0),
          isSparsity(0),
          xtReserved1(0),
          initValControlC(cmatrixInitVal)
    {}
};

struct CreateCxMatrixEncoding {
    union {
        uint32_t instrValue;
        struct {
            uint32_t dstID : 2;
            uint32_t reserved : 5;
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
            uint64_t repeatTimes : 8;
            uint64_t xmReserved : 56;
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
          xmReserved(0)
    {
        (void)typeSize;
        repeatTimes = repeat & 0xFF;
    }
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
        uint64_t sourceGapSizeParam, uint64_t destinationGapSizeParam)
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
          sourceGapSize(sourceGapSizeParam),
          destinationGapSize(destinationGapSizeParam),
          xmReserved(0)
    {}
};

struct MrgSort4Encoding {
    union {
        uint32_t instrValue;
        struct {
            uint32_t reserved1 : 1; // NA
            uint32_t dstID : 1;     // 0b0
            uint32_t xt : 5;
            uint32_t reserved2 : 5; // 0b10011
            uint32_t xn : 5;
            uint32_t xd : 5;
            uint32_t dataType : 3;
            uint32_t op1 : 4; // 0b0001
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
        uint64_t xtValue;
        struct {
            uint64_t repeatTime : 8;
            uint64_t list1Len : 12;
            uint64_t list2Len : 12;
            uint64_t list3Len : 12;
            uint64_t list4Len : 12;
            uint64_t reserved : 3;
            uint64_t ifExhaustedSuspension : 1;
            uint64_t validBit : 4; // 4'b1111, 4'b0111, 4'b0011, 4'b0001
        };
    };

    MrgSort4Encoding(uint64_t dataTypeParam, uint64_t proposalSize, const std::vector<uint64_t>& srcs,
        const MrgSort4Info& params)
        : reserved1(0),
          dstID(0),
          reserved2(0b10011),
          dataType(dataTypeParam),
          op1(0b0001),
          op2(0b100),
          xt(0b00001),
          xn(0b00000),
          xd(0b00110),

          repeatTime(params.repeatTimes),
          list1Len(params.elementLengths[MRG4_SORT_REGION_PROPOSALS_QUE1]),
          list2Len(params.elementLengths[MRG4_SORT_REGION_PROPOSALS_QUE2]),
          list3Len(params.elementLengths[MRG4_SORT_REGION_PROPOSALS_QUE3]),
          list4Len(params.elementLengths[MRG4_SORT_REGION_PROPOSALS_QUE4]),
          ifExhaustedSuspension(params.ifExhaustedSuspension),
          validBit(params.validBit),

          list1(srcs[MRG4_SORT_REGION_PROPOSALS_QUE1] / proposalSize),
          list2(srcs[MRG4_SORT_REGION_PROPOSALS_QUE2] / proposalSize),
          list3(srcs[MRG4_SORT_REGION_PROPOSALS_QUE3] / proposalSize),
          list4(srcs[MRG4_SORT_REGION_PROPOSALS_QUE4] / proposalSize)
    {}
};

struct ProposalEncoding {
    union {
        uint32_t instrValue;
        struct {
            uint32_t reserved1 : 1; // NA
            uint32_t regType : 1;   // 0b0 Xd/Xn/Xm 0b1 VAd/Vad/Vad
            uint32_t xt : 5;
            uint32_t reserved2 : 5;
            uint32_t xn : 5;
            uint32_t xd : 5;
            uint32_t dataType : 3;
            uint32_t op1 : 4; // 0b0001
            uint32_t op2 : 3; // 0b100
        };
    };

    union {
        uint64_t xtValue;
        struct {
            uint64_t reserved3 : 16;
            uint64_t mode : 3; // Xt[18:16]:mode number
            uint64_t reserved4 : 37;
            uint64_t repeatTime : 8; // Xt[63:56]: repeat_times
        };
    };

    ProposalEncoding(uint32_t xmInstr, uint64_t dataTypeParam, uint64_t repeat, uint64_t modeNumber)
        : dataType(dataTypeParam),
          reserved1(0),
          regType(0),
          reserved2(xmInstr),
          op1(0b0001),
          op2(0b100),
          xt(0b00001),
          xn(0b00000),
          xd(0b00110),
          mode(modeNumber),
          repeatTime(repeat)
    {}
};

struct DataCopyCubeEncoding {
    union {
        uint32_t instrValue;
        struct {
            uint32_t srcID2 : 1;
            uint32_t pad0DstID3 : 1;
            uint32_t pad12 : 2;
            uint32_t convRelu : 3;
            uint32_t xm : 5;
            uint32_t xn : 5;
            uint32_t xd : 5;
            uint32_t dstID : 3;
            uint32_t srcID01 : 2;
            uint32_t srcID3 : 1;
            uint32_t op1 : 1;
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
    DataCopyCubeEncoding(uint8_t srcIDBits, uint8_t dstIDBits, uint8_t padMode, uint8_t crMode, int32_t sidStoreMode,
        int32_t nburstParam, int32_t burstParam, int32_t srcStrideParam, int32_t dstStrideParam, bool isOut2L1 = false)
        : srcID2(srcIDBits >> CONVERT_OFFSET_NUM_TWO),
          pad12(padMode >> 1),
          convRelu(crMode),
          xm(0b00001),
          xn(0b00010),
          xd(0b00011),
          dstID(dstIDBits),
          srcID01(srcIDBits),
          srcID3(srcIDBits >> CONVERT_OFFSET_NUM_THREE),
          op1(1),
          op0(0b011),

          sid(sidStoreMode),
          nburst(nburstParam),
          burst(burstParam),
          srcStride(srcStrideParam),
          dststride(dstStrideParam)
    {
        if (isOut2L1) {
            pad0DstID3 = padMode;
        } else {
            pad0DstID3 = dstIDBits >> CONVERT_OFFSET_NUM_THREE;
        }
    }
};

struct ReduceEncoding {
    union {
        uint32_t instrValue;
        struct {
            uint32_t reserved1 : 2;
            uint32_t xt : 5;
            uint32_t reserved0 : 5;
            uint32_t xn : 5;
            uint32_t xd : 5;
            uint32_t dataType : 3;
            uint32_t op1 : 4;
            uint32_t op0 : 3;
        };
    };

    union {
        uint64_t xtValue;

        struct {
            uint64_t xdDstRepeatStride : 16;
            uint64_t xnSrcBlockStride : 16;
            uint64_t xnSrcRepeatStride : 16;
            uint64_t reserved : 8;
            uint64_t repeatTimes : 8;
        };
    };
    ReduceEncoding(uint32_t xmInstr, uint32_t dataTypeParam, uint64_t srcBlkStride, uint64_t dstRepStride,
        uint64_t srcRepStride, uint64_t repeat)
        : reserved1(0),
          xt(0b00001),
          reserved0(xmInstr),
          xn(0b00010),
          xd(0b00011),
          dataType(dataTypeParam),
          op1(0b0001),
          op0(0b100),

          xnSrcBlockStride(srcBlkStride),
          xdDstRepeatStride(dstRepStride),
          xnSrcRepeatStride(srcRepStride),
          reserved(0),
          repeatTimes(repeat)
    {}
};

// for vcmax ,vcmin
struct WholeReduceEncoding {
    union {
        uint32_t instrValue;
        struct {
            uint32_t reserved0 : 1;
            uint32_t order : 1;
            uint32_t xt : 5;
            uint32_t reserved1 : 5;
            uint32_t xn : 5;
            uint32_t xd : 5;
            uint32_t dataType : 3;
            uint32_t op1 : 4;
            uint32_t op0 : 3;
        };
    };

    union {
        uint64_t xtValue;
        struct {
            uint64_t xdDstRepeatStride : 16; // Xt[15:0]
            uint64_t xnSrcBlockStride : 16;  // Xt[31:16]
            uint64_t xnSrcRepeatStride : 16; // Xt[47:32] is the repeat stride size for source Xn
            uint64_t reserved : 6;           // Xt[53:48]
            uint64_t repeatStrideMode : 1;   // Xt[54]
            uint64_t strideSizeMode : 1;     // Xt[55]
            uint64_t repeatTimes : 8;        // Xt[63:56]
        };
    };
    WholeReduceEncoding(uint32_t xmInstr, uint32_t dataTypeParam, uint64_t srcBlkStride, uint64_t dstRepStride,
        uint64_t srcRepStride, uint64_t repeat, Order_t orderParam)
        : reserved0(0),
          order(orderParam),
          xt(0b00001),
          reserved1(xmInstr),
          xn(0b00010),
          xd(0b00011),
          dataType(dataTypeParam),
          op1(0b0001),
          op0(0b100),

          xdDstRepeatStride(dstRepStride),
          xnSrcBlockStride(srcBlkStride),
          xnSrcRepeatStride(srcRepStride),
          reserved(0),
          repeatStrideMode(0),
          strideSizeMode(0),
          repeatTimes(repeat)
    {}
};

struct VcmpvEncoding {
    union {
        uint32_t instrValue;
        struct {
            uint32_t reserved0 : 1;
            uint32_t dataType : 1;
            uint32_t xt : 5;
            uint32_t xm : 5;
            uint32_t xn : 5;
            uint32_t xd : 5;
            uint32_t conditionOp : 3;
            uint32_t op1 : 4;
            uint32_t op0 : 3;
        };
    };

    union {
        uint64_t xtValue;
        struct {
            uint8_t xdBlockStride : 8;  // Xt[7:0]
            uint8_t xnBlockStride : 8;  // Xt[15:8]
            uint8_t xmBlockStride : 8;  // Xt[23:16]
            uint8_t xdRepeatStride : 8; // Xt[31:24]
            uint8_t xnRepeatStride : 8; // Xt[39:32]
            uint8_t xmRepeatStride : 8; // Xt[47:40]
            uint8_t xtReserved : 8;     // Xt[55:48]
            uint8_t repeatTimes : 8;    // Xt[63:56]
        };
    };

    VcmpvEncoding(uint32_t dataTypeParam, uint32_t conditionOpParam, uint8_t repeat, uint8_t dstBlockStride,
        uint8_t src0BlockStride, uint8_t src1BlockStride, uint8_t dstRepeatStride, uint8_t src0RepeatStride,
        uint8_t src1RepeatStride)
        : reserved0(0b1),
          dataType(dataTypeParam),
          xt(0b00100),
          xm(0b00001),
          xn(0b00010),
          xd(0b00011),
          conditionOp(conditionOpParam),
          op1(0b1100),
          op0(0b100),
          xdBlockStride(dstBlockStride),
          xnBlockStride(src0BlockStride),
          xmBlockStride(src1BlockStride),
          xdRepeatStride(dstRepeatStride),
          xnRepeatStride(src0RepeatStride),
          xmRepeatStride(src1RepeatStride),
          xtReserved(0),
          repeatTimes(repeat)
    {}
};

struct VselEncoding {
    union {
        uint32_t instrValue;
        struct {
            uint32_t reserved0 : 1;
            uint32_t regType : 1;
            uint32_t xt : 5;
            uint32_t xm : 5;
            uint32_t xn : 5;
            uint32_t xd : 5;
            uint32_t dataType : 3;
            uint32_t op1 : 4;
            uint32_t op0 : 3;
        };
    };

    union {
        uint64_t xtValue;
        struct {
            uint8_t xdBlockStride : 8;    // Xt[7:0]
            uint8_t xnBlockStride : 8;    // Xt[15:8]
            uint8_t xmBlockStride : 8;    // Xt[23:16]
            uint8_t xdRepeatStride : 8;   // Xt[31:24]
            uint8_t xnRepeatStride : 8;   // Xt[39:32]
            uint8_t xmRepeatStride : 8;   // Xt[47:40]
            uint8_t selectMode : 2;       // Xt[49:48]
            uint8_t xtReserved : 4;       // Xt[53:50]
            uint8_t repeatStrideMode : 1; // Xt[54]
            uint8_t strideSizeMode : 1;   // Xt[55]
            uint8_t repeatTimes : 8;      // Xt[63:56]
        };
    };

    VselEncoding(uint8_t selectModeParam, uint32_t dataTypeParam, uint8_t repeat, uint8_t dstBlockStride, uint8_t src0BlockStride,
        uint8_t src1BlockStride, uint8_t dstRepeatStride, uint8_t src0RepeatStride, uint8_t src1RepeatStride,
        uint8_t repeatStrideModeParam, uint8_t strideSizeModeParam)
        : reserved0(0b0),
          regType(0b0),
          xt(0b00100),
          xm(0b00001),
          xn(0b00010),
          xd(0b00011),
          dataType(dataTypeParam),
          op1(0b1110),
          op0(0b100),
          xdBlockStride(dstBlockStride),
          xnBlockStride(src0BlockStride),
          xmBlockStride(src1BlockStride),
          xdRepeatStride(dstRepeatStride),
          xnRepeatStride(src0RepeatStride),
          xmRepeatStride(src1RepeatStride),
          selectMode(selectModeParam),
          xtReserved(0),
          repeatStrideMode(repeatStrideModeParam),
          strideSizeMode(strideSizeModeParam),
          repeatTimes(repeat)
    {}
};

struct MoveVAEncoding {
    union {
        uint32_t instrValue;
        struct {
            uint32_t reserved0 : 3;
            uint32_t elementID : 4;
            uint32_t xm : 5;
            uint32_t xn : 5;
            uint32_t va : 5;
            uint32_t reserved1 : 3;
            uint32_t op1 : 4;
            uint32_t op0 : 3;
        };
    };

    MoveVAEncoding(uint32_t vaIndex, uint32_t elementIndex)
        : reserved0(0b000),
          elementID(elementIndex),
          xm(0b00100),
          xn(0b00001),
          va(vaIndex),
          reserved1(0b000),
          op1(0b0000),
          op0(0b100)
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
        uint32_t vaNParam, uint32_t vaDParam, uint32_t dataTypeIn)
        : dstH(dstHIn),
          srcH(srcHIn),
          xt(0b00100),
          reserved0(0b01101),
          vaN(vaNParam),
          vaD(vaDParam),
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
#endif // ASCENDC_ENCODING_DAV_C100_H
