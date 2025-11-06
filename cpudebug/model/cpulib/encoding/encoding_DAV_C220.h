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
 * \file encoding_DAV_C220.h
 * \brief
 */
#ifndef ASCENDC_ENCODING_DAV_C220_H
#define ASCENDC_ENCODING_DAV_C220_H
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
        {"OUT", 0b0010},
        {"L0C32", 0b0011},
        {"L1", 0b0100},
        {"BT", 0b0101},
        {"FB", 0b0110},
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

    const std::map<std::string, uint8_t> vshlTypeMap{
        {"uint16_t", 0b10},
        {"uint32_t", 0b11},
        {"int16_t", 0b10},
        {"int32_t", 0b11},
    };

    const std::map<std::string, uint8_t> vshrTypeMap{
        {"uint16_t", 0b00},
        {"int16_t", 0b01},
        {"uint32_t", 0b10},
        {"int32_t", 0b11},
    };

    const std::map<std::string, uint8_t> axpyDataTypeMap{
        {"s32", 0b00},
        {"f16", 0b01},
        {"fmix", 0b10},
        {"f32", 0b11},
    };

    const std::map<std::string, uint8_t> mulconvDataTypeMap{
        {"int8_t", 0b01},
        {"uint8_t", 0b10},
    };

    const std::map<std::string, uint8_t> dataTypeMap{
        {"b8", 0b000},
        {"b16", 0b001},
        {"bf16", 0b001},
        {"b32", 0b010},
        {"s8", 0b011},
        {"s32", 0b100},
        {"f16", 0b101},
        {"fmix", 0b110},
        {"f32", 0b111},
    };

    const std::map<std::string, uint8_t> vecBinaryScalarReserved0Map{
        {"vadds", 0b0},
        {"vmuls", 0b1},
        {"vmaxs", 0b0},
        {"vmins", 0b1},
        {"vshr", 0b0},
        {"vshl", 0b1},
        {"vlrelu", 0b0},
    };

    const std::map<std::string, uint8_t> vecBinaryScalarReserved1Map{
        {"vadds", 0b1},
        {"vmuls", 0b1},
        {"vmaxs", 0b0},
        {"vmins", 0b0},
        {"vshr", 0b1},
        {"vshl", 0b0},
        {"vlrelu", 0b0},
    };

    const std::map<std::string, uint8_t> vecBinaryScalarRegTypeMap{
        {"vadds", 0b0},
        {"vmuls", 0b0},
        {"vmaxs", 0b0},
        {"vmins", 0b0},
        {"vshr", 0b0},
        {"vshl", 0b1},
        {"vlrelu", 0b0},
    };

    const std::map<std::string, uint8_t> vecBinaryScalarOp1Map{
        {"vadds", 0b1011},
        {"vmuls", 0b1011},
        {"vmaxs", 0b1011},
        {"vmins", 0b1011},
        {"vshr", 0b1101},
        {"vshl", 0b1110},
        {"vlrelu", 0b1001},
    };

    const std::map<std::string, uint8_t> vecBinaryScalarOp0Map{
        {"vadds", 0b100},
        {"vmuls", 0b100},
        {"vmaxs", 0b100},
        {"vmins", 0b100},
        {"vshr", 0b100},
        {"vshl", 0b100},
        {"vlrelu", 0b100},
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
        {"vaddrelu", 0b0},
        {"vmadd", 0b0},
        {"vsubrelu", 0b1},
    };

    const std::map<std::string, uint8_t> vecBinaryReserved1Map{
        {"vadd", 0b1},
        {"vsub", 0b1},
        {"vmul", 0b1},
        {"vdiv", 0b1},
        {"vmax", 0b1},
        {"vmin", 0b1},
        {"vand", 0b0},
        {"vor", 0b0},
        {"vaddrelu", 0b0},
        {"vmadd", 0b1},
        {"vsubrelu", 0b0},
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
        {"vaddrelu", 0b0},
        {"vmadd", 0b0},
        {"vsubrelu", 0b0},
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
        {"vaddrelu", 0b1010},
        {"vmadd", 0b1001},
        {"vsubrelu", 0b1010},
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
        {"vaddrelu", 0b100},
        {"vmadd", 0b100},
        {"vsubrelu", 0b100},
    };

    const std::map<std::string, uint8_t> vecBinaryCastRegTypeMap{
        {"vaddreluconv", 0b0},
        {"vsubreluconv", 0b1},
    };

    const std::map<std::string, uint8_t> vecBinaryCastDtypeMap{
        {"s162s8", 0b00},
        {"f162s8", 0b01},
        {"f322f16", 0b10},
        {"vdeqs162b8", 0b11},
    };

    const std::map<char, uint8_t> vconvRndMap{
        {'r', 0b000},
        {'a', 0b001},
        {'f', 0b010},
        {'c', 0b011},
        {'z', 0b100},
        {'o', 0b101},
    };

    const std::map<std::string, uint8_t> vconvSrcMap{
        {"f32", 0b000},
        {"f16", 0b001},
        {"bf16", 0b010},
        {"s64", 0b011},
        {"s32", 0b100},
        {"s16", 0b101},
        {"s8", 0b110},
        {"u8", 0b111},
    };

    const std::map<std::string, uint8_t> vconvDstMap{
        {"f32", 0b0000},
        {"f16", 0b0001},
        {"bf16", 0b0010},
        {"s64", 0b0011},
        {"s32", 0b0100},
        {"s16", 0b0101},
        {"s8", 0b0110},
        {"u8", 0b0111},
        {"s4", 0b1000},
    };

    const std::map<std::string, uint16_t> vconvRndSrcDstMap{
        {"deq", 0b1111111111},
        {"deqs162b8h", 0b1111111110},
        {"deqs162b8l", 0b1111111101},
        {"vdeqs162b8h", 0b1111111100},
        {"vdeqs162b8l", 0b1111111011},
        {"s42f16", 0b1111111010},
    };

    const std::map<std::string, uint8_t> vcopyDataTypeMap{
        {"uint16_t", 0b001},
        {"int16_t", 0b001},
        {"uint32_t", 0b010},
        {"int32_t", 0b010},
    };

    const std::map<std::string, uint8_t> dataTypeMapSpecialIsa{
        {"float", 0b1},
        {"int32_t", 0b1},
        {"uint32_t", 0b1},
        {"half", 0b0},
        {"int16_t", 0b0},
        {"uint16_t", 0b0},
    };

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

