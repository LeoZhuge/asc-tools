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
 * \file kernel_operator_reg_base_vec_binary_debug.cpp
 * \brief
 */
#include "kernel_utils.h"
#include "encoding/instr_encoding.h"
#include "model/model_factory.h"
#include "ascendc_log.h"

namespace AscendC {
constexpr uint32_t RANDOM_SREG_INDEX = 70;

template <typename T1, typename T2, typename T3>
void ReduceMergingCompute(const std::string& intrName, const std::string& dataType, T1& dst,
    T1 src0, T2 src1, T3 pregIndex);

template <typename T1, typename T2, typename T3, typename Mode>
void BinaryCompute(const std::string& intrName, const std::string& dataType,
    T1& dst, T1 src0, T2 src1, T3 pregIndex, Mode mode)
{
#if defined (__NPU_ARCH__) && ((__NPU_ARCH__ == 3101) || (__NPU_ARCH__ == 5102) || (__NPU_ARCH__ == 3113))
    // Only support ReduceSum and ReduceMax currently;
    if ((intrName == "vadd" || intrName == "vmax") &&
#if (__NPU_ARCH__ == 3113)
        (std::is_same<Mode, int32_t>::value && mode == 1)) {
#else
        (std::is_same<Mode, Literal>::value && mode == MODE_MERGING)) {
#endif
        ReduceMergingCompute<T1, T2, T3>(intrName, dataType, dst, src0, src1, pregIndex);
        return;
    }
#endif
    (void)(mode);
    ModelFactory& modelFactory = ModelFactory::Instance();
    std::string dtype = dataType.substr(7);
    uint32_t dstIndex = 0;
    uint32_t src0Index = 1; // random vreg index
    uint32_t src1Index = 2; // random vreg index
    uint32_t pgIndex = 0; // random preg index
    std::vector<uint8_t>& pregBuffer = modelFactory.GetPreg(pregIndex);

    ArchiRegPairList vRegLists = {
        {dstIndex, reinterpret_cast<uint8_t*>(dst.data())},
        {src0Index, reinterpret_cast<uint8_t*>(src0.data())},
        {src1Index, reinterpret_cast<uint8_t*>(src1.data())},
    };
    ArchiRegPairList pRegLists = {
        {pgIndex, reinterpret_cast<uint8_t*>(pregBuffer.data())},
    };
    modelFactory.SetArchiRegisters(RecRegType::VREG, vRegLists);
    modelFactory.SetArchiRegisters(RecRegType::PREG, pRegLists);

    encoding::VecBinaryEncoding encoding(intrName, dtype, dstIndex, src0Index, src1Index, pgIndex);

    modelFactory.Run({encoding.instrValue}, 1);
    ArchiRegPairList resRegLists = {
        {dstIndex, reinterpret_cast<uint8_t*>(dst.data())},
    };
    modelFactory.GetArchiRegisters(RecRegType::VREG, resRegLists);
}

#if defined (__NPU_ARCH__) && ((__NPU_ARCH__ == 3101) || (__NPU_ARCH__ == 5102) || (__NPU_ARCH__ == 3113))
template <typename T1, typename T2>
void SelCompute(const std::string& intrName, const std::string& dataType,
    T1& dst, T1 src0, T1 src1, T2 pregIndex)
{
    ModelFactory& modelFactory = ModelFactory::Instance();
    std::string dtype = dataType.substr(7);
    uint32_t dstIndex = 0;
    uint32_t src0Index = 1;
    uint32_t src1Index = 2;
    uint32_t pgIndex = 0;
    std::vector<uint8_t>& pregBuffer = modelFactory.GetPreg(pregIndex);

    ArchiRegPairList vRegLists = {
        {dstIndex, reinterpret_cast<uint8_t*>(dst.data())},
        {src0Index, reinterpret_cast<uint8_t*>(src0.data())},
        {src1Index, reinterpret_cast<uint8_t*>(src1.data())},
    };
    ArchiRegPairList pRegLists = {
        {pgIndex, reinterpret_cast<uint8_t*>(pregBuffer.data())},
    };
    modelFactory.SetArchiRegisters(RecRegType::VREG, vRegLists);
    modelFactory.SetArchiRegisters(RecRegType::PREG, pRegLists);
    encoding::VecSelEncoding encoding(intrName, dtype, dstIndex, src0Index, src1Index, pgIndex);
    modelFactory.Run({encoding.instrValue}, 1);

    ArchiRegPairList resRegLists = {
        {dstIndex, reinterpret_cast<uint8_t*>(dst.data())},
    };
    modelFactory.GetArchiRegisters(RecRegType::VREG, resRegLists);
}

// Mock merging mode
template <typename T1, typename T2, typename T3>
void ReduceMergingCompute(const std::string& intrName, const std::string& dataType,
    T1& dst, T1 src0, T2 src1, T3 pregIndex)
{
    T1 tmpReg;
    // Step1: Vadd/Vmax writes data into tmpReg
    BinaryCompute<T1, T2, T3>(intrName, dataType, tmpReg, src0, src1, pregIndex, MODE_ZEROING);
    // Step2: Vsel data from tmpReg and orginal dst
    SelCompute<T1, T3>(intrName, dataType, dst, tmpReg, dst, pregIndex);
}
#endif

template <typename T1, typename T2, typename T3, typename Mode>
void ExpBinaryCompute(const std::string& intrName, const std::string& dataType,
    T1& dst, T2 src0, T2 src1, T3 pregIndex, Mode mode)
{
    ModelFactory& modelFactory = ModelFactory::Instance();
    std::string dtype = dataType.substr(7);
    std::string fdtype = dtype + "_" + std::to_string(mode);

    if (intrName == "vexpdif" && sizeof(T1) == sizeof(float) && sizeof(T2) == sizeof(half)) {
        fdtype = "fmix_" + std::to_string(mode);
    }

    uint32_t dstIndex = 0;
    uint32_t src0Index = 1; // random vreg index
    uint32_t src1Index = 2; // random vreg index
    uint32_t pgIndex = 0; // random preg index
    std::vector<uint8_t>& pregBuffer = modelFactory.GetPreg(pregIndex);

    ArchiRegPairList vRegLists = {
        {dstIndex, reinterpret_cast<uint8_t*>(dst.data())},
        {src0Index, reinterpret_cast<uint8_t*>(src0.data())},
        {src1Index, reinterpret_cast<uint8_t*>(src1.data())},
    };
    ArchiRegPairList pRegLists = {
        {pgIndex, reinterpret_cast<uint8_t*>(pregBuffer.data())},
    };
    modelFactory.SetArchiRegisters(RecRegType::VREG, vRegLists);
    modelFactory.SetArchiRegisters(RecRegType::PREG, pRegLists);

    encoding::VecBinaryEncoding encoding(intrName, fdtype, dstIndex, src0Index, src1Index, pgIndex);

    modelFactory.Run({encoding.instrValue}, 1);
    ArchiRegPairList resRegLists = {
        {dstIndex, reinterpret_cast<uint8_t*>(dst.data())},
    };
    modelFactory.GetArchiRegisters(RecRegType::VREG, resRegLists);
}

#define REGISTER_VEC_BINARY(INTRI, TYPE, TYPE1)                                  \
    void INTRI(TYPE& dst, TYPE src0, TYPE src1, TYPE1 preg, Literal mode)        \
    {                                                                            \
        ASCENDC_LOG(ASCENDC_LOG_DEBUG,                                           \
            "%s((%s)dst, (%s)src0, (%s)src1, (%s)preg);",                        \
            __func__, #TYPE, #TYPE, #TYPE, #TYPE1);                              \
        BinaryCompute<TYPE, TYPE, TYPE1>(#INTRI, #TYPE, dst, src0, src1, preg, mode);  \
    }                                                                            \
    void INTRI(TYPE& dst, TYPE src0, TYPE src1, TYPE1 preg, int32_t mode)        \
    {                                                                            \
        ASCENDC_LOG(ASCENDC_LOG_DEBUG,                                           \
            "%s((%s)dst, (%s)src0, (%s)src1, (%s)preg);",                        \
            __func__, #TYPE, #TYPE, #TYPE, #TYPE1);                              \
        BinaryCompute<TYPE, TYPE, TYPE1>(#INTRI, #TYPE, dst, src0, src1, preg, mode);  \
    }

#define REGISTER_VEC_BINARY_SHIFT(INTRI, TYPE, TYPE1, TYPE2)                     \
    void INTRI(TYPE& dst, TYPE src0, TYPE1 src1, TYPE2 preg, Literal mode)       \
    {                                                                            \
        ASCENDC_LOG(ASCENDC_LOG_DEBUG,                                           \
            "%s((%s)dst, (%s)src0, (%s)src1, (%s)preg);",                        \
            __func__, #TYPE, #TYPE, #TYPE1, #TYPE2);                              \
        BinaryCompute<TYPE, TYPE1, TYPE2>(#INTRI, #TYPE, dst, src0, src1, preg, mode);  \
    }                                                                            \
    void INTRI(TYPE& dst, TYPE src0, TYPE1 src1, TYPE2 preg, int32_t mode)       \
    {                                                                            \
        ASCENDC_LOG(ASCENDC_LOG_DEBUG,                                           \
            "%s((%s)dst, (%s)src0, (%s)src1, (%s)preg);",                        \
            __func__, #TYPE, #TYPE, #TYPE1, #TYPE2);                             \
        BinaryCompute<TYPE, TYPE1, TYPE2>(#INTRI, #TYPE, dst, src0, src1, preg, mode);  \
    }

REGISTER_VEC_BINARY(vadd, vector_s8, vector_bool);
REGISTER_VEC_BINARY(vadd, vector_u8, vector_bool);
REGISTER_VEC_BINARY(vadd, vector_f16, vector_bool);
REGISTER_VEC_BINARY(vadd, vector_f32, vector_bool);
REGISTER_VEC_BINARY(vadd, vector_s16, vector_bool);
REGISTER_VEC_BINARY(vadd, vector_s32, vector_bool);
REGISTER_VEC_BINARY(vadd, vector_u16, vector_bool);
REGISTER_VEC_BINARY(vadd, vector_u32, vector_bool);
REGISTER_VEC_BINARY(vadd, vector_bf16, vector_bool);

REGISTER_VEC_BINARY(vsub, vector_s8, vector_bool);
REGISTER_VEC_BINARY(vsub, vector_u8, vector_bool);
REGISTER_VEC_BINARY(vsub, vector_f16, vector_bool);
REGISTER_VEC_BINARY(vsub, vector_f32, vector_bool);
REGISTER_VEC_BINARY(vsub, vector_s16, vector_bool);
REGISTER_VEC_BINARY(vsub, vector_s32, vector_bool);
REGISTER_VEC_BINARY(vsub, vector_u16, vector_bool);
REGISTER_VEC_BINARY(vsub, vector_u32, vector_bool);
REGISTER_VEC_BINARY(vsub, vector_bf16, vector_bool);

REGISTER_VEC_BINARY(vmax, vector_s8, vector_bool);
REGISTER_VEC_BINARY(vmax, vector_u8, vector_bool);
REGISTER_VEC_BINARY(vmax, vector_f16, vector_bool);
REGISTER_VEC_BINARY(vmax, vector_f32, vector_bool);
REGISTER_VEC_BINARY(vmax, vector_s16, vector_bool);
REGISTER_VEC_BINARY(vmax, vector_s32, vector_bool);
REGISTER_VEC_BINARY(vmax, vector_u16, vector_bool);
REGISTER_VEC_BINARY(vmax, vector_u32, vector_bool);
REGISTER_VEC_BINARY(vmax, vector_bf16, vector_bool);

REGISTER_VEC_BINARY(vmin, vector_s8, vector_bool);
REGISTER_VEC_BINARY(vmin, vector_u8, vector_bool);
REGISTER_VEC_BINARY(vmin, vector_f16, vector_bool);
REGISTER_VEC_BINARY(vmin, vector_f32, vector_bool);
REGISTER_VEC_BINARY(vmin, vector_s16, vector_bool);
REGISTER_VEC_BINARY(vmin, vector_s32, vector_bool);
REGISTER_VEC_BINARY(vmin, vector_u16, vector_bool);
REGISTER_VEC_BINARY(vmin, vector_u32, vector_bool);
REGISTER_VEC_BINARY(vmin, vector_bf16, vector_bool);

REGISTER_VEC_BINARY(vand, vector_s8, vector_bool);
REGISTER_VEC_BINARY(vand, vector_u8, vector_bool);
REGISTER_VEC_BINARY(vand, vector_f16, vector_bool);
REGISTER_VEC_BINARY(vand, vector_f32, vector_bool);
REGISTER_VEC_BINARY(vand, vector_s16, vector_bool);
REGISTER_VEC_BINARY(vand, vector_s32, vector_bool);
REGISTER_VEC_BINARY(vand, vector_u16, vector_bool);
REGISTER_VEC_BINARY(vand, vector_u32, vector_bool);

REGISTER_VEC_BINARY(vor, vector_s8, vector_bool);
REGISTER_VEC_BINARY(vor, vector_u8, vector_bool);
REGISTER_VEC_BINARY(vor, vector_f16, vector_bool);
REGISTER_VEC_BINARY(vor, vector_f32, vector_bool);
REGISTER_VEC_BINARY(vor, vector_s16, vector_bool);
REGISTER_VEC_BINARY(vor, vector_s32, vector_bool);
REGISTER_VEC_BINARY(vor, vector_u16, vector_bool);
REGISTER_VEC_BINARY(vor, vector_u32, vector_bool);

REGISTER_VEC_BINARY(vdiv, vector_f16, vector_bool);
REGISTER_VEC_BINARY(vdiv, vector_f32, vector_bool);
REGISTER_VEC_BINARY(vdiv, vector_s16, vector_bool);
REGISTER_VEC_BINARY(vdiv, vector_s32, vector_bool);
REGISTER_VEC_BINARY(vdiv, vector_u16, vector_bool);
REGISTER_VEC_BINARY(vdiv, vector_u32, vector_bool);

REGISTER_VEC_BINARY(vmul, vector_f16, vector_bool);
REGISTER_VEC_BINARY(vmul, vector_f32, vector_bool);
REGISTER_VEC_BINARY(vmul, vector_s16, vector_bool);
REGISTER_VEC_BINARY(vmul, vector_s32, vector_bool);
REGISTER_VEC_BINARY(vmul, vector_u16, vector_bool);
REGISTER_VEC_BINARY(vmul, vector_u32, vector_bool);
REGISTER_VEC_BINARY(vmul, vector_bf16, vector_bool);

REGISTER_VEC_BINARY(vprelu, vector_f16, vector_bool);
REGISTER_VEC_BINARY(vprelu, vector_f32, vector_bool);

REGISTER_VEC_BINARY(vmula, vector_u16, vector_bool);
REGISTER_VEC_BINARY(vmula, vector_s16, vector_bool);
REGISTER_VEC_BINARY(vmula, vector_u32, vector_bool);
REGISTER_VEC_BINARY(vmula, vector_s32, vector_bool);
REGISTER_VEC_BINARY(vmula, vector_f16, vector_bool);
REGISTER_VEC_BINARY(vmula, vector_f32, vector_bool);
REGISTER_VEC_BINARY(vmula, vector_bf16, vector_bool);

REGISTER_VEC_BINARY(vmadd, vector_f16, vector_bool);
REGISTER_VEC_BINARY(vmadd, vector_f32, vector_bool);
REGISTER_VEC_BINARY(vmadd, vector_bf16, vector_bool);

REGISTER_VEC_BINARY(vabsdif, vector_f32, vector_bool);
REGISTER_VEC_BINARY(vabsdif, vector_f16, vector_bool);

#if defined (__NPU_ARCH__) && ((__NPU_ARCH__ == 3101) || (__NPU_ARCH__ == 5102))
void vexpdif(vector_f32& dst, vector_f32 src0, vector_f32 src1, vector_bool preg, int32_t partMode)
{
    ASCENDC_LOG(ASCENDC_LOG_DEBUG,
        "%s((%s)dst, (%s)src0, (%s)src1, (%s)preg);",
        __func__, "vector_f32", "vector_f32", "vector_f32", "vector_bool");
    ExpBinaryCompute<vector_f32, vector_f32, vector_bool>("vexpdif", "vector_f32", dst, src0, src1, preg, partMode);
}

void vexpdif(vector_f32& dst, vector_f16 src0, vector_f16 src1, vector_bool preg, int32_t partMode)
{
    ASCENDC_LOG(ASCENDC_LOG_DEBUG,
        "%s((%s)dst, (%s)src0, (%s)src1, (%s)preg);",
        __func__, "vector_f32", "vector_f16", "vector_f16", "vector_bool");
    ExpBinaryCompute<vector_f32, vector_f16, vector_bool>("vexpdif", "vector_f16", dst, src0, src1, preg, partMode);
}

#if defined (__NPU_ARCH__) && ((__NPU_ARCH__ == 5102))
void vexpdif(vector_f16& dst, vector_f16 src0, vector_f16 src1, vector_bool preg, int32_t partMode)
{
    ASCENDC_LOG(ASCENDC_LOG_DEBUG,
        "%s((%s)dst, (%s)src0, (%s)src1, (%s)preg);",
        __func__, "vector_f16", "vector_f16", "vector_f16", "vector_bool");
    ExpBinaryCompute<vector_f16, vector_f16, vector_bool>("vexpdif", "vector_f16", dst, src0, src1, preg, partMode);
}
#endif
#endif

REGISTER_VEC_BINARY_SHIFT(vshl, vector_u8, vector_s8, vector_bool);
REGISTER_VEC_BINARY_SHIFT(vshl, vector_s8, vector_s8, vector_bool);
REGISTER_VEC_BINARY_SHIFT(vshl, vector_u16, vector_s16, vector_bool);
REGISTER_VEC_BINARY_SHIFT(vshl, vector_s16, vector_s16, vector_bool);
REGISTER_VEC_BINARY_SHIFT(vshl, vector_u32, vector_s32, vector_bool);
REGISTER_VEC_BINARY_SHIFT(vshl, vector_s32, vector_s32, vector_bool);

REGISTER_VEC_BINARY_SHIFT(vshr, vector_u8, vector_s8, vector_bool);
REGISTER_VEC_BINARY_SHIFT(vshr, vector_s8, vector_s8, vector_bool);
REGISTER_VEC_BINARY_SHIFT(vshr, vector_u16, vector_s16, vector_bool);
REGISTER_VEC_BINARY_SHIFT(vshr, vector_s16, vector_s16, vector_bool);
REGISTER_VEC_BINARY_SHIFT(vshr, vector_u32, vector_s32, vector_bool);
REGISTER_VEC_BINARY_SHIFT(vshr, vector_s32, vector_s32, vector_bool);

template <typename T1, typename T2>
void BinaryVxorCompute(const std::string &intrName, const std::string &dataType, T1 &dst, T1 src0, T1 src1,
    T2 pregIndex)
{
    ModelFactory &modelFactory = ModelFactory::Instance();
    std::string dtype = dataType.substr(7);
    uint32_t dstIndex = 0;
    uint32_t src0Index = 1; // random vreg index
    uint32_t src1Index = 2; // random vreg index
    uint32_t pgIndex = 0;   // random preg index
    std::vector<uint8_t> &pregBuffer = modelFactory.GetPreg(pregIndex);

    ArchiRegPairList vRegLists = {
        { dstIndex, reinterpret_cast<uint8_t *>(dst.data()) },
        { src0Index, reinterpret_cast<uint8_t *>(src0.data()) },
        { src1Index, reinterpret_cast<uint8_t *>(src1.data()) },
    };
    ArchiRegPairList pRegLists = {
        { pgIndex, reinterpret_cast<uint8_t *>(pregBuffer.data()) },
    };
    modelFactory.SetArchiRegisters(RecRegType::VREG, vRegLists);
    modelFactory.SetArchiRegisters(RecRegType::PREG, pRegLists);

    encoding::VecBinaryEncoding encoding(intrName, dtype, dstIndex, src0Index, src1Index, pgIndex);

    modelFactory.Run({ encoding.instrValue }, 1);
    ArchiRegPairList resRegLists = {
        { dstIndex, reinterpret_cast<uint8_t *>(dst.data()) },
    };
    modelFactory.GetArchiRegisters(RecRegType::VREG, resRegLists);
}

#define REGISTER_VEC_VXOR_BINARY(INTRI, TYPE, TYPE1)                                                                \
    void INTRI(TYPE &dst, TYPE src0, TYPE src1, TYPE1 preg)                                                         \
    {                                                                                                               \
        ASCENDC_LOG(ASCENDC_LOG_DEBUG, "%s((%s)dst, (%s)src0, (%s)src1, (%s)preg);", __func__, #TYPE, #TYPE, #TYPE, \
            #TYPE1);                                                                                                \
        BinaryVxorCompute<TYPE, TYPE1>(#INTRI, #TYPE, dst, src0, src1, preg);                                       \
    }                                                                                                               \
    void INTRI(TYPE &dst, TYPE src0, TYPE src1, TYPE1 preg, int32_t mode)                                           \
    {                                                                                                               \
        (void)mode;                                                                                                 \
        BinaryVxorCompute<TYPE, TYPE1>(#INTRI, #TYPE, dst, src0, src1, preg);                                       \
    }

REGISTER_VEC_VXOR_BINARY(vxor, vector_u32, vector_bool);
REGISTER_VEC_VXOR_BINARY(vxor, vector_s32, vector_bool);
REGISTER_VEC_VXOR_BINARY(vxor, vector_u16, vector_bool);
REGISTER_VEC_VXOR_BINARY(vxor, vector_s16, vector_bool);
REGISTER_VEC_VXOR_BINARY(vxor, vector_u8, vector_bool);
REGISTER_VEC_VXOR_BINARY(vxor, vector_s8, vector_bool);

#if defined (__NPU_ARCH__) && ((__NPU_ARCH__ == 3003) || (__NPU_ARCH__ == 3103) || (__NPU_ARCH__ == 3113))
template <typename T>
void VslideCompute(const std::string& intrName, const std::string& dataType,
    T& dst0, T src0, T src1, int16_t slideAmount)
{
    ModelFactory& modelFactory = ModelFactory::Instance();
    std::string dtype = dataType.substr(7);
    uint32_t dst0Index = 0;
    uint32_t src0Index = 1; // random vreg index
    uint32_t src1Index = 2; // random vreg index
    uint32_t smIndex = 70;
    ArchiRegPairList vRegLists = {
        {dst0Index, reinterpret_cast<uint8_t*>(dst0.data())},
        {src0Index, reinterpret_cast<uint8_t*>(src0.data())},
        {src1Index, reinterpret_cast<uint8_t*>(src1.data())},
    };
    uint64_t slideAmountValue = static_cast<uint64_t>(slideAmount);
    ArchiRegPairList sRegLists = {
        {smIndex, reinterpret_cast<uint8_t *>(&slideAmountValue) },
    };
    modelFactory.SetArchiRegisters(RecRegType::VREG, vRegLists);
    modelFactory.SetArchiRegisters(RecRegType::SREG, sRegLists);

    encoding::VecSlideEncoding encoding(intrName, dtype, dst0Index, src0Index, smIndex);

    modelFactory.Run({encoding.instrValue}, 1);
    ArchiRegPairList resRegLists = {
        {dst0Index, reinterpret_cast<uint8_t*>(dst0.data())},
    };

    modelFactory.GetArchiRegisters(RecRegType::VREG, resRegLists);
}

#define REGISTER_VSLIDE(INTRI, TYPE)                                    \
    void INTRI(TYPE& dst0, TYPE src0, TYPE src1, int16_t slideAmount)            \
    {                                                                   \
        ASCENDC_LOG(ASCENDC_LOG_DEBUG,                                  \
            "%s((%s)dst0, (%s)src0, (%s)src1;",               \
            __func__, #TYPE, #TYPE, #TYPE);                   \
        VslideCompute<TYPE>(#INTRI, #TYPE, dst0, src0, src1, slideAmount);     \
    }

REGISTER_VSLIDE(vslide, vector_u8);
REGISTER_VSLIDE(vslide, vector_s8);
REGISTER_VSLIDE(vslide, vector_f16);
REGISTER_VSLIDE(vslide, vector_s16);
REGISTER_VSLIDE(vslide, vector_u16);
REGISTER_VSLIDE(vslide, vector_f32);
REGISTER_VSLIDE(vslide, vector_s32);
REGISTER_VSLIDE(vslide, vector_u32);
#endif

#if defined (__NPU_ARCH__) && ((__NPU_ARCH__ == 3101) || (__NPU_ARCH__ == 5102))
template <typename T1, typename T2>
void BinaryVmullCompute(const std::string &intrName, const std::string &dataType, T1 &dst0, T1 &dst1, T1 src0, T1 src1,
    T2 pregIndex)
{
    ModelFactory &modelFactory = ModelFactory::Instance();
    std::string dtype = dataType.substr(7);
    uint32_t dst0Index = 0;
    uint32_t dst1Index = 1;
    uint32_t src0Index = 1; // random vreg index
    uint32_t src1Index = 2; // random vreg index
    uint32_t pgIndex = 0;   // random preg index
    std::vector<uint8_t> &pregBuffer = modelFactory.GetPreg(pregIndex);

    ArchiRegPairList vRegLists = {
        { dst0Index, reinterpret_cast<uint8_t *>(dst0.data()) },
        { src0Index, reinterpret_cast<uint8_t *>(src0.data()) },
        { src1Index, reinterpret_cast<uint8_t *>(src1.data()) },
    };
    ArchiRegPairList pRegLists = {
        { pgIndex, reinterpret_cast<uint8_t *>(pregBuffer.data()) },
    };
    modelFactory.SetArchiRegisters(RecRegType::VREG, vRegLists);
    modelFactory.SetArchiRegisters(RecRegType::PREG, pRegLists);

    encoding::VecBinaryEncoding encoding(intrName, dtype, dst0Index, src0Index, src1Index, pgIndex);

    modelFactory.Run({ encoding.instrValue }, 1);
    ArchiRegPairList resRegLists = {
        { dst0Index, reinterpret_cast<uint8_t *>(dst0.data()) },
        { dst1Index, reinterpret_cast<uint8_t *>(dst1.data()) },
    };
    modelFactory.GetArchiRegisters(RecRegType::VREG, resRegLists);
}

#define REGISTER_VMULL_BINARY(INTRI, TYPE, TYPE1)                                     \
    void INTRI(TYPE &dst0, TYPE &dst1, TYPE src0, TYPE src1, TYPE1 preg)              \
    {                                                                                 \
        BinaryVmullCompute<TYPE, TYPE1>(#INTRI, #TYPE, dst0, dst1, src0, src1, preg); \
    }

REGISTER_VMULL_BINARY(vmull, vector_u32, vector_bool);
REGISTER_VMULL_BINARY(vmull, vector_s32, vector_bool);

template <typename T1>
void BinaryCarryCompute(const std::string &intrName, vector_bool &dstPdIndex, T1 &dst, T1 src0, T1 src1,
    vector_bool pregIndex)
{
    ModelFactory &modelFactory = ModelFactory::Instance();
    uint32_t dstIndex = 0;
    uint32_t src0Index = 1; // random vreg index
    uint32_t src1Index = 2; // random vreg index
    uint32_t pdIndex = 1;   // random preg index
    uint32_t pgIndex = 0;   // random preg index
    dstPdIndex = modelFactory.GetNewPregIndex();
    std::vector<uint8_t> &dstPdBuffer = modelFactory.GetPreg(dstPdIndex);
    std::vector<uint8_t> &pregBuffer = modelFactory.GetPreg(pregIndex);

    ArchiRegPairList vRegLists = {
        { dstIndex, reinterpret_cast<uint8_t *>(dst.data()) },
        { src0Index, reinterpret_cast<uint8_t *>(src0.data()) },
        { src1Index, reinterpret_cast<uint8_t *>(src1.data()) },
    };
    ArchiRegPairList pRegLists = {
        { pgIndex, reinterpret_cast<uint8_t *>(pregBuffer.data()) },
    };
    modelFactory.SetArchiRegisters(RecRegType::VREG, vRegLists);
    modelFactory.SetArchiRegisters(RecRegType::PREG, pRegLists);

    encoding::VecBinaryCarryEncoding encoding(intrName, pdIndex, dstIndex, src0Index, src1Index, pgIndex);

    modelFactory.Run({ encoding.instrValue }, 1);
    ArchiRegPairList resRegLists = {
        { dstIndex, reinterpret_cast<uint8_t *>(dst.data()) },
    };
    modelFactory.GetArchiRegisters(RecRegType::VREG, resRegLists);
    ArchiRegPairList resPRegLists = {
        { pdIndex, reinterpret_cast<uint8_t *>(dstPdBuffer.data()) },
    };
    modelFactory.GetArchiRegisters(RecRegType::PREG, resPRegLists);
}

#define REGISTER_VEC_CARRY_BINARY(INTRI, TYPE)                                         \
    void INTRI(vector_bool &mask0, TYPE &dst, TYPE src0, TYPE src1, vector_bool mask1) \
    {                                                                                  \
        BinaryCarryCompute<TYPE>(#INTRI, mask0, dst, src0, src1, mask1);               \
    }

REGISTER_VEC_CARRY_BINARY(vaddc, vector_u32);
REGISTER_VEC_CARRY_BINARY(vaddc, vector_s32);
REGISTER_VEC_CARRY_BINARY(vsubc, vector_u32);
REGISTER_VEC_CARRY_BINARY(vsubc, vector_s32);

template <typename T1>
void BinaryCarrysCompute(const std::string &intrName, vector_bool &dstPdIndex, T1 &dst, T1 src0, T1 src1,
    vector_bool dstPdIndex1, vector_bool pregIndex)
{
    ModelFactory &modelFactory = ModelFactory::Instance();
    uint32_t dstIndex = 0;
    uint32_t src0Index = 1; // random vreg index
    uint32_t src1Index = 2; // random vreg index
    uint32_t pdIndex = 1;   // random preg index
    uint32_t pgIndex = 0;   // random preg index
    dstPdIndex = dstPdIndex1;
    std::vector<uint8_t> &dstPdBuffer = modelFactory.GetPreg(dstPdIndex1);
    std::vector<uint8_t> &pregBuffer = modelFactory.GetPreg(pregIndex);

    ArchiRegPairList vRegLists = {
        { dstIndex, reinterpret_cast<uint8_t *>(dst.data()) },
        { src0Index, reinterpret_cast<uint8_t *>(src0.data()) },
        { src1Index, reinterpret_cast<uint8_t *>(src1.data()) },
    };
    ArchiRegPairList pRegLists = {
        { pgIndex, reinterpret_cast<uint8_t *>(pregBuffer.data()) },
        { pdIndex, reinterpret_cast<uint8_t *>(dstPdBuffer.data()) },
    };
    modelFactory.SetArchiRegisters(RecRegType::VREG, vRegLists);
    modelFactory.SetArchiRegisters(RecRegType::PREG, pRegLists);

    encoding::VecBinaryCarryEncoding encoding(intrName, pdIndex, dstIndex, src0Index, src1Index, pgIndex);

    modelFactory.Run({ encoding.instrValue }, 1);
    ArchiRegPairList resRegLists = {
        { dstIndex, reinterpret_cast<uint8_t *>(dst.data()) },
    };
    modelFactory.GetArchiRegisters(RecRegType::VREG, resRegLists);
    ArchiRegPairList resPRegLists = {
        { pdIndex, reinterpret_cast<uint8_t *>(dstPdBuffer.data()) },
    };
    modelFactory.GetArchiRegisters(RecRegType::PREG, resPRegLists);
}

#define REGISTER_VEC_CARRYS_BINARY(INTRI, TYPE)                                                           \
    void INTRI(vector_bool &mask0, TYPE &dst, TYPE src0, TYPE src1, vector_bool mask1, vector_bool mask2) \
    {                                                                                                     \
        BinaryCarrysCompute<TYPE>(#INTRI, mask0, dst, src0, src1, mask1, mask2);                          \
    }

REGISTER_VEC_CARRYS_BINARY(vaddcs, vector_u32);
REGISTER_VEC_CARRYS_BINARY(vaddcs, vector_s32);
REGISTER_VEC_CARRYS_BINARY(vsubcs, vector_u32);
REGISTER_VEC_CARRYS_BINARY(vsubcs, vector_s32);
#endif
} // namespace AscendC
