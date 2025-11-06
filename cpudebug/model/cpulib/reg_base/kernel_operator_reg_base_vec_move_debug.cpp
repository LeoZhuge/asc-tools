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

const std::map<uint32_t, Literal> hiloPartMap {
    {0, Literal::LOWER},
    {1, Literal::HIGHER}
};

void PPackCompute(const std::string& intrName, vector_bool& dstIndex, vector_bool srcIndex, Literal part)
{
    ModelFactory& modelFactory = ModelFactory::Instance();
    uint8_t pdIndex = 1;
    uint8_t pnIndex = 0;
    dstIndex = modelFactory.GetNewPregIndex();
    std::vector<uint8_t>& dstBuffer = modelFactory.GetPreg(dstIndex);
    std::vector<uint8_t>& srcBuffer = modelFactory.GetPreg(srcIndex);

    ArchiRegPairList pRegLists = {
        {pnIndex, reinterpret_cast<uint8_t*>(srcBuffer.data())},
    };
    modelFactory.SetArchiRegisters(RecRegType::PREG, pRegLists);

    encoding::VecPPackEncoding encoding(intrName, pdIndex, pnIndex, static_cast<uint8_t>(part));

    modelFactory.Run({encoding.instrValue}, 1);
    ArchiRegPairList resRegLists = {
        {pdIndex, reinterpret_cast<uint8_t*>(dstBuffer.data())},
    };
    modelFactory.GetArchiRegisters(RecRegType::PREG, resRegLists);
}