private:
    GlobalParams() = default;
    ~GlobalParams() = default;
};

const uint32_t DST_LEN = 4;
const uint32_t SRC_LEN = 3;
const uint32_t DEQ_PREFIX_LEN = 3;
const uint32_t VDEQ_PREFIX_LEN = 4;

const uint32_t PDDING_SIZE_LEFT_INDEX = 0;
const uint32_t PDDING_SIZE_RIGHT_INDEX = 1;
const uint32_t PDDING_SIZE_TOP_INDEX = 2;
const uint32_t PDDING_SIZE_BOTTOM_INDEX = 3;

const uint32_t MRG4_SORT_REGION_PROPOSALS_QUE1 = 0;
const uint32_t MRG4_SORT_REGION_PROPOSALS_QUE2 = 1;
const uint32_t MRG4_SORT_REGION_PROPOSALS_QUE3 = 2;
const uint32_t MRG4_SORT_REGION_PROPOSALS_QUE4 = 3;

const uint32_t CRMODE_F32_TO_F16_NONE_OFFSET = 1;
const uint32_t CRMODE_F32_TO_F16_RELU_OFFSET = 2;
const uint32_t CRMODE_S32_TO_F16_NONE_OFFSET = 3;

const uint32_t PAD_MODE1_OFFSET = 1;
const uint32_t PAD_MODE2_OFFSET = 2;
const uint32_t PAD_MODE3_OFFSET = 3;
const uint8_t REP_BIT = 8;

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
            uint8_t xtReserved : 6;       // Xt[53:48]
            uint8_t repeatStrideMode : 1; // Xt[54]
            uint8_t strideSizeMode : 1;   // Xt[55]
            uint8_t repeatTimes : 8;      // Xt[63:56]
        };
    };

    VecUnaryEncoding(std::string intriName, std::string dataType, uint8_t repeat, uint16_t dstBlockStride,
        uint16_t srcBlockStride, uint8_t dstRepeatStride, uint8_t srcRepeatStride, bool repeatStrideModeIn = 0,
        bool strideSizeModeIn = 0)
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
          xtReserved(0),
          repeatStrideMode(repeatStrideModeIn),
          strideSizeMode(strideSizeModeIn),
          repeatTimes(repeat)
    {
        reserved1 = GlobalParams::Instance().vecUnaryReserved1Map.at(intriName);
        if (intriName == "vabs") {
            datatype = 0b100 | GlobalParams::Instance().dtypeMap.at(dataType);
        } else {
            datatype = GlobalParams::Instance().dataTypeMapUnary.at(dataType);
        }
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
            uint32_t dtype : 2;
            uint32_t reserved1 : 1;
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
            uint8_t xtReserved : 6;       // Xt[53:48]
            uint8_t repeatStrideMode : 1; // Xt[54]
            uint8_t strideSizeMode : 1;   // Xt[55]
            uint8_t repeatTimes : 8;      // Xt[63:56]
        };
    };

    VecBinaryScalarEncoding(std::string intriName, std::string dataType, uint8_t repeat, uint16_t dstBlockStride,
        uint16_t srcBlockStride, uint8_t dstRepeatStride, uint8_t srcRepeatStride, bool repeatStrideModeIn = 0,
        bool strideSizeModeIn = 0, bool round = 0)
        : xt(0b00001),
          xm(0b00010),
          xn(0b00011),
          xd(0b00100),
          xdBlockStride(dstBlockStride),
          xnBlockStride(srcBlockStride),
          xdRepeatStride(dstRepeatStride),
          xnRepeatStride(srcRepeatStride),
          xtReserved(0),
          repeatStrideMode(repeatStrideModeIn),
          strideSizeMode(strideSizeModeIn),
          repeatTimes(repeat)
    {
        reserved0 = GlobalParams::Instance().vecBinaryScalarReserved0Map.at(intriName);
        reserved1 = GlobalParams::Instance().vecBinaryScalarReserved1Map.at(intriName);
        regType = GlobalParams::Instance().vecBinaryScalarRegTypeMap.at(intriName);
        op1 = GlobalParams::Instance().vecBinaryScalarOp1Map.at(intriName);
        op0 = GlobalParams::Instance().vecBinaryScalarOp0Map.at(intriName);
        if (intriName == "vshl") {
            dtype = GlobalParams::Instance().vshlTypeMap.at(dataType);
        } else if (intriName == "vshr") {
            reserved0 = round;
            dtype = GlobalParams::Instance().vshrTypeMap.at(dataType);
        } else {
            dtype = GlobalParams::Instance().dtypeMap.at(dataType);
        }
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
            uint32_t dtype : 2;
            uint32_t reserved1 : 1;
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
            uint8_t xtReserved : 6;       // Xt[53:48]
            uint8_t repeatStrideMode : 1; // Xt[54]
            uint8_t strideSizeMode : 1;   // Xt[55]
            uint8_t repeatTimes : 8;      // Xt[63:56]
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
          xtReserved(0),
          repeatStrideMode(0),
          strideSizeMode(0),
          repeatTimes(repeat)
    {
        reserved0 = GlobalParams::Instance().vecBinaryReserved0Map.at(intriName);
        reserved1 = GlobalParams::Instance().vecBinaryReserved1Map.at(intriName);
        regType = GlobalParams::Instance().vecBinaryRegTypeMap.at(intriName);
        op1 = GlobalParams::Instance().vecBinaryOp1Map.at(intriName);
        op0 = GlobalParams::Instance().vecBinaryOp0Map.at(intriName);
        if ((intriName == "vor") || (intriName == "vand")) {
            dtype = 0b01;
        } else {
            dtype = GlobalParams::Instance().dtypeMap.at(dataType);
        }
    }
};

