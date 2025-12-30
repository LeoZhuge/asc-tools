/**
* Copyright (c) 2025 Huawei Technologies Co., Ltd.
* This program is free software, you can redistribute it and/or modify it under the terms and conditions of
* CANN Open Software License Agreement Version 2.0 (the "License").
* Please refer to the License for details. You may not use this file except in compliance with the License.
* THIS SOFTWARE IS PROVIDED ON AN "AS IS" BASIS, WITHOUT WARRANTIES OF ANY KIND, EITHER EXPRESS OR IMPLIED,
* INCLUDING BUT NOT LIMITED TO NON-INFRINGEMENT, MERCHANTABILITY, OR FITNESS FOR A PARTICULAR PURPOSE.
* See LICENSE in the root of the software repository for the full text of the License.
*/

/*!
 * \file kernel_operator_mm_debug_common.h
 * \brief
 */

#ifndef KERNEL_OPERATOR_MM_DEBUG_COMMON_H
#define KERNEL_OPERATOR_MM_DEBUG_COMMON_H
#include "kernel_utils.h"
#include "encoding/instr_encoding.h"
#include "model/model_factory.h"
#include "ascendc_log.h"

namespace AscendC {
const std::map<AscendC::Hardware, PVMemScope> SCOPE_MAP {
    { AscendC::Hardware::GM, PVMemScope::OUT },  { AscendC::Hardware::UB, PVMemScope::UB },
    { AscendC::Hardware::L1, PVMemScope::L1 },   { AscendC::Hardware::L0A, PVMemScope::L0A },
    { AscendC::Hardware::L0B, PVMemScope::L0B }, { AscendC::Hardware::L0C, PVMemScope::L0C },
};
const std::map<PVMemScope, uint32_t> LOAD3D_DST0_SCOPE_MAP {
    { PVMemScope::L0A, 0 },
    { PVMemScope::L0B, 1 },
    { PVMemScope::UB, 0 },
};
const std::map<PVMemScope, uint32_t> LOAD3D_DST1_SCOPE_MAP {
    { PVMemScope::L0A, 0 },
    { PVMemScope::L0B, 0 },
    { PVMemScope::UB, 1 },
};

static PVMemScope GetPvMemType(AscendC::Hardware pos)
{
    if (SCOPE_MAP.find(pos) != SCOPE_MAP.end()) {
        return SCOPE_MAP.at(pos);
    }
    return PVMemScope::UB;
}

const std::map<uint32_t, uint32_t> LOAD2DV2_PER_BLOCK_NUM_MAP = {
    { 2, 64 }, // B4
    { 0, 32 }, // B8
    { 1, 16 }, // B16
    { 3, 8 },  // B32
};

inline void CheckLoadImageToLocalParams(const LoadImageToLocalParams& intriParams)
{
    (void)intriParams;
    ASSERT(MAX_LOADIMANG_L1_HORSIZE >= intriParams.horizSize);
    ASSERT(intriParams.horizSize >= MIN_LOADIMANG_L1_HORSIZE);
    ASSERT(MAX_LOADIMANG_L1_VERSIZE >= intriParams.vertSize);
    ASSERT(intriParams.vertSize >= MIN_LOADIMANG_L1_VERSIZE);
    ASSERT(MAX_LOADIMANG_L1_HWSTART >= intriParams.horizStartPos);
    ASSERT(intriParams.horizStartPos >= MIN_LOADIMANG_L1_HWSTART);
    ASSERT(MAX_LOADIMANG_L1_HWSTART >= intriParams.vertStartPos);
    ASSERT(intriParams.vertStartPos >= MIN_LOADIMANG_L1_HWSTART);
    ASSERT(MAX_LOADIMANG_L1_SHORRES >= intriParams.srcHorizSize);
    ASSERT(intriParams.srcHorizSize >= MIN_LOADIMANG_L1_SHORRES);
    ASSERT(intriParams.vertSize >= intriParams.topPadSize);
    ASSERT(intriParams.topPadSize >= MIN_LOADIMANG_L1_PADSIZE);
    ASSERT(intriParams.vertSize >= intriParams.botPadSize);
    ASSERT(intriParams.botPadSize >= MIN_LOADIMANG_L1_PADSIZE);
    ASSERT(intriParams.horizSize >= intriParams.leftPadSize);
    ASSERT(intriParams.leftPadSize >= MIN_LOADIMANG_L1_PADSIZE);
    ASSERT(intriParams.horizSize >= intriParams.rightPadSize);
    ASSERT(intriParams.rightPadSize >= MIN_LOADIMANG_L1_PADSIZE);
}

inline void CheckLoad2dParam(const LoadData2DParams& intriParams)
{
    (void)intriParams;
    ASSERT(MAX_LOAD2D_START_INDEX >= intriParams.startIndex);
    ASSERT(intriParams.startIndex >= MIN_LOAD2D_START_INDEX);
    ASSERT(MAX_REPEAT_TIMES >= intriParams.repeatTimes);
    ASSERT(intriParams.repeatTimes >= MIN_REPEAT_TIMES);
    ASSERT(MAX_16BITS_STRIDE >= intriParams.srcStride);
    ASSERT(MAX_16BITS_STRIDE >= intriParams.dstGap);
    ASSERT(MAX_LOAD2D_SID >= intriParams.sid);
    ASSERT(intriParams.sid >= MIN_LOAD2D_SID);
}

inline void CheckBroadCastParam(const uint8_t blockCount, const uint8_t blockLen)
{
    (void)blockCount;
    (void)blockLen;
    ASSERT(blockCount >= MIN_BLOCK_COUNT);
    ASSERT(blockLen >= MIN_BLOCK_LEN);
}

template <typename T>
void CheckLoad3dV2Param(const LoadData3DParamsV2<T>& intriParams)
{
    (void)intriParams;
    for (int32_t i = 0; i < PAD_SIZE; ++i) {
        ASSERT(MAX_LOAD3D_PAD >= intriParams.padList[i]);
        ASSERT(intriParams.padList[i] >= MIN_LOAD3D_PAD);
    }
    ASSERT(MAX_LOAD3D_L1 >= intriParams.l1H);
    ASSERT(intriParams.l1H >= MIN_LOAD3D_L1);
    ASSERT(MAX_LOAD3D_L1 >= intriParams.l1W);
    ASSERT(intriParams.l1W >= MIN_LOAD3D_L1);
    ASSERT(MAX_LOAD3D_CHANNEL_SIZE >= intriParams.channelSize);
    ASSERT(intriParams.channelSize >= MIN_LOAD3D_CHANNEL_SIZE);
    ASSERT(MAX_LOAD3D_EXTENSION >= intriParams.kExtension);
    ASSERT(intriParams.kExtension >= MIN_LOAD3D_EXTENSION);
    ASSERT(MAX_LOAD3D_EXTENSION >= intriParams.mExtension);
    ASSERT(intriParams.mExtension >= MIN_LOAD3D_EXTENSION);
    ASSERT(MAX_LOAD3D_START_PT >= intriParams.kStartPt);
    ASSERT(intriParams.kStartPt >= MIN_LOAD3D_START_PT);
    ASSERT(MAX_LOAD3D_START_PT >= intriParams.mStartPt);
    ASSERT(intriParams.mStartPt >= MIN_LOAD3D_START_PT);
    ASSERT(MAX_LOAD3D_STRIDE >= intriParams.strideW);
    ASSERT(intriParams.strideW >= MIN_LOAD3D_STRIDE);
    ASSERT(MAX_LOAD3D_STRIDE >= intriParams.strideH);
    ASSERT(intriParams.strideH >= MIN_LOAD3D_STRIDE);
    ASSERT(MAX_LOAD3D_FILTER >= intriParams.filterW);
    ASSERT(intriParams.filterW >= MIN_LOAD3D_FILTER);
    ASSERT(MAX_LOAD3D_FILTER >= intriParams.filterH);
    ASSERT(intriParams.filterH >= MIN_LOAD3D_FILTER);
    ASSERT(MAX_LOAD3D_FILTER >= intriParams.dilationFilterW);
    ASSERT(intriParams.dilationFilterW >= MIN_LOAD3D_DILATION_FILTER);
    ASSERT(MAX_LOAD3D_FILTER >= intriParams.dilationFilterH);
    ASSERT(intriParams.dilationFilterH >= MIN_LOAD3D_DILATION_FILTER);
}

template <typename T> void CheckLoad3dV2Dst(Hardware dstPos)
{
    const PVMemScope dstScope = GetPvMemType(dstPos);
#if defined (__NPU_ARCH__) && ((__NPU_ARCH__ == 3101) || (__NPU_ARCH__ == 5102))
    if ((dstScope == PVMemScope::L0A && ((std::is_same_v<T, fp8_e4m3fn_t>) || (std::is_same_v<T, fp8_e5m2_t>) ||
        (std::is_same_v<T, hifloat8_t>)))) {
        return;
    }
    if ((dstScope == PVMemScope::L0B && ((std::is_same_v<T, fp8_e4m3fn_t>) || (std::is_same_v<T, fp8_e5m2_t>) ||
            (std::is_same_v<T, hifloat8_t>) || (std::is_same_v<T, uint8_t>) || (std::is_same_v<T, int8_t>)))) {
        return;
    }
#endif
#if defined (__NPU_ARCH__) && __NPU_ARCH__ == 3102
    if (dstScope == PVMemScope::L0A &&
        (SupportType<T, int4b_t, uint8_t, int8_t, half, uint16_t, int16_t>())) {
        ASSERT(true);
    } else if (dstScope == PVMemScope::L0B &&
        (SupportType<T, half, int16_t, uint16_t>())) {
        ASSERT(true);
    } else {
        ASSERT(false && "dst scope unsupported this data type");
    }
#else
    if (dstScope == PVMemScope::L0A &&
        (SupportType<T, uint32_t, int32_t, float, half, uint8_t, int8_t, bfloat16_t, int4b_t>())) {
        ASSERT(true);
    } else if (dstScope == PVMemScope::L0B &&
        (SupportType<T, uint32_t, int32_t, float, half, bfloat16_t>())) {
        ASSERT(true);
    } else {
        ASSERT(false && "dst scope unsupported this data type");
    }
#endif
}

enum class MMADDataType {
    U8 = 0b0000,
    S8 = 0b0001,
    F16_TO_F16 = 0b0010,
    F16_TO_F32 = 0b0011,
    F16U2 = 0b0100,
    U8S8 = 0b0101,
    S4 = 0b0110,
    B8U2 = 0b0111,
    S16S8 = 0b1000,
    BF162F32 = 0b1001,
    F322F32 = 0b1010,
    E4M3E4M3 = 0b1100,
    E4M3E5M2 = 0b1101,
    E5M2E4M3 = 0b1110,
    E5M2E5M2 = 0b1111,
};

enum class DecompMode {
    DEFAULT = 0,
    S2S8 = 1,
    S2S4 = 3,
    S4S8 = 7,
};

// m510
enum class MMADDataTypeM510 {
    S8 = 0b00001,
    S4 = 0b00110,
    S16S8 = 0b01000,
    E4M3E4M3 = 0b01100,
    S8S4 = 0b01011,
    F16S8 = 0b10000,
    FP16_TO_S32 = 0b10001,
    S16S16 = 0b10010,
    E4M3S8 = 0b10011,
    E4M3S4 = 0b10100,
};

enum class MmadMxDataType {
    E1M2E1M2 = 0b000,
    E1M2E2M1 = 0b001,
    E2M1E1M2 = 0b010,
    E2M1E2M1 = 0b011,
    E4M3E4M3 = 0b100,
    E4M3E5M2 = 0b101,
    E5M2E4M3 = 0b110,
    E5M2E5M2 = 0b111,
};

template <typename DstT, typename Src0T, typename Src1T>
MMADDataType InferMmadDtype()
{
    MMADDataType dataType;
    if constexpr (SupportType<Tuple<DstT, Src0T, Src1T>, Tuple<int32_t, uint8_t, uint8_t>>()) {
        dataType = MMADDataType::U8;
    } else if constexpr (SupportType<Tuple<DstT, Src0T, Src1T>, Tuple<int32_t, int8_t, int8_t>>()) {
        dataType = MMADDataType::S8;
    } else if constexpr (SupportType<Tuple<DstT, Src0T, Src1T>, Tuple<int32_t, uint8_t, int8_t>>()) {
        dataType = MMADDataType::U8S8;
    } else if constexpr (SupportType<Tuple<DstT, Src0T, Src1T>, Tuple<half, half, half>>()) {
        dataType = MMADDataType::F16_TO_F16;
    } else if constexpr (SupportType<Tuple<DstT, Src0T, Src1T>, Tuple<float, half, half>>()) {
        dataType = MMADDataType::F16_TO_F32;
    } else if constexpr (SupportType<Tuple<DstT, Src0T, Src1T>, Tuple<uint32_t, uint8_t, uint8_t>>()) {
        dataType = MMADDataType::U8;
    } else if constexpr (SupportType<Tuple<DstT, Src0T, Src1T>, Tuple<float, float, float>>()) {
        dataType = MMADDataType::F322F32;
    } else if (SupportType<Tuple<DstT, Src0T, Src1T>, Tuple<float, bfloat16_t, bfloat16_t>>()) {
        dataType = MMADDataType::BF162F32;
    } else if (SupportType<Tuple<DstT, Src0T, Src1T>, Tuple<float, fp8_e4m3fn_t, fp8_e4m3fn_t>>() ||
               SupportType<Tuple<DstT, Src0T, Src1T>, Tuple<float, hifloat8_t, hifloat8_t>>()) {
        dataType = MMADDataType::E4M3E4M3;
    } else if (SupportType<Tuple<DstT, Src0T, Src1T>, Tuple<float, fp8_e4m3fn_t, fp8_e5m2_t>>()) {
        dataType = MMADDataType::E4M3E5M2;
    } else if (SupportType<Tuple<DstT, Src0T, Src1T>, Tuple<float, fp8_e5m2_t, fp8_e4m3fn_t>>()) {
        dataType = MMADDataType::E5M2E4M3;
    } else if (SupportType<Tuple<DstT, Src0T, Src1T>, Tuple<float, fp8_e5m2_t, fp8_e5m2_t>>()) {
        dataType = MMADDataType::E5M2E5M2;
    } else {
        ASSERT(false && "Unsupported dataType for Mmad.");
    }
    return dataType;
}

template <typename DstT, typename Src0T, typename Src1T>
MMADDataTypeM510 InferMmadDtypeM510()
{
    MMADDataTypeM510 dataType;
    if constexpr (SupportType<Tuple<DstT, Src0T, Src1T>, Tuple<int32_t, int8_t, int8_t>>()) {
        dataType = MMADDataTypeM510::S8;
    } else if constexpr (SupportType<Tuple<DstT, Src0T, Src1T>, Tuple<int32_t, int16_t, int8_t>>()) {
        dataType = MMADDataTypeM510::S16S8;
    } else if constexpr (SupportType<Tuple<DstT, Src0T, Src1T>, Tuple<int32_t, int8_t, int4b_t>>()) {
        dataType = MMADDataTypeM510::S8S4;
    } else if constexpr (SupportType<Tuple<DstT, Src0T, Src1T>, Tuple<int32_t, int16_t, int16_t>>()) {
        dataType = MMADDataTypeM510::S16S16;
    } else if constexpr (SupportType<Tuple<DstT, Src0T, Src1T>, Tuple<int32_t, int4b_t, int4b_t>>()) {
        dataType = MMADDataTypeM510::S4;
    } else if constexpr (SupportType<Tuple<DstT, Src0T, Src1T>, Tuple<int32_t, half, half>>()) {
        dataType = MMADDataTypeM510::FP16_TO_S32;
    } else {
        ASSERT(false && "Unsupported dataType for Mmad in M510.");
    }
    return dataType;
}

enum class BRCDstIDType {
    L0C16 = 0,
    L0C32 = 1,
};

enum class DataType {
    B8 = 0,
    F16 = 1,
    B4 = 2,
    B32 = 3,
};

template <typename T>
DataType InferDataType()
{
    DataType dataType;
#if defined (__NPU_ARCH__) && ((__NPU_ARCH__ == 3101) || (__NPU_ARCH__ == 5102))
    if constexpr (SupportType<T, fp8_e4m3fn_t, fp8_e5m2_t, hifloat8_t>()) {
        return DataType::B8;
    }
#endif
    if constexpr (SupportType<T, half, uint16_t, int16_t, bfloat16_t>()) {
        dataType = DataType::F16;
    } else if constexpr (SupportType<T, uint8_t, int8_t>()) {
        dataType = DataType::B8;
    } else if constexpr (SupportType<T, int4b_t>()) {
        dataType = DataType::B4;
    } else if constexpr (SupportType<T, uint32_t, int32_t, float>()) {
        dataType = DataType::B32;
    } else {
        ASSERT(false && "Unsupported dataType.");
    }
    return dataType;
}

enum class LoadImageDataType {
    S8 = 0,
    U8 = 1,
    F16 = 2,
};

enum class Load2dv1AddrCalMode {
    INCR = 0,
    DECR = 1,
};

template <typename T> struct UnaryPvParams {
    __aicore__ UnaryPvParams() {}

    __aicore__ UnaryPvParams(const int32_t dstLenIn, const int32_t srcLenIn, const PVMemScope dstScopeIn,
        const PVMemScope srcScopeIn, const T dstTypeIn, const T srcTypeIn, const int64_t readMemAddrIn,
        const int64_t writeMemAddrIn, const uint64_t iMASK0In, const uint64_t iMASK1In)
        : dstLen(dstLenIn),
          srcLen(srcLenIn),
          dstScope(dstScopeIn),
          srcScope(srcScopeIn),
          dstType(dstTypeIn),
          srcType(srcTypeIn),
          readMemAddr(readMemAddrIn),
          writeMemAddr(writeMemAddrIn),
          iMASK0(iMASK0In),
          iMASK1(iMASK1In)
    {}

    int32_t dstLen = 0;
    int32_t srcLen = 0;
    PVMemScope dstScope = PVMemScope::UB;
    PVMemScope srcScope = PVMemScope::UB;
    T dstType = (T)(0);
    T srcType = (T)(0);
    int64_t readMemAddr = 0;
    int64_t writeMemAddr = 0;
    uint64_t iMASK0 = UINT64_MAX;
    uint64_t iMASK1 = UINT64_MAX;
};

template <typename T> struct BinaryPvParams {
    __aicore__ BinaryPvParams() {}

    __aicore__ BinaryPvParams(const int32_t dstLenIn, const int32_t src0LenIn, const int32_t src1LenIn,
        const PVMemScope dstScopeIn, const PVMemScope src0ScopeIn, const PVMemScope src1ScopeIn, const T dstTypeIn,
        const T src0TypeIn, const T src1TypeIn, const int64_t readMem0AddrIn, const int64_t readMem1AddrIn,
        const int64_t writeMemAddrIn, const uint64_t iMASK0In, const uint64_t iMASK1In)
        : dstLen(dstLenIn),
          src0Len(src0LenIn),
          src1Len(src1LenIn),
          dstScope(dstScopeIn),
          src0Scope(src0ScopeIn),
          src1Scope(src1ScopeIn),
          dstType(dstTypeIn),
          src0Type(src0TypeIn),
          src1Type(src1TypeIn),
          readMem0Addr(readMem0AddrIn),
          readMem1Addr(readMem1AddrIn),
          writeMemAddr(writeMemAddrIn),
          iMASK0(iMASK0In),
          iMASK1(iMASK1In)
    {}

    int32_t dstLen = 0;
    int32_t src0Len = 0;
    int32_t src1Len = 0;
    PVMemScope dstScope = PVMemScope::UB;
    PVMemScope src0Scope = PVMemScope::UB;
    PVMemScope src1Scope = PVMemScope::UB;
    T dstType = static_cast<T>(0);
    T src0Type = static_cast<T>(0);
    T src1Type = static_cast<T>(0);
    int64_t readMem0Addr = 0;
    int64_t readMem1Addr = 0;
    int64_t writeMemAddr = 0;
    uint64_t iMASK0 = UINT64_MAX;
    uint64_t iMASK1 = UINT64_MAX;
};

constexpr int32_t B4_FRACT_NUM = 4;
constexpr int32_t B8_FRACT_NUM = 2;
constexpr int32_t B32_FRACT_NUM = 2;
constexpr int32_t THREE_CHANNELS = 3;
constexpr int32_t FOUR_CHANNELS = 4;
} // namespace AscendC
#endif