#define REGISTER_PPACK(INTRI)                                                               \
    void INTRI(vector_bool &dst, vector_bool src, Literal part)                             \
    {                                                                                       \
        ASCENDC_LOG(ASCENDC_LOG_DEBUG, "%s((vector_bool)dst, (vector_bool)src;", __func__); \
        PPackCompute(#INTRI, dst, src, part);                                               \
    }                                                                                       \
    void INTRI(vector_bool &dst, vector_bool src, int32_t part)                             \
    {                                                                                       \
        ASCENDC_LOG(ASCENDC_LOG_DEBUG, "%s((vector_bool)dst, (vector_bool)src;", __func__); \
        PPackCompute(#INTRI, dst, src, hiloPartMap.at(part));                               \
    }

REGISTER_PPACK(ppack);
REGISTER_PPACK(punpack);

# if defined (__NPU_ARCH__) && ((__NPU_ARCH__ == 3101) || (__NPU_ARCH__ == 5102) || \
(__NPU_ARCH__ == 3003) || (__NPU_ARCH__ == 3103) || (__NPU_ARCH__ == 3113))
template <typename T, typename U>
void VPackUnPackCompute(const std::string& intrName, T& dst, U& src, const std::string& srcDataType,
    Literal part, uint32_t sign)
{
    ModelFactory& modelFactory = ModelFactory::Instance();
    uint8_t srcIndex = 1;
    uint8_t dstIndex = 0;

    ArchiRegPairList vRegLists = {
        {dstIndex, reinterpret_cast<uint8_t*>(dst.data())},
        {srcIndex, reinterpret_cast<uint8_t*>(src.data())},
    };

    modelFactory.SetArchiRegisters(RecRegType::VREG, vRegLists);

    std::string isaIntrName = intrName;
    if (intrName == "vunpack") {
        if (sign == 1) {
            isaIntrName = "vsunpack";
        } else {
            isaIntrName = "vzunpack";
        }
    }

    encoding::VecVPackVunPackEncoding encoding(isaIntrName, srcDataType, dstIndex, srcIndex,
        static_cast<uint8_t>(part));

    modelFactory.Run({encoding.instrValue}, 1);
    ArchiRegPairList resRegLists = {
        {dstIndex, reinterpret_cast<uint8_t*>(dst.data())},
    };
    modelFactory.GetArchiRegisters(RecRegType::VREG, resRegLists);
}

#define REGISTER_VPACK(INTRI, DST_TYPE, SRC_TYPE, SRC_TYPE_NAME, SIGN)                                          \
    void INTRI(DST_TYPE &dst, SRC_TYPE &src, Literal part)                                                      \
    {                                                                                                           \
        ASCENDC_LOG(ASCENDC_LOG_DEBUG, "%s((vector_bool)dst, (vector_bool)src;", __func__);                     \
        VPackUnPackCompute<DST_TYPE, SRC_TYPE>(#INTRI, dst, src, #SRC_TYPE_NAME, part, SIGN);                   \
    }                                                                                                           \
    void INTRI(DST_TYPE &dst, SRC_TYPE &src, int32_t part)                                                      \
    {                                                                                                           \
        ASCENDC_LOG(ASCENDC_LOG_DEBUG, "%s((vector_bool)dst, (vector_bool)src;", __func__);                     \
        VPackUnPackCompute<DST_TYPE, SRC_TYPE>(#INTRI, dst, src, #SRC_TYPE_NAME, hiloPartMap.at(part), SIGN);   \
    }

REGISTER_VPACK(vpack, vector_u8, vector_u16, b16, 0);
REGISTER_VPACK(vpack, vector_u8, vector_s16, b16, 0);
REGISTER_VPACK(vpack, vector_u16, vector_u32, b32, 0);
REGISTER_VPACK(vpack, vector_u16, vector_s32, b32, 0);
REGISTER_VPACK(vunpack, vector_u32, vector_u16, u16, 0);
REGISTER_VPACK(vunpack, vector_s32, vector_s16, s16, 1);
REGISTER_VPACK(vunpack, vector_u16, vector_u8, u8, 0);
REGISTER_VPACK(vunpack, vector_s16, vector_s8, s8, 1);

#else
template <typename T, typename T1>
void VPackCompute(const std::string& intrName, const std::string& dataType, T& dst, T1 src,
    Literal part, Literal mode)
{
    (void)(mode);
    ModelFactory& modelFactory = ModelFactory::Instance();
    std::string dtype = dataType.substr(7);
    uint8_t vdIndex = 1;
    uint8_t vnIndex = 0;

    ArchiRegPairList vRegLists = {
        {vnIndex, reinterpret_cast<uint8_t*>(src.data())},
        {vdIndex, reinterpret_cast<uint8_t*>(dst.data())},
    };
    modelFactory.SetArchiRegisters(RecRegType::VREG, vRegLists);

    encoding::VecVPackEncoding encoding(intrName, dtype, vdIndex, vnIndex, static_cast<uint8_t>(part));

    modelFactory.Run({encoding.instrValue}, 1);
    ArchiRegPairList resRegLists = {
        {vdIndex, reinterpret_cast<uint8_t*>(dst.data())},
    };
    modelFactory.GetArchiRegisters(RecRegType::VREG, resRegLists);
}

#define REGISTER_VPACK(INTRI, TYPE, TYPE1)                                  \
    void INTRI(TYPE& dst, TYPE1 src, Literal part, Literal mode)            \
    {                                                                       \
        ASCENDC_LOG(ASCENDC_LOG_DEBUG,                                      \
            "%s((%s)dst, (%s)src;",                                         \
            __func__, #TYPE, #TYPE1);                                       \
        VPackCompute<TYPE, TYPE1>(#INTRI, #TYPE1, dst, src, part, mode);    \
    }

REGISTER_VPACK(vpack, vector_u8, vector_u16);
REGISTER_VPACK(vpack, vector_u8, vector_s16);
REGISTER_VPACK(vpack, vector_u16, vector_u32);
REGISTER_VPACK(vpack, vector_u16, vector_s32);
REGISTER_VPACK(vunpack, vector_u16, vector_u8);
REGISTER_VPACK(vunpack, vector_s16, vector_s8);
REGISTER_VPACK(vunpack, vector_u32, vector_u16);
REGISTER_VPACK(vunpack, vector_s32, vector_s16);
#endif

template <typename T>
void VintlvCompute(const std::string& intrName, const std::string& dataType,
    T& dst0, T& dst1, T src0, T src1)
{
    ModelFactory& modelFactory = ModelFactory::Instance();
    std::string dtype = dataType.substr(7);
    uint32_t dst0Index = 0;
    uint32_t dst1Index = 1; // vreg0 index + 1
    uint32_t src0Index = 2; // random vreg index
    uint32_t src1Index = 3; // random vreg index

    ArchiRegPairList vRegLists = {
        {dst0Index, reinterpret_cast<uint8_t*>(dst0.data())},
        {dst1Index, reinterpret_cast<uint8_t*>(dst1.data())},
        {src0Index, reinterpret_cast<uint8_t*>(src0.data())},
        {src1Index, reinterpret_cast<uint8_t*>(src1.data())},
    };
    modelFactory.SetArchiRegisters(RecRegType::VREG, vRegLists);

    encoding::VecIntlvEncoding encoding(intrName, dtype, dst0Index, src0Index, src1Index);

    modelFactory.Run({encoding.instrValue}, 1);
    ArchiRegPairList resRegLists = {
        {dst0Index, reinterpret_cast<uint8_t*>(dst0.data())},
        {dst1Index, reinterpret_cast<uint8_t*>(dst1.data())},
    };
    modelFactory.GetArchiRegisters(RecRegType::VREG, resRegLists);
}

#define REGISTER_VINTLV(INTRI, TYPE)                                    \
    void INTRI(TYPE& dst0, TYPE& dst1, TYPE src0, TYPE src1)            \
    {                                                                   \
        ASCENDC_LOG(ASCENDC_LOG_DEBUG,                                  \
            "%s((%s)dst0, (%s)dst1, (%s)src0, (%s)src1;",               \
            __func__, #TYPE, #TYPE, #TYPE, #TYPE);                      \
        VintlvCompute<TYPE>(#INTRI, #TYPE, dst0, dst1, src0, src1);     \
    }

REGISTER_VINTLV(vintlv, vector_u8);
REGISTER_VINTLV(vintlv, vector_s8);
REGISTER_VINTLV(vintlv, vector_f16);
REGISTER_VINTLV(vintlv, vector_bf16);
REGISTER_VINTLV(vintlv, vector_s16);
REGISTER_VINTLV(vintlv, vector_u16);
REGISTER_VINTLV(vintlv, vector_f32);
REGISTER_VINTLV(vintlv, vector_s32);
REGISTER_VINTLV(vintlv, vector_u32);
REGISTER_VINTLV(vdintlv, vector_u8);
REGISTER_VINTLV(vdintlv, vector_s8);
REGISTER_VINTLV(vdintlv, vector_f16);
REGISTER_VINTLV(vdintlv, vector_s16);
REGISTER_VINTLV(vdintlv, vector_u16);
REGISTER_VINTLV(vdintlv, vector_f32);
REGISTER_VINTLV(vdintlv, vector_s32);
REGISTER_VINTLV(vdintlv, vector_u32);

void PintlvCompute(const std::string& intrName, vector_bool& dst0Index, vector_bool& dst1Index,
    vector_bool src0Index, vector_bool src1Index)
{
    ModelFactory& modelFactory = ModelFactory::Instance();
    std::string instr = intrName.substr(0, intrName.find("_"));
    std::string dtype = intrName.substr(intrName.find("_") + 1, intrName.length());
    dst0Index = modelFactory.GetNewPregIndex();
    dst1Index = modelFactory.GetNewPregIndex();
    std::vector<uint8_t>& preg0 = modelFactory.GetPreg(dst0Index);
    std::vector<uint8_t>& preg1 = modelFactory.GetPreg(dst1Index);
    std::vector<uint8_t>& preg2 = modelFactory.GetPreg(src0Index);
    std::vector<uint8_t>& preg3 = modelFactory.GetPreg(src1Index);
    uint32_t pdIndex = 0;
    uint32_t pd1Index = 1; // preg0 index + 1
    uint32_t pnIndex = 2; // random vreg index
    uint32_t pmIndex = 3; // random vreg index

    ArchiRegPairList pRegLists = {
        {pnIndex, reinterpret_cast<uint8_t*>(preg2.data())},
        {pmIndex, reinterpret_cast<uint8_t*>(preg3.data())},
    };
    modelFactory.SetArchiRegisters(RecRegType::PREG, pRegLists);

    encoding::VecIntlvEncoding encoding(instr, dtype, pdIndex, pnIndex, pmIndex);

    modelFactory.Run({encoding.instrValue}, 1);
    uint8_t tmp0[ONE_BLK_SIZE] = {0};
    uint8_t tmp1[ONE_BLK_SIZE] = {0};
    ArchiRegPairList resRegLists = {
        {pdIndex, reinterpret_cast<uint8_t*>(tmp0)},
        {pd1Index, reinterpret_cast<uint8_t*>(tmp1)},
    };
    modelFactory.GetArchiRegisters(RecRegType::PREG, resRegLists);
    for (uint32_t i = 0; i < preg0.size(); ++i) {
        preg0[i] = tmp0[i];
        preg1[i] = tmp1[i];
    }
}

#define REGISTER_PINTLV(INTRI)                                                                  \
    void INTRI(vector_bool& dst0, vector_bool& dst1, vector_bool src0, vector_bool src1)        \
    {                                                                                           \
        ASCENDC_LOG(ASCENDC_LOG_DEBUG,                                                          \
            "%s((vector_bool)dst0, (vector_bool)dst1, (vector_bool)src0, (vector_bool)src1;",   \
            __func__);                                                                          \
        PintlvCompute(#INTRI, dst0, dst1, src0, src1);                                          \
    }

REGISTER_PINTLV(pintlv_b8);
REGISTER_PINTLV(pintlv_b16);
REGISTER_PINTLV(pintlv_b32);
REGISTER_PINTLV(pdintlv_b8);
REGISTER_PINTLV(pdintlv_b16);
REGISTER_PINTLV(pdintlv_b32);

namespace {
void PmovCompute(const std::string& intrName, vector_bool& dstIndex,
                 vector_bool srcIndex, vector_bool pgIndex, const uint32_t useMask)
{
    ModelFactory& modelFactory = ModelFactory::Instance();
    uint8_t pdIndex = 0;
    uint8_t pnIndex = 1;
    uint8_t maskIndex = 2;
    dstIndex = modelFactory.GetNewPregIndex();
    std::vector<uint8_t>& dstBuffer = modelFactory.GetPreg(dstIndex);
    std::vector<uint8_t>& srcBuffer = modelFactory.GetPreg(srcIndex);
    std::vector<uint8_t>& pregBuffer = modelFactory.GetPreg(pgIndex);
    std::vector<uint8_t> fullMaskBuffer(ONE_BLK_SIZE, 0xFF);

    std::vector<std::pair<std::uint32_t, uint8_t*>> pRegLists = {
        {pnIndex, reinterpret_cast<uint8_t*>(srcBuffer.data())},
    };

    if (useMask == 0) {
        pRegLists.push_back({maskIndex, reinterpret_cast<uint8_t*>(fullMaskBuffer.data())});
    } else {
        pRegLists.push_back({maskIndex, reinterpret_cast<uint8_t*>(pregBuffer.data())});
    }

    modelFactory.SetArchiRegisters(RecRegType::PREG, pRegLists);
    encoding::VecPandEncoding encoding(intrName, pdIndex, pnIndex, pnIndex, maskIndex);
    modelFactory.Run({encoding.instrValue}, 1);

    ArchiRegPairList resRegLists = {
        {pdIndex, reinterpret_cast<uint8_t*>(dstBuffer.data())},
    };
    modelFactory.GetArchiRegisters(RecRegType::PREG, resRegLists);
}
}

#define REGISTER_PMOV(INTRI)                                           \
    void INTRI(vector_bool& dst, vector_bool src, vector_bool mask)    \
    {                                                                  \
        ASCENDC_LOG(ASCENDC_LOG_DEBUG,                                 \
            "%s((vector_bool)dst, (vector_bool)src;",                  \
            __func__);                                                 \
        PmovCompute(#INTRI, dst, src, mask, 1);                        \
    }                                                                  \
    void INTRI(vector_bool& dst, vector_bool src)                      \
    {                                                                  \
        ASCENDC_LOG(ASCENDC_LOG_DEBUG,                                 \
            "%s((vector_bool)dst, (vector_bool)src;",                  \
            __func__);                                                 \
        PmovCompute(#INTRI, dst, src, 0, 0);                           \
    }                                                                  \

REGISTER_PMOV(pmov);

#if defined (__NPU_ARCH__) && ((__NPU_ARCH__ == 3003) || (__NPU_ARCH__ == 3103) || (__NPU_ARCH__ == 3113))
void PslideCompute(const std::string& intrName, vector_bool& dstIndex,
    vector_bool src0Index, vector_bool src1Index, int16_t slideAmount)
{
    ModelFactory& modelFactory = ModelFactory::Instance();
    std::string instr = intrName.substr(0, intrName.find("_"));
    std::string dtype = intrName.substr(intrName.find("_") + 1, intrName.length());
    dstIndex = modelFactory.GetNewPregIndex();
    std::vector<uint8_t>& preg0 = modelFactory.GetPreg(dstIndex);
    std::vector<uint8_t>& preg1 = modelFactory.GetPreg(src0Index);
    std::vector<uint8_t>& preg2 = modelFactory.GetPreg(src1Index);
    uint32_t pdIndex = 0;
    uint32_t pnIndex0 = 1;
    uint32_t pnIndex1 = 2; // pnIndex0 + 1
    uint32_t smIndex = 70; // random vreg index

    ArchiRegPairList pRegLists = {
        {pdIndex, reinterpret_cast<uint8_t*>(preg0.data())},
        {pnIndex0, reinterpret_cast<uint8_t*>(preg1.data())},
        {pnIndex1, reinterpret_cast<uint8_t*>(preg2.data())},
        
    };

    uint64_t slideAmountValue = static_cast<uint64_t>(slideAmount);
    ArchiRegPairList sRegLists = {
        {smIndex, reinterpret_cast<uint8_t *>(&slideAmountValue) },
    };

    modelFactory.SetArchiRegisters(RecRegType::PREG, pRegLists);
    modelFactory.SetArchiRegisters(RecRegType::SREG, sRegLists);

    encoding::VecPSlideEncoding encoding(instr, dtype, pdIndex, pnIndex0, smIndex);
    modelFactory.Run({encoding.instrValue}, 1);

    ArchiRegPairList resRegLists = {
        {dstIndex, reinterpret_cast<uint8_t*>(preg0.data())},
    };
    modelFactory.GetArchiRegisters(RecRegType::PREG, resRegLists);
}

#define REGISTER_PSLIDE(INTRI)                                                                  \
    void INTRI(vector_bool& dst, vector_bool src0, vector_bool src1, int16_t slideAmount)                            \
    {                                                                                           \
        ASCENDC_LOG(ASCENDC_LOG_DEBUG,                                                          \
            "%s((vector_bool)dst, (vector_bool)src0, (vector_bool)src1;",                       \
            __func__);                                                                          \
        PslideCompute(#INTRI, dst, src0, src1, slideAmount);                                                 \
    }

REGISTER_PSLIDE(pslide_b8);
REGISTER_PSLIDE(pslide_b16);
REGISTER_PSLIDE(pslide_b32);
#endif

template <typename T>
void VmovCompute(T& dst, T&src)
{
    ModelFactory& modelFactory = ModelFactory::Instance();
    uint32_t dstIndex = 0;
    uint32_t srcIndex = 1; // random vreg index

    ArchiRegPairList vRegLists = {
        {dstIndex, reinterpret_cast<uint8_t*>(dst.data())},
        {srcIndex, reinterpret_cast<uint8_t*>(src.data())},
    };

    modelFactory.SetArchiRegisters(RecRegType::VREG, vRegLists);
    encoding::VecMovEncoding encoding(dstIndex, srcIndex);
    modelFactory.Run({encoding.instrValue}, 1);
    ArchiRegPairList resRegLists = {
        {dstIndex, reinterpret_cast<uint8_t*>(dst.data())},
    };
    modelFactory.GetArchiRegisters(RecRegType::VREG, resRegLists);
}

#define REGISTER_VMOV(INTRI, TYPE)                                          \
    void INTRI(TYPE& dst, TYPE src)                                         \
    {                                                                       \
        ASCENDC_LOG(ASCENDC_LOG_DEBUG,                                      \
            "%s((%s)dst, (%s)src);",                                        \
            __func__, #TYPE, #TYPE);                                        \
        VmovCompute<TYPE>(dst, src);                                        \
    }                                                                       \

REGISTER_VMOV(vmov, vector_u8);
REGISTER_VMOV(vmov, vector_s8);
REGISTER_VMOV(vmov, vector_u16);
REGISTER_VMOV(vmov, vector_s16);
REGISTER_VMOV(vmov, vector_bf16);
REGISTER_VMOV(vmov, vector_f16);
REGISTER_VMOV(vmov, vector_s32);
REGISTER_VMOV(vmov, vector_u32);
REGISTER_VMOV(vmov, vector_f32);

} // namespace AscendC