struct VecBinaryCastEncoding {
    union {
        uint32_t instrValue;
        struct {
            uint32_t reserved0 : 1;
            uint32_t regType : 1; // 0b0 Xd/Xn/Xm, 0b1 VAd/Vad/Vad
            uint32_t xt : 5;
            uint32_t xm : 5;
            uint32_t xn : 5;
            uint32_t xd : 5;
            uint32_t dtype : 2;
            uint32_t reserved1 : 1;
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
            uint8_t xtReserved : 6;       // Xt[53:48]
            uint8_t repeatStrideMode : 1; // Xt[54]
            uint8_t strideSizeMode : 1;   // Xt[55]
            uint8_t repeatTimes : 8;      // Xt[63:56]
        };
    };
    VecBinaryCastEncoding(std::string intriName, std::string dataType, uint8_t repeat, uint8_t dstBlockStride,
        uint8_t src0BlockStride, uint8_t src1BlockStride, uint8_t dstRepeatStride, uint8_t src0RepeatStride,
        uint8_t src1RepeatStride, bool h = 0)
        : reserved0(h),
          xt(0b00001),
          xm(0b00010),
          xn(0b00011),
          xd(0b00100),
          reserved1(0b0),
          op1(0b0101),
          op0(0b100),
          xdBlockStride(dstBlockStride),
          xnBlockStride(src0BlockStride),
          xmBlockStride(src1BlockStride),
          xdRepeatStride(dstRepeatStride),
          xnRepeatStride(src0RepeatStride),
          xmRepeatStride(src1RepeatStride),
          xtReserved(0),
          repeatStrideMode(0),
          strideSizeMode(0),
          repeatTimes(repeat)
    {
        regType = GlobalParams::Instance().vecBinaryCastRegTypeMap.at(intriName);
        dtype = GlobalParams::Instance().vecBinaryCastDtypeMap.at(dataType);
    }
};

struct VecMulAddDstEncoding {
    union {
        uint32_t instrValue;
        struct {
            uint32_t reserved0 : 1;
            uint32_t reserved1 : 1; // 0b0 Xd/Xn/Xm, 0b1 VAd/Vad/Vad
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
            uint8_t xtReserved : 6;       // Xt[53:48]
            uint8_t repeatStrideMode : 1; // Xt[54]
            uint8_t strideSizeMode : 1;   // Xt[55]
            uint8_t repeatTimes : 8;      // Xt[63:56]
        };
    };
    VecMulAddDstEncoding(std::string intriName, std::string dstType, std::string srcType, uint8_t repeat,
        uint8_t dstBlockStride, uint8_t src0BlockStride, uint8_t src1BlockStride,
        uint8_t dstRepeatStride, uint8_t src0RepeatStride, uint8_t src1RepeatStride)
        : op0(0b100),
          op1(0b0100),
          xt(0b00001),
          xm(0b00010),
          xn(0b00011),
          xd(0b00100),
          reserved1(0b0),
          reserved0(0b1),
          xdBlockStride(dstBlockStride),
          xnBlockStride(src0BlockStride),
          xmBlockStride(src1BlockStride),
          xdRepeatStride(dstRepeatStride),
          xnRepeatStride(src0RepeatStride),
          xmRepeatStride(src1RepeatStride),
          xtReserved(0),
          repeatStrideMode(0),
          strideSizeMode(0),
          repeatTimes(repeat)
    {
        if (intriName == "vmaddrelu") {
            op1 = 0b1001;
        }
        if (srcType == dstType) {
            if (srcType == "half") {
                dataType = GlobalParams::Instance().dataTypeMap.at("f16");
            } else if (srcType == "float") {
                dataType = GlobalParams::Instance().dataTypeMap.at("f32");
            }
        } else {
            dataType = GlobalParams::Instance().dataTypeMap.at("fmix");
        }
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
            uint32_t dType : 2;
            uint32_t reserved1 : 1;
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
            uint8_t xtReserved : 6;       // Xt[53:48]
            uint8_t repeatStrideMode : 1; // Xt[54]
            uint8_t strideSizeMode : 1;   // Xt[55]
            uint8_t repeatTimes : 8;      // Xt[63:56]
        };
    };

    AxpyEncoding(const std::string& dataType, uint8_t repeat, uint16_t dstBlockStride, uint16_t srcBlockStride,
        uint8_t dstRepeatStride, uint8_t srcRepeatStride)
        : regType(0),
          xt(0b00001),
          xm(0b00010),
          xn(0b00011),
          xd(0b00100),
          reserved1(1),
          xdBlockStride(dstBlockStride),
          xnBlockStride(srcBlockStride),
          xdRepeatStride(dstRepeatStride),
          xnRepeatStride(srcRepeatStride),
          xtReserved(0),
          repeatStrideMode(0),
          strideSizeMode(0),
          repeatTimes(repeat)
    {
        halfBlock = 0;
        op1 = 0b1010;
        op0 = 0b100;
        dType = GlobalParams::Instance().axpyDataTypeMap.at(dataType);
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
            uint16_t xdBlockStride : 16;  // Xt[15:0]
            uint16_t xnBlockStride : 16;  // Xt[31:16]
            uint8_t xdRepeatStride : 8;   // Xt[39:32]
            uint8_t xnRepeatStride : 8;   // Xt[47:40]
            uint8_t xtReserved : 6;       // Xt[53:48]
            uint8_t repeatStrideMode : 1; // Xt[54]
            uint8_t strideSizeMode : 1;   // Xt[55]
            uint8_t repeatTimes : 8;      // Xt[63:56]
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
          xtReserved(0),
          repeatStrideMode(0),
          strideSizeMode(0),
          repeatTimes(repeat)
    {
        dataType = GlobalParams::Instance().dataTypeMap.at(dataTypeDup);
    }
};

struct VconvEncoding {
    union {
        uint32_t instrValue;
        struct {
            uint32_t roundMode : 3;
            uint32_t dst : 4;
            uint32_t xt : 5;
            uint32_t xn : 5;
            uint32_t xd : 5;
            uint32_t src : 3;
            uint32_t op1 : 4;
            uint32_t op0 : 3;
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

    // get the subscript of 2 in convType = {src}2{dst}{rnd_mode}
    uint32_t SplitTypeStr(std::string convType) const
    {
        ASSERT(convType.size() != 0);
        uint32_t i = 1;
        uint32_t n = convType.size();
        while (i < n && (!isdigit(convType[i]))) {
            ++i;
        }
        while (i < n && isdigit(convType[i])) {
            ++i;
        }
        return i - 1;
    }

    char GetRndType(std::string convType) const
    {
        ASSERT(convType.size() != 0);
        int32_t n = convType.size();
        if (GlobalParams::Instance().vconvRndMap.count(convType[n - 1]) > 0) {
            return convType[n - 1];
        }
        return 'r';
    }

    std::string GetSrcType(std::string convType) const
    {
        ASSERT(convType.size() != 0);
        // Get the string length of src
        uint32_t l = SplitTypeStr(convType);
        // remove 'vdeq'
        if ((convType[0] == 'v') && (l > VDEQ_PREFIX_LEN)) {
            return convType.substr(VDEQ_PREFIX_LEN, l - VDEQ_PREFIX_LEN);
        }
        // remove 'deq'
        if ((convType[0] == 'd') && (l > DEQ_PREFIX_LEN)) {
            return convType.substr(DEQ_PREFIX_LEN, l - DEQ_PREFIX_LEN);
        }
        return convType.substr(0, l);
    }

    std::string GetDstType(std::string convType) const
    {
        ASSERT(convType.size() != 0);
        uint32_t n = convType.size();
        // Get the start subscript of dst string.
        uint32_t start = SplitTypeStr(convType) + 1;
        // Get the end subscript of dst string.
        uint32_t end = n;
        if (GlobalParams::Instance().vconvRndMap.count(convType[n - 1]) > 0) {
            --end;
        }
        return convType.substr(start, end - start);
    }

    VconvEncoding(std::string convTypeStr, uint8_t repeat, uint16_t dstBlockStride, uint16_t srcBlockStride,
        uint8_t dstRepeatStride, uint8_t srcRepeatStride, uint8_t /* repeatStrideMode */, uint8_t /* strideSizeMode */,
        uint8_t /* halfBlock */)
        : xt(0b00001),
          xn(0b00010),
          xd(0b00011),
          op1(0b0110),
          op0(0b100),
          xdBlockStride(dstBlockStride),
          xnBlockStride(srcBlockStride),
          xnRepeatStride(srcRepeatStride),
          xdRepeatStride0(dstRepeatStride),
          xdRepeatStride1(0),
          repeatTimes(repeat)
    {
        if (GlobalParams::Instance().vconvRndSrcDstMap.count(convTypeStr) > 0) {
            uint16_t rndSrcDst = GlobalParams::Instance().vconvRndSrcDstMap.at(convTypeStr);
            dst = rndSrcDst;
            src = rndSrcDst >> DST_LEN;
            roundMode = rndSrcDst >> SRC_LEN;
        } else {
            char rndType = GetRndType(convTypeStr);
            std::string dstType = GetDstType(convTypeStr);
            std::string srcType = GetSrcType(convTypeStr);
            dst = GlobalParams::Instance().vconvDstMap.at(dstType);
            src = GlobalParams::Instance().vconvSrcMap.at(srcType);
            roundMode = GlobalParams::Instance().vconvRndMap.at(rndType);
        }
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
        const LoadData2DParams& intriParams)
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
            dstID1DataType1 = dataTypeIn >> 1;
        } else {
            dstID1DataType1 = dstID >> 1;
        }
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

    LoadL1ToDst3Dv1Encoding(uint32_t dst0In, uint32_t dst1In, uint32_t dstType,
        const LoadData3DParamsV1<T>& intriParams)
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

struct LoadCbuf2CbSPEncoding {
    union {
        uint32_t instrValue;
        struct {
            uint32_t reserved0 : 7;
            uint32_t xm : 5;
            uint32_t xn : 5;
            uint32_t xd : 5;
            // uint32_t dtype : 2;
            uint32_t reserved1 : 5;
            uint32_t op1 : 2;
            uint32_t op0 : 3;
        };
    };

    union {
        uint64_t xmValue;
        struct {
            uint64_t startIdx : 16;
            uint64_t repeatTimes : 8;
        };
    };

    LoadCbuf2CbSPEncoding(uint16_t startID, uint8_t repeatTime)
        : reserved0(0),
          xm(0b00010),
          xn(0b00011),
          xd(0b00100),
          reserved1(0b11000),
          op1(0b01),
          op0(0b011),
          startIdx(startID),
          repeatTimes(repeatTime)
    {}
};
struct MmadMmadSpEncoding {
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
            uint32_t reserved1 : 3; // 0b000
            uint32_t op1 : 1;       // 0b1
            uint32_t op0 : 3;       // 0b111
        };
    };

    union {
        uint64_t xtValue;
        struct {
            uint64_t m : 12;
            uint64_t k : 12;
            uint64_t n : 12;
            uint64_t xtReserved0 : 19;
            uint64_t unitFlag : 2;
            uint64_t xtReserved1 : 5;
            uint64_t cmatrixSource : 1;
            uint64_t initValControlC : 1;
        };
    };

    MmadMmadSpEncoding(uint32_t dstType, uint16_t inputM, uint16_t inputK, uint16_t inputN, uint8_t unitFlagIn,
        bool cmatrixSourceIn, bool cmatrixInitVal)
        : reserved0(0),
          xt(0b00100),
          xm(0b00001),
          xn(0b00010),
          xd(0b00011),
          reserved1(0b101),
          op1(1),
          op0(0b111),

          m(inputM),
          k(inputK),
          n(inputN),
          xtReserved0(0),
          unitFlag(unitFlagIn),
          xtReserved1(0),
          cmatrixSource(cmatrixSourceIn),
          initValControlC(cmatrixInitVal)
    {
        dataType0 = (dstType >> 3) & 0b1; // data_type[3]
        dataType1 = dstType & 0b111;      // data_type[2:0]
    }
};

struct LoadImageToLocalEncoding {
    union {
        uint32_t instrValue;
        struct {
            uint32_t dstDataType : 2;
            uint32_t xt : 5;
            uint32_t xs : 5;
            uint32_t reserved0 : 5;
            uint32_t xd : 5;
            uint32_t reserved1 : 5;
            uint32_t op1 : 2;
            uint32_t op2 : 3;
        };
    };

    union {
        uint64_t xtValue;
        struct {
            uint64_t sHorRes : 16;
            uint64_t topPadSize : 8;
            uint64_t botPadSize : 8;
            uint64_t lPadSize : 13;
            uint64_t rPadSize : 13;
            uint64_t sid : 4;
            uint64_t xtReserved : 2;
        };
    };
    union {
        uint64_t xsValue;
        struct {
            uint64_t horSize : 13;
            uint64_t xsReserved0 : 3;
            uint64_t verSize : 13;
            uint64_t xsReserved1 : 3;
            uint64_t horStartP : 13;
            uint64_t xsReserved2 : 3;
            uint64_t verStartP : 13;
            uint64_t xsReserved3 : 3;
        };
    };
 
    LoadImageToLocalEncoding(uint32_t dataType, const LoadImageToLocalParams& intriParams)
        : dstDataType(dataType),
          xt(0b00001),
          xs(0b00010),
          reserved0(0),
          xd(0b00011),
          reserved1(0b01000),
          op1(0),
          op2(0b011),
          horSize(intriParams.horizSize),
          verSize(intriParams.vertSize),
          horStartP(intriParams.horizStartPos),
          verStartP(intriParams.vertStartPos),
          sHorRes(intriParams.srcHorizSize),
          topPadSize(intriParams.topPadSize),
          botPadSize(intriParams.botPadSize),
          lPadSize(intriParams.leftPadSize),
          rPadSize(intriParams.rightPadSize),
          xtReserved(0),
          xsReserved0(0),
          xsReserved1(0),
          xsReserved2(0),
          xsReserved3(0)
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
            uint32_t reserved1 : 3; // 0b000
            uint32_t op1 : 1;       // 0b1
            uint32_t op0 : 3;       // 0b111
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
            uint64_t xtReserved1 : 1;
            uint64_t kDirectionAlign : 1;
            uint64_t xtReserved2 : 1;
            uint64_t isWeightOffset : 1;
            uint64_t isSparsity : 1;
            uint64_t cmatrixSource : 1;
            uint64_t initValControlC : 1;
        };
    };

    MmadMmadEncoding(uint32_t dstType, uint16_t inputM, uint16_t inputK, uint16_t inputN, uint8_t unitFlagIn,
        bool kDirectionAlignIn, bool cmatrixSourceIn, bool cmatrixInitVal)
        : reserved0(0),
          xt(0b00100),
          xm(0b00001),
          xn(0b00010),
          xd(0b00011),
          reserved1(0),
          op1(1),
          op0(0b111),

          m(inputM),
          k(inputK),
          n(inputN),
          featOffset(0),
          smaskOffset(0),
          xtReserved0(0),
          unitFlag(unitFlagIn),
          xtReserved1(0),
          kDirectionAlign(kDirectionAlignIn),
          xtReserved2(0),
          isWeightOffset(0),
          isSparsity(0),
          cmatrixSource(cmatrixSourceIn),
          initValControlC(cmatrixInitVal)
    {
        dataType0 = (dstType >> 3) & 0b1; // data_type[3]
        dataType1 = dstType & 0b111;      // data_type[2:0]
    }
};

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
            uint32_t dstPos : 2;    // 0b10->OUT, ob11->L1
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
            uint64_t srcStride : 16;   // Xt[15:0]
            uint64_t xtReserved0 : 16; // Xt[31:16]
            uint64_t unitFlag : 2;     // Xt[33:32]
            uint64_t quantPreMode : 5; // Xt[38:34]
            uint64_t reluMode : 3;     // Xt[41:39]
            uint64_t splitEn : 1;      // Xt[42]
            uint64_t nz2ndEn : 1;      // Xt[43]
            uint64_t xtReserved1 : 20; // Xt[63:44]
        };
    };

    FixL0cToDstEncoding(uint32_t srcType, uint8_t dstPosIn, uint8_t sidIn, uint16_t inputN, uint16_t inputM,
        uint32_t dstStrideIn, uint16_t srcStrideIn, uint8_t quantPreModeIn, uint8_t reluModeIn,
        bool channelSplit, bool nz2ndEnIn)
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
          xtReserved0(0),
          unitFlag(0),
          quantPreMode(quantPreModeIn),
          reluMode(reluModeIn),
          splitEn(channelSplit),
          nz2ndEn(nz2ndEnIn),
          xtReserved1(0)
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
 
    ProposalEncoding(uint32_t xmInstr, uint64_t dataTypeIn, uint64_t repeat, uint64_t modeNumber)
        : dataType(dataTypeIn),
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
        uint16_t nburstIn, uint16_t burstIn, uint16_t srcStrideIn, uint16_t dstStrideIn, bool isOut2L1 = false)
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
          dststride(dstStrideIn)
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
            uint64_t srcDValue : 16;
            uint64_t dstNzC0Stride : 16;
            uint64_t dstNzNStride : 16;
            uint64_t dstNzMatrixStride : 16;
        };
    };

    union {
        uint64_t xmValue;
        struct {
            uint64_t sid : 4;
            uint64_t ndNum : 12;
            uint64_t nValue : 16;
            uint64_t dValue : 16;
            uint64_t srcNdMatrixStride : 16;
        };
    };

    DataCopyCubeND2NZEncoding(uint8_t typeIn, uint8_t sidIn, uint16_t ndNumIn, uint16_t nValueIn, uint16_t dValueIn,
        uint16_t srcNdMatrixStrideIn, uint16_t srcDValueIn, uint16_t dstNzC0StrideIn, uint16_t dstNzNStrideIn,
        uint16_t dstNzMatrixStrideIn)
        : type(typeIn),
          xt(0b00100),
          xm(0b00001),
          xn(0b00010),
          xd(0b00011),
          packed(0b01100),
          op1(0b01),
          op0(0b11),

          sid(sidIn),
          ndNum(ndNumIn),
          nValue(nValueIn),
          dValue(dValueIn),
          srcNdMatrixStride(srcNdMatrixStrideIn),

          srcDValue(srcDValueIn),
          dstNzC0Stride(dstNzC0StrideIn),
          dstNzNStride(dstNzNStrideIn),
          dstNzMatrixStride(dstNzMatrixStrideIn)
    {
        ;
    }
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
    {
        ;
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
    ReduceEncoding(uint32_t xmInstr, uint32_t dataTypeIn, uint64_t srcBlkStride, uint64_t dstRepStride,
        uint64_t srcRepStride, uint64_t repeat)
        : reserved1(0),
          xt(0b00001),
          reserved0(xmInstr),
          xn(0b00010),
          xd(0b00011),
          dataType(dataTypeIn),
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
            uint32_t order : 2;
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
    WholeReduceEncoding(uint32_t xmInstr, uint32_t dataTypeIn, uint64_t srcBlkStrideIn, uint64_t dstRepStrideIn,
        uint64_t srcRepStrideIn, uint64_t repeatIn, Order_t orderIn)
        : order(orderIn),
          xt(0b00001),
          reserved1(xmInstr),
          xn(0b00010),
          xd(0b00011),
          dataType(dataTypeIn),
          op1(0b0001),
          op0(0b100),

          xdDstRepeatStride(dstRepStrideIn),
          xnSrcBlockStride(srcBlkStrideIn),
          xnSrcRepeatStride(srcRepStrideIn),
          reserved(0),
          repeatStrideMode(0),
          strideSizeMode(0),
          repeatTimes(repeatIn)
    {
        constexpr uint32_t vcaddXmInstr = 0b00111;
        if (xmInstr == vcaddXmInstr) {
            order = uint32_t(orderIn) << 1;
        }
    }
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

    VcmpvEncoding(uint32_t dataTypeIn, uint32_t conditionOpIn, uint8_t repeatIn, uint8_t dstBlockStrideIn,
        uint8_t src0BlockStrideIn, uint8_t src1BlockStrideIn, uint8_t dstRepeatStrideIn, uint8_t src0RepeatStrideIn,
        uint8_t src1RepeatStrideIn)
        : reserved0(0b1),
          dataType(dataTypeIn),
          xt(0b00100),
          xm(0b00001),
          xn(0b00010),
          xd(0b00011),
          conditionOp(conditionOpIn),
          op1(0b1100),
          op0(0b100),
          xdBlockStride(dstBlockStrideIn),
          xnBlockStride(src0BlockStrideIn),
          xmBlockStride(src1BlockStrideIn),
          xdRepeatStride(dstRepeatStrideIn),
          xnRepeatStride(src0RepeatStrideIn),
          xmRepeatStride(src1RepeatStrideIn),
          xtReserved(0),
          repeatTimes(repeatIn)
    {
        if (dataTypeIn > 1) {
            reserved0 = 0b0;
            dataType = 0b1;
        }
    }
};

struct VcmpEncoding {
    union {
        uint32_t instrValue;
        struct {
            uint32_t reserved0 : 1;
            uint32_t reserved1 : 1;
            uint32_t xt : 5;
            uint32_t xm : 5;
            uint32_t xn : 5;
            uint32_t conditionOp : 3;
            uint32_t reserved2 : 2;
            uint32_t dtype : 2;
            uint32_t reserved3 : 1;
            uint32_t op1 : 4;
            uint32_t op0 : 3;
        };
    };

    union {
        uint64_t xtValue;
        struct {
            uint64_t xdBlockStride : 8;  // Xt[7:0]
            uint64_t xnBlockStride : 8;  // Xt[15:8]
            uint64_t xmBlockStride : 8;  // Xt[23:16]
            uint64_t xdRepeatStride : 8; // Xt[31:24]
            uint64_t xnRepeatStride : 8; // Xt[39:32]
            uint64_t xmRepeatStride : 8; // Xt[47:40]
            uint64_t xtReserved : 8;     // Xt[55:48]
            uint64_t repeatTimes : 8;    // Xt[63:56]
        };
    };

    VcmpEncoding(std::string dataTypeStrIn, uint32_t conditionOpIn, uint8_t repeatIn, uint8_t dstBlockStrideIn,
        uint8_t src0BlockStrideIn, uint8_t src1BlockStrideIn, uint8_t dstRepeatStrideIn, uint8_t src0RepeatStrideIn,
        uint8_t src1RepeatStrideIn)
        : reserved0(0b0),
          reserved1(0b0),
          xt(0b00100),
          xm(0b00001),
          xn(0b00010),
          conditionOp(conditionOpIn),
          reserved2(0),
          reserved3(0b1),
          op1(0b1100),
          op0(0b100),
          xdBlockStride(dstBlockStrideIn),
          xnBlockStride(src0BlockStrideIn),
          xmBlockStride(src1BlockStrideIn),
          xdRepeatStride(dstRepeatStrideIn),
          xnRepeatStride(src0RepeatStrideIn),
          xmRepeatStride(src1RepeatStrideIn),
          xtReserved(0),
          repeatTimes(repeatIn)
    {
        dtype = GlobalParams::Instance().dtypeMap.at(dataTypeStrIn);
    }
};

struct VcmpvsEncoding {
    union {
        uint32_t instrValue;
        struct {
            uint32_t dataType : 1;
            uint32_t reserved0 : 1;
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
            uint64_t xdBlockStride : 16;       // Xt[15:0]
            uint64_t xnBlockStride : 16;       // Xt[31:16]
            uint64_t xdRepeatStrideLow : 8;    // Xt[39:32]
            uint64_t xnRepeatStride : 12;      // Xt[51:40]
            uint64_t xdRepeatStrideHigh : 4;   // Xt[55:52]
            uint64_t repeatTimes : 8;          // Xt[63:56]
        };
    };

    VcmpvsEncoding(uint32_t dataTypeIn, uint32_t conditionOpIn, uint8_t repeatIn, uint16_t dstBlockStrideIn,
        uint16_t srcBlockStrideIn, uint16_t dstRepeatStrideIn, uint16_t srcRepeatStrideIn)
        : reserved0(0b1),
          dataType(dataTypeIn),
          xt(0b00100),
          xm(0b00001),
          xn(0b00010),
          xd(0b00011),
          conditionOp(conditionOpIn),
          op1(0b1101),
          op0(0b100),
          xdBlockStride(dstBlockStrideIn),
          xnBlockStride(srcBlockStrideIn),
          xdRepeatStrideLow(dstRepeatStrideIn),
          xnRepeatStride(srcRepeatStrideIn),
          xdRepeatStrideHigh(dstRepeatStrideIn >> REP_BIT),
          repeatTimes(repeatIn)
    {
        if (dataTypeIn > 1) {
            dataType = 0b0;
            op1 = 0b1100;
            conditionOp = 0b100;
        }
    }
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

    VselEncoding(uint8_t selectModeIn, uint32_t dataTypeIn, uint8_t repeat, uint8_t dstBlockStride,
        uint8_t src0BlockStride, uint8_t src1BlockStride, uint8_t dstRepeatStride,
        uint8_t src0RepeatStride, uint8_t src1RepeatStride, uint8_t repeatStrideModeIn, uint8_t strideSizeModeIn)
        : reserved0(0b0),
          regType(0b0),
          xt(0b00100),
          xm(0b00001),
          xn(0b00010),
          xd(0b00011),
          dataType(dataTypeIn),
          op1(0b1110),
          op0(0b100),
          xdBlockStride(dstBlockStride),
          xnBlockStride(src0BlockStride),
          xmBlockStride(src1BlockStride),
          xdRepeatStride(dstRepeatStride),
          xnRepeatStride(src0RepeatStride),
          xmRepeatStride(src1RepeatStride),
          selectMode(selectModeIn),
          xtReserved(0),
          repeatStrideMode(repeatStrideModeIn),
          strideSizeMode(strideSizeModeIn),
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
struct VecGatherEncoding {
    union {
        uint32_t instrValue;
        struct {
            uint32_t reserved0 : 3;
            uint32_t dtype : 1;
            uint32_t reserved1 : 3;
            uint32_t xt : 5;
            uint32_t xn : 5;
            uint32_t xd : 5;
            uint32_t reserved2 : 3;
            uint32_t op1 : 4;
            uint32_t op0 : 3;
        };
    };

    union {
        uint64_t xtValue;
        struct {
            uint32_t offsetAddr : 32;     // Xt[31:0]
            uint32_t xdRepeatStride0 : 8; // Xt[39:32]
            uint32_t xdBlockStride : 8;   // Xt[47:40]
            uint32_t xtReserved1 : 4;     // Xt[51:48]
            uint32_t xdRepeatStride1 : 4; // Xt[55:52]
            uint32_t repeatTimes : 8;     // Xt[63:56]
        };
    };
    VecGatherEncoding(std::string intriName, std::string dataType, uint32_t offAddr, uint8_t repeat,
        uint8_t dstBlockStride, uint8_t dstRepeatStride0, uint8_t dstRepeatStride1)
        : xt(0b00001),
          xn(0b00011),
          xd(0b00100),
          offsetAddr(offAddr),
          xdRepeatStride0(dstRepeatStride0),
          xdBlockStride(dstBlockStride),
          xtReserved1(0),
          xdRepeatStride1(dstRepeatStride1),
          repeatTimes(repeat)
    {
        (void)(intriName);
        (void)(dataType);
        reserved0 = 0b011;
        reserved1 = 0b100;
        reserved2 = 0b000;
        op1 = 0b0000;
        op0 = 0b100;
        dtype = 0b0;
    }
};

struct GatherEncoding {
    union {
        uint32_t instrValue;
        struct {
            uint32_t reserved0 : 3;
            uint32_t dtype : 1;
            uint32_t reserved1 : 3;
            uint32_t xt : 5;
            uint32_t xn : 5;
            uint32_t xd : 5;
            uint32_t reserved2 : 3;
            uint32_t op1 : 4;
            uint32_t op0 : 3;
        };
    };

    union {
        uint64_t xtValue;
        struct {
            uint32_t offsetAddr : 32;     // Xt[31:0]
            uint32_t xdRepeatStride0 : 8; // Xt[39:32]
            uint32_t xdBlockStride : 8;   // Xt[47:40]
            uint32_t xtReserved1 : 4;     // Xt[51:48]
            uint32_t xdRepeatStride1 : 4; // Xt[55:52]
            uint32_t repeatTimes : 8;     // Xt[63:56]
        };
    };
    GatherEncoding(std::string intriName, std::string dataType, uint32_t offAddr, uint8_t dstRepeatStride,
        uint8_t repeat)
        : xt(0b00001),
          xn(0b00011),
          xd(0b00100),
          offsetAddr(offAddr),
          xdRepeatStride0(dstRepeatStride),
          xdBlockStride(0),
          xtReserved1(0),
          xdRepeatStride1(0),
          repeatTimes(repeat)
    {
        (void)(intriName);
        (void)(dataType);
        reserved0 = 0b010;
        reserved1 = 0b100;
        reserved2 = 0b000;
        op1 = 0b0000;
        op0 = 0b100;
        if (dataType == "uint16_t") {
            dtype = 0b0;
        } else {
            dtype = 0b1;
        }
    }
};

struct MulconvEncoding {
    union {
        uint32_t instrValue;
        struct {
            uint32_t reserved0 : 2;
            uint32_t xt : 5;
            uint32_t xm : 5;
            uint32_t xn : 5;
            uint32_t xd : 5;
            uint32_t dtype : 2;
            uint32_t reserved1 : 1;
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
            uint8_t xtReserved : 6;       // Xt[53:48]
            uint8_t repeatStrideMode : 1; // Xt[54]
            uint8_t strideSizeMode : 1;   // Xt[55]
            uint8_t repeatTimes : 8;      // Xt[63:56]
        };
    };
    MulconvEncoding(std::string intriName, std::string dataType, uint8_t repeat, uint8_t dstBlockStride,
        uint8_t src0BlockStride, uint8_t src1BlockStride, uint8_t dstRepeatStride, uint8_t src0RepeatStride,
        uint8_t src1RepeatStride)
        : reserved0(0b01),
          xt(0b00001),
          xm(0b00010),
          xn(0b00011),
          xd(0b00100),
          reserved1(0b0),
          op1(0b1111),
          op0(0b100),
          xdBlockStride(dstBlockStride),
          xnBlockStride(src0BlockStride),
          xmBlockStride(src1BlockStride),
          xdRepeatStride(dstRepeatStride),
          xnRepeatStride(src0RepeatStride),
          xmRepeatStride(src1RepeatStride),
          xtReserved(0),
          repeatStrideMode(0b0),
          strideSizeMode(0b0),
          repeatTimes(repeat)
    {
        (void)intriName;
        dtype = GlobalParams::Instance().mulconvDataTypeMap.at(dataType);
    }
};

struct VecBrcbEncoding {
    union {
        uint32_t instrValue;
        struct {
            uint32_t reserved0 : 3;
            uint32_t dtype : 1;
            uint32_t reserved1 : 3;
            uint32_t xt : 5;
            uint32_t xn : 5;
            uint32_t xd : 5;
            uint32_t reserved2 : 3;
            uint32_t op1 : 4;
            uint32_t op0 : 3;
        };
    };

    union {
        uint64_t xtValue;
        struct {
            uint32_t xdBlockStride : 16;  // Xt[15:0]
            uint32_t xtReserved0 : 16;    // Xt[31:16]
            uint32_t xdRepeatStride0 : 8; // Xt[39:32]
            uint32_t xtReserved1 : 12;    // Xt[51:40]
            uint32_t xdRepeatStride1 : 4; // Xt[55:52]
            uint32_t repeatTimes : 8;     // Xt[63:56]
        };
    };
    VecBrcbEncoding(std::string intriName, std::string dataType, uint8_t repeat, uint8_t dstBlockStride,
        uint8_t dstRepeatStride0, uint8_t dstRepeatStride1)
        : xt(0b00001),
          xn(0b00011),
          xd(0b00100),
          xdBlockStride(dstBlockStride),
          xtReserved0(0),
          xdRepeatStride0(dstRepeatStride0),
          xtReserved1(0),
          xdRepeatStride1(dstRepeatStride1),
          repeatTimes(repeat)
    {
        (void)(intriName);
        reserved0 = 0b100;
        reserved1 = 0b100;
        reserved2 = 0b000;
        op1 = 0b0000;
        op0 = 0b100;
        dtype = GlobalParams::Instance().dataTypeMapSpecialIsa.at(dataType);
    }
};

struct Vreducev2Encoding {
    union {
        uint32_t instrValue;
        struct {
            uint32_t reserved0 : 1;
            uint32_t regType : 1;
            uint32_t xt : 5;
            uint32_t xm : 5;
            uint32_t xn : 5;
            uint32_t xd : 5;
            uint32_t dataType : 1;
            uint32_t reserved1 : 2;
            uint32_t op1 : 4;
            uint32_t op0 : 3;
        };
    };

    union {
        uint64_t xtValue;
        struct {
            uint64_t repeatTimes0 : 8;     // Xt[7:0]
            uint64_t xnBlockStride : 8;    // Xt[15:8]
            uint64_t patternMode : 8;      // Xt[23:16]
            uint64_t xnRepeatStride : 16; // Xt[39:24]
            uint64_t xmRepeatStride : 16; // Xt[55:40]
            uint64_t repeatTimes1 : 8;     // Xt[63:56]
        };
    };

    Vreducev2Encoding(std::string dtype, uint8_t src0BlockStride, uint8_t src1Pattern, uint16_t repeatTimes,
        uint16_t src0RepeatStride, uint8_t src1RepeatStride)
        : reserved0(0b0),
          regType(0b1),
          xt(0b00100),
          xm(0b00001),
          xn(0b00010),
          xd(0b00011),
          reserved1(0b10),
          op1(0b1110),
          op0(0b100),
          xnBlockStride(src0BlockStride),
          patternMode(src1Pattern),
          xnRepeatStride(src0RepeatStride),
          xmRepeatStride(src1RepeatStride)
    {
        repeatTimes0 = repeatTimes;
        repeatTimes1 = repeatTimes >> REP_BIT;
        if (dtype == "uint16_t") {
            dataType = 0b0;
        } else {
            dataType = 0b1;
        }
    }
};
} // namespace encoding
} // namespace AscendC
#endif // ASCENDC_ENCODING_DAV_C220_H
