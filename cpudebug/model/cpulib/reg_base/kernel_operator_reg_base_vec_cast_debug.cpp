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
constexpr uint32_t IDX_ZERO = 0;
constexpr uint32_t IDX_ONE = 1;
constexpr uint32_t IDX_TWO = 2;
constexpr uint8_t PAT_ALL = 0;

const std::map<uint32_t, uint8_t> castPartMap{
    { 0, Literal::PART_EVEN },
    { 1, Literal::PART_ODD },
};

const std::map<uint32_t, uint8_t> castPpMap{
    { 0, Literal::PART_P0 },
    { 1, Literal::PART_P1 },
    { 2, Literal::PART_P2 },
    { 3, Literal::PART_P3 },
};

const std::map<uint32_t, uint8_t> castSatMap{
    { 0, Literal::RS_DISABLE },
    { 1, Literal::RS_ENABLE },
};

const std::map<uint32_t, uint8_t> castRndMap{
    { 0, Literal::ROUND_R }, { 1, Literal::ROUND_A }, { 2, Literal::ROUND_F }, { 3, Literal::ROUND_C },
    { 4, Literal::ROUND_Z }, { 5, Literal::ROUND_O }, { 6, Literal::ROUND_H }, { Literal::ROUND_R, Literal::ROUND_R },
    { Literal::ROUND_A, Literal::ROUND_A }, { Literal::ROUND_F, Literal::ROUND_F },
    { Literal::ROUND_C, Literal::ROUND_C }, { Literal::ROUND_Z, Literal::ROUND_Z },
    { Literal::ROUND_O, Literal::ROUND_O }, { Literal::ROUND_H, Literal::ROUND_H },
};

uint32_t GetVcvtInstr(const std::string& dtype, uint32_t dstIndex, uint32_t srcIndex, uint32_t pgIndex,
    const std::vector<uint8_t>& tagList)
{
    encoding::VecVcvtEncoding encoding(dtype, dstIndex, srcIndex, pgIndex,
        tagList[IDX_ZERO], tagList[IDX_ONE], tagList[IDX_TWO]);
    return encoding.instrValue;
}

uint32_t GetVtrcInstr(const std::string& dtype, uint32_t dstIndex, uint32_t srcIndex, uint32_t pgIndex,
    const std::vector<uint8_t>& tagList)
{
    encoding::VecVtrcEncoding encoding(dtype, dstIndex, srcIndex, pgIndex, tagList[IDX_ZERO]);
    return encoding.instrValue;
}

template <typename T1, typename T2>
void CastCompute(const std::string& dstDataType, const std::string& srcDataType,
    T1& dst, T2 src, vector_bool pregIndex, const std::vector<uint8_t>& tagList,
    uint32_t (*encodeFunc)(const std::string&, uint32_t, uint32_t, uint32_t, const std::vector<uint8_t>&))
{
    ModelFactory& modelFactory = ModelFactory::Instance();
    std::string dtype = srcDataType.substr(7) + "2" + dstDataType.substr(7);
    uint32_t dstIndex = 0;
    uint32_t srcIndex = 1; // random vreg index
    uint32_t pgIndex = 0; // random preg index
    std::vector<uint8_t>& pregBuffer = modelFactory.GetPreg(pregIndex);

    ArchiRegPairList vRegLists = {
        {dstIndex, reinterpret_cast<uint8_t*>(dst.data())},
        {srcIndex, reinterpret_cast<uint8_t*>(src.data())},
    };
    ArchiRegPairList pRegLists = {
        {pgIndex, reinterpret_cast<uint8_t*>(pregBuffer.data())},
    };
    modelFactory.SetArchiRegisters(RecRegType::VREG, vRegLists);
    modelFactory.SetArchiRegisters(RecRegType::PREG, pRegLists);

    uint32_t instr = encodeFunc(dtype, dstIndex, srcIndex, pgIndex, tagList);

    modelFactory.Run({instr}, 1);
    ArchiRegPairList resRegLists = {
        {dstIndex, reinterpret_cast<uint8_t*>(dst.data())},
    };
    modelFactory.GetArchiRegisters(RecRegType::VREG, resRegLists);
}

namespace {
#define GET_TAG_LIST_PP_PART_TAG(SRC_T, DST_T, TAG_T)                                       \
    void GetTagList(const SRC_T src, const DST_T &dst, std::vector<uint8_t> &tagList, TAG_T tag0) \
    {                                                                                       \
        (void)(src);                                                                        \
        (void)(dst);                                                                        \
        tagList.emplace_back(0);                                                            \
        tagList.emplace_back(0);                                                            \
        tagList.emplace_back(static_cast<uint8_t>(tag0));                                   \
    }

GET_TAG_LIST_PP_PART_TAG(vector_u8, vector_u16, Literal);
GET_TAG_LIST_PP_PART_TAG(vector_u8, vector_f16, Literal);
GET_TAG_LIST_PP_PART_TAG(vector_s8, vector_s16, Literal);
GET_TAG_LIST_PP_PART_TAG(vector_s8, vector_f16, Literal);
GET_TAG_LIST_PP_PART_TAG(vector_u16, vector_u32, Literal);
GET_TAG_LIST_PP_PART_TAG(vector_u8, vector_u32, Literal);
GET_TAG_LIST_PP_PART_TAG(vector_s8, vector_s32, Literal);
GET_TAG_LIST_PP_PART_TAG(vector_s16, vector_s32, Literal);
GET_TAG_LIST_PP_PART_TAG(vector_s16, vector_u32, Literal);
GET_TAG_LIST_PP_PART_TAG(vector_f16, vector_f32, Literal);
GET_TAG_LIST_PP_PART_TAG(vector_bf16, vector_f32, Literal);
GET_TAG_LIST_PP_PART_TAG(vector_s16, vector_f32, Literal);
GET_TAG_LIST_PP_PART_TAG(vector_s32, vector_s64, Literal);
GET_TAG_LIST_PP_PART_TAG(vector_f8e5m2, vector_f32, Literal);
GET_TAG_LIST_PP_PART_TAG(vector_f8e4m3, vector_f32, Literal);
GET_TAG_LIST_PP_PART_TAG(vector_hif8, vector_f32, Literal);
GET_TAG_LIST_PP_PART_TAG(vector_hif8, vector_f16, Literal);
GET_TAG_LIST_PP_PART_TAG(vector_f8e5m2, vector_f32, int32_t);
GET_TAG_LIST_PP_PART_TAG(vector_f8e4m3, vector_f32, int32_t);
GET_TAG_LIST_PP_PART_TAG(vector_hif8, vector_f32, int32_t);
GET_TAG_LIST_PP_PART_TAG(vector_hif8, vector_f16, int32_t);
GET_TAG_LIST_PP_PART_TAG(vector_u16, vector_u8, int32_t);
GET_TAG_LIST_PP_PART_TAG(vector_s16, vector_u8, int32_t);
GET_TAG_LIST_PP_PART_TAG(vector_u32, vector_u16, int32_t);
GET_TAG_LIST_PP_PART_TAG(vector_u32, vector_s16, int32_t);
GET_TAG_LIST_PP_PART_TAG(vector_s32, vector_u16, int32_t);
GET_TAG_LIST_PP_PART_TAG(vector_s32, vector_s16, int32_t);
GET_TAG_LIST_PP_PART_TAG(vector_u8, vector_u16, int32_t);
GET_TAG_LIST_PP_PART_TAG(vector_s16, vector_s32, int32_t);
GET_TAG_LIST_PP_PART_TAG(vector_u8, vector_u32, int32_t);
GET_TAG_LIST_PP_PART_TAG(vector_s8, vector_s32, int32_t);
GET_TAG_LIST_PP_PART_TAG(vector_u32, vector_u8, int32_t);
GET_TAG_LIST_PP_PART_TAG(vector_s32, vector_u8, int32_t);
GET_TAG_LIST_PP_PART_TAG(vector_s8, vector_s16, int32_t);
GET_TAG_LIST_PP_PART_TAG(vector_u16, vector_u32, int32_t);
GET_TAG_LIST_PP_PART_TAG(vector_s16, vector_u32, int32_t);
GET_TAG_LIST_PP_PART_TAG(vector_s32, vector_s64, int32_t);
GET_TAG_LIST_PP_PART_TAG(vector_f16, vector_f32, int32_t);
GET_TAG_LIST_PP_PART_TAG(vector_bf16, vector_f32, int32_t);
GET_TAG_LIST_PP_PART_TAG(vector_u8, vector_f16, int32_t);
GET_TAG_LIST_PP_PART_TAG(vector_s8, vector_f16, int32_t);
GET_TAG_LIST_PP_PART_TAG(vector_s16, vector_f32, int32_t);
GET_TAG_LIST_PP_PART_TAG(vector_f4e2m1x2, vector_bf16, int32_t);
GET_TAG_LIST_PP_PART_TAG(vector_f4e1m2x2, vector_bf16, int32_t);
GET_TAG_LIST_PP_PART_TAG(vector_s4x2, vector_f16, int32_t);
GET_TAG_LIST_PP_PART_TAG(vector_s4x2, vector_bf16, int32_t);
GET_TAG_LIST_PP_PART_TAG(vector_s4x2, vector_s16, int32_t);

#define GET_TAG_LIST_RND_TAG(SRC_T, DST_T, TAG_T)                                           \
    void GetTagList(const SRC_T src, const DST_T &dst, std::vector<uint8_t> &tagList, TAG_T tag0) \
    {                                                                                       \
        (void)(src);                                                                        \
        (void)(dst);                                                                        \
        tagList.emplace_back(static_cast<uint8_t>(tag0));                                   \
        tagList.emplace_back(0);                                                            \
        tagList.emplace_back(0);                                                            \
    }

GET_TAG_LIST_RND_TAG(vector_s16, vector_f16, Literal);
GET_TAG_LIST_RND_TAG(vector_f32, vector_f32, Literal);
GET_TAG_LIST_RND_TAG(vector_s32, vector_f32, Literal);
GET_TAG_LIST_RND_TAG(vector_f32, vector_f32, int32_t);
GET_TAG_LIST_RND_TAG(vector_f16, vector_f16, int32_t);
GET_TAG_LIST_RND_TAG(vector_bf16, vector_bf16, int32_t);
GET_TAG_LIST_RND_TAG(vector_s32, vector_f32, int32_t);
GET_TAG_LIST_RND_TAG(vector_f32, vector_f16, int32_t);
GET_TAG_LIST_RND_TAG(vector_s16, vector_f16, int32_t);
GET_TAG_LIST_RND_TAG(vector_f16, vector_bf16, int32_t);

#define GET_TAG_LIST_RND_PP_PART_TAG(SRC_T, DST_T, TAG_T)                                               \
    void GetTagList(const SRC_T src, const DST_T &dst, std::vector<uint8_t> &tagList, TAG_T tag0, TAG_T tag1) \
    {                                                                                                   \
        (void)(src);                                                                                    \
        (void)(dst);                                                                                    \
        tagList.emplace_back(static_cast<uint8_t>(tag0));                                               \
        tagList.emplace_back(0);                                                                        \
        tagList.emplace_back(static_cast<uint8_t>(tag1));                                               \
    }

GET_TAG_LIST_RND_PP_PART_TAG(vector_f16, vector_s32, Literal);
GET_TAG_LIST_RND_PP_PART_TAG(vector_s64, vector_f32, Literal);
GET_TAG_LIST_RND_PP_PART_TAG(vector_f16, vector_s32, int32_t);
GET_TAG_LIST_RND_PP_PART_TAG(vector_s64, vector_f32, int32_t);
GET_TAG_LIST_RND_PP_PART_TAG(vector_bf16, vector_f4e2m1x2, int32_t);
GET_TAG_LIST_RND_PP_PART_TAG(vector_bf16, vector_f4e1m2x2, int32_t);

#define GET_TAG_LIST_PP_PART_MODE_TAG(SRC_T, DST_T, TAG_T)                                              \
    void GetTagList(const SRC_T src, const DST_T &dst, std::vector<uint8_t> &tagList, TAG_T tag0, TAG_T tag1) \
    {                                                                                                   \
        (void)(src);                                                                                    \
        (void)(dst);                                                                                    \
        tagList.emplace_back(0);                                                                        \
        tagList.emplace_back(0);                                                                        \
        tagList.emplace_back(static_cast<uint8_t>(tag0));                                               \
        tagList.emplace_back(static_cast<uint8_t>(tag1));                                               \
    }

GET_TAG_LIST_PP_PART_MODE_TAG(vector_f16, vector_f32, Literal);

#define GET_TAG_LIST_SAT_PP_PART_TAG(SRC_T, DST_T, TAG_T)                                               \
    void GetTagList(const SRC_T src, const DST_T &dst, std::vector<uint8_t> &tagList, TAG_T tag0, TAG_T tag1) \
    {                                                                                                   \
        (void)(src);                                                                                    \
        (void)(dst);                                                                                    \
        tagList.emplace_back(0);                                                                        \
        tagList.emplace_back(static_cast<uint8_t>(tag0));                                               \
        tagList.emplace_back(static_cast<uint8_t>(tag1));                                               \
    }

GET_TAG_LIST_SAT_PP_PART_TAG(vector_s32, vector_s16, Literal);
GET_TAG_LIST_SAT_PP_PART_TAG(vector_s64, vector_s32, Literal);
GET_TAG_LIST_SAT_PP_PART_TAG(vector_s16, vector_u8, Literal);
GET_TAG_LIST_SAT_PP_PART_TAG(vector_u16, vector_u8, Literal);
GET_TAG_LIST_SAT_PP_PART_TAG(vector_u32, vector_u8, Literal);
GET_TAG_LIST_SAT_PP_PART_TAG(vector_s32, vector_u8, Literal);
GET_TAG_LIST_SAT_PP_PART_TAG(vector_u32, vector_u16, Literal);
GET_TAG_LIST_SAT_PP_PART_TAG(vector_u32, vector_s16, Literal);
GET_TAG_LIST_SAT_PP_PART_TAG(vector_s32, vector_u16, Literal);
GET_TAG_LIST_SAT_PP_PART_TAG(vector_u16, vector_u8, int32_t);
GET_TAG_LIST_SAT_PP_PART_TAG(vector_s16, vector_u8, int32_t);
GET_TAG_LIST_SAT_PP_PART_TAG(vector_u32, vector_u16, int32_t);
GET_TAG_LIST_SAT_PP_PART_TAG(vector_u32, vector_s16, int32_t);
GET_TAG_LIST_SAT_PP_PART_TAG(vector_s32, vector_u16, int32_t);
GET_TAG_LIST_SAT_PP_PART_TAG(vector_s32, vector_s16, int32_t);
GET_TAG_LIST_SAT_PP_PART_TAG(vector_s64, vector_s32, int32_t);
GET_TAG_LIST_SAT_PP_PART_TAG(vector_u32, vector_u8, int32_t);
GET_TAG_LIST_SAT_PP_PART_TAG(vector_s32, vector_u8, int32_t);

#define GET_TAG_LIST_RND_SAT_TAG(SRC_T, DST_T, TAG_T)                                                   \
    void GetTagList(const SRC_T src, const DST_T &dst, std::vector<uint8_t> &tagList, TAG_T tag0, TAG_T tag1) \
    {                                                                                                   \
        (void)(src);                                                                                    \
        (void)(dst);                                                                                    \
        tagList.emplace_back(static_cast<uint8_t>(tag0));                                               \
        tagList.emplace_back(static_cast<uint8_t>(tag1));                                               \
        tagList.emplace_back(0);                                                                        \
    }

GET_TAG_LIST_RND_SAT_TAG(vector_f16, vector_s16, Literal);
GET_TAG_LIST_RND_SAT_TAG(vector_f32, vector_s32, Literal);
GET_TAG_LIST_RND_SAT_TAG(vector_f32, vector_s32, int32_t);
GET_TAG_LIST_RND_SAT_TAG(vector_f16, vector_s16, int32_t);
GET_TAG_LIST_RND_SAT_TAG(vector_bf16, vector_f16, int32_t);

#define GET_TAG_LIST_RND_SAT_PP_PART_TAG(SRC_T, DST_T, TAG_T)                                                       \
    void GetTagList(const SRC_T src, const DST_T &dst, std::vector<uint8_t> &tagList, TAG_T tag0, TAG_T tag1, TAG_T tag2) \
    {                                                                                                               \
        (void)(src);                                                                                                \
        (void)(dst);                                                                                                \
        tagList.emplace_back(static_cast<uint8_t>(tag0));                                                           \
        tagList.emplace_back(static_cast<uint8_t>(tag1));                                                           \
        tagList.emplace_back(static_cast<uint8_t>(tag2));                                                           \
    }

GET_TAG_LIST_RND_SAT_PP_PART_TAG(vector_bf16, vector_s32, Literal);
GET_TAG_LIST_RND_SAT_PP_PART_TAG(vector_f32, vector_s64, Literal);
GET_TAG_LIST_RND_SAT_PP_PART_TAG(vector_f16, vector_u8, Literal);
GET_TAG_LIST_RND_SAT_PP_PART_TAG(vector_f16, vector_s8, Literal);
GET_TAG_LIST_RND_SAT_PP_PART_TAG(vector_f32, vector_f16, Literal);
GET_TAG_LIST_RND_SAT_PP_PART_TAG(vector_f32, vector_bf16, Literal);
GET_TAG_LIST_RND_SAT_PP_PART_TAG(vector_f32, vector_s16, Literal);
GET_TAG_LIST_RND_SAT_PP_PART_TAG(vector_f32, vector_f8e5m2, Literal);
GET_TAG_LIST_RND_SAT_PP_PART_TAG(vector_f32, vector_hif8, Literal);
GET_TAG_LIST_RND_SAT_PP_PART_TAG(vector_f16, vector_hif8, Literal);
GET_TAG_LIST_RND_SAT_PP_PART_TAG(vector_f16, vector_hif8, int32_t);
GET_TAG_LIST_RND_SAT_PP_PART_TAG(vector_f32, vector_s16, int32_t);
GET_TAG_LIST_RND_SAT_PP_PART_TAG(vector_f16, vector_u8, int32_t);
GET_TAG_LIST_RND_SAT_PP_PART_TAG(vector_f16, vector_s8, int32_t);
GET_TAG_LIST_RND_SAT_PP_PART_TAG(vector_bf16, vector_s32, int32_t);
GET_TAG_LIST_RND_SAT_PP_PART_TAG(vector_f32, vector_s64, int32_t);
GET_TAG_LIST_RND_SAT_PP_PART_TAG(vector_f32, vector_f16, int32_t);
GET_TAG_LIST_RND_SAT_PP_PART_TAG(vector_f32, vector_bf16, int32_t);
GET_TAG_LIST_RND_SAT_PP_PART_TAG(vector_f32, vector_hif8, int32_t);
GET_TAG_LIST_RND_SAT_PP_PART_TAG(vector_f32, vector_f8e4m3, int32_t);
GET_TAG_LIST_RND_SAT_PP_PART_TAG(vector_f32, vector_f8e5m2, int32_t);
GET_TAG_LIST_RND_SAT_PP_PART_TAG(vector_f16, vector_s4x2, int32_t);

#define GET_TAG_LIST_RND_SAT_PP_PART_MODE_TAG(SRC_T, DST_T, TAG_T)                                                  \
    void GetTagList(const SRC_T src, const DST_T &dst, std::vector<uint8_t> &tagList, TAG_T tag0, TAG_T tag1, TAG_T tag2, \
                    TAG_T tag3)                                                                                     \
    {                                                                                                               \
        (void)(src);                                                                                                \
        (void)(dst);                                                                                                \
        tagList.emplace_back(static_cast<uint8_t>(tag0));                                                           \
        tagList.emplace_back(static_cast<uint8_t>(tag1));                                                           \
        tagList.emplace_back(static_cast<uint8_t>(tag2));                                                           \
        tagList.emplace_back(static_cast<uint8_t>(tag3));                                                           \
    }

GET_TAG_LIST_RND_SAT_PP_PART_MODE_TAG(vector_f32, vector_s64, Literal);
GET_TAG_LIST_RND_SAT_PP_PART_MODE_TAG(vector_f32, vector_f16, Literal);
}

#define REGISTER_VEC_CAST_1_TAG(INTRI, TYPE, TYPE1)                                                 \
    void INTRI(TYPE& dst, TYPE1 src, vector_bool preg, Literal tag0)                                \
    {                                                                                               \
        ASCENDC_LOG(ASCENDC_LOG_DEBUG,                                                              \
            "%s((%s)dst, (%s)src, (vector_bool)preg);",                                             \
            __func__, #TYPE, #TYPE1);                                                               \
        std::vector<uint8_t> tagList;                                                               \
        GetTagList(src, dst, tagList, tag0);                                                        \
        CastCompute<TYPE, TYPE1>(#TYPE, #TYPE1, dst, src, preg, tagList, GetVcvtInstr);             \
    }

#define REGISTER_VEC_CAST_PART_2_TAG_NO_MASK(INTRI, TYPE, TYPE1)                         \
    void INTRI(TYPE &dst, TYPE1 src, int32_t tag0, int32_t tag1)                         \
    {                                                                                    \
        ASCENDC_LOG(ASCENDC_LOG_DEBUG, "%s((%s)dst, (%s)src;", __func__, #TYPE, #TYPE1); \
        (void)(tag1);                                                                    \
        std::vector<uint8_t> tagList;                                                    \
        GetTagList(src, dst, tagList, tag0 = castPartMap.at(tag0));                      \
        vector_bool preg = pset_b8(PAT_ALL);                                             \
        CastCompute<TYPE, TYPE1>(#TYPE, #TYPE1, dst, src, preg, tagList, GetVcvtInstr);  \
    }

#define REGISTER_VEC_CAST_PART_1_TAG_NO_MASK(INTRI, TYPE, TYPE1)                         \
    void INTRI(TYPE &dst, TYPE1 src, int32_t tag0)                                       \
    {                                                                                    \
        ASCENDC_LOG(ASCENDC_LOG_DEBUG, "%s((%s)dst, (%s)src;", __func__, #TYPE, #TYPE1); \
        std::vector<uint8_t> tagList;                                                    \
        GetTagList(src, dst, tagList, castPartMap.at(tag0));                             \
        vector_bool preg = pset_b8(PAT_ALL);                                             \
        CastCompute<TYPE, TYPE1>(#TYPE, #TYPE1, dst, src, preg, tagList, GetVcvtInstr);  \
    }

#define REGISTER_VEC_CAST_PP_1_TAG_NO_MASK(INTRI, TYPE, TYPE1)                           \
    void INTRI(TYPE &dst, TYPE1 src, int32_t tag0)                                       \
    {                                                                                    \
        ASCENDC_LOG(ASCENDC_LOG_DEBUG, "%s((%s)dst, (%s)src;", __func__, #TYPE, #TYPE1); \
        std::vector<uint8_t> tagList;                                                    \
        GetTagList(src, dst, tagList, castPpMap.at(tag0));                               \
        vector_bool preg = pset_b8(PAT_ALL);                                             \
        CastCompute<TYPE, TYPE1>(#TYPE, #TYPE1, dst, src, preg, tagList, GetVcvtInstr);  \
    }

#define REGISTER_VEC_CAST_PP_2_TAG_NO_MASK(INTRI, TYPE, TYPE1)                           \
    void INTRI(TYPE &dst, TYPE1 src, int32_t tag0, int32_t tag1)                         \
    {                                                                                    \
        ASCENDC_LOG(ASCENDC_LOG_DEBUG, "%s((%s)dst, (%s)src;", __func__, #TYPE, #TYPE1); \
        (void)(tag1);                                                                    \
        std::vector<uint8_t> tagList;                                                    \
        GetTagList(src, dst, tagList, tag0 = castPpMap.at(tag0));                        \
        vector_bool preg = pset_b8(PAT_ALL);                                             \
        CastCompute<TYPE, TYPE1>(#TYPE, #TYPE1, dst, src, preg, tagList, GetVcvtInstr);  \
    }

#define REGISTER_VEC_CAST_2_TAG(INTRI, TYPE, TYPE1)                                                 \
    void INTRI(TYPE& dst, TYPE1 src, vector_bool preg, Literal tag0, Literal tag1)                  \
    {                                                                                               \
        ASCENDC_LOG(ASCENDC_LOG_DEBUG,                                                              \
            "%s((%s)dst, (%s)src, (vector_bool)preg);",                                             \
            __func__, #TYPE, #TYPE1);                                                               \
        std::vector<uint8_t> tagList;                                                               \
        GetTagList(src, dst, tagList, tag0, tag1);                                                  \
        CastCompute<TYPE, TYPE1>(#TYPE, #TYPE1, dst, src, preg, tagList, GetVcvtInstr);             \
    }

#define REGISTER_VEC_CAST_PART_MASK_MODE(INTRI, TYPE, TYPE1)                                                 \
    void INTRI(TYPE &dst, TYPE1 src, vector_bool preg, int32_t tag0, int32_t tag1)                           \
    {                                                                                                        \
        ASCENDC_LOG(ASCENDC_LOG_DEBUG, "%s((%s)dst, (%s)src, (vector_bool)preg);", __func__, #TYPE, #TYPE1); \
        (void)(tag1);                                                                                        \
        std::vector<uint8_t> tagList;                                                                        \
        GetTagList(src, dst, tagList, castPartMap.at(tag0));                                                 \
        CastCompute<TYPE, TYPE1>(#TYPE, #TYPE1, dst, src, preg, tagList, GetVcvtInstr);                      \
    }

#define REGISTER_VEC_CAST_SAT_PART_MASK_MODE(INTRI, TYPE, TYPE1)                                             \
    void INTRI(TYPE &dst, TYPE1 src, vector_bool preg, int32_t tag0, int32_t tag1, int32_t tag2)             \
    {                                                                                                        \
        ASCENDC_LOG(ASCENDC_LOG_DEBUG, "%s((%s)dst, (%s)src, (vector_bool)preg);", __func__, #TYPE, #TYPE1); \
        (void)(tag2);                                                                                        \
        std::vector<uint8_t> tagList;                                                                        \
        GetTagList(src, dst, tagList, castSatMap.at(tag0), castPartMap.at(tag1));                            \
        CastCompute<TYPE, TYPE1>(#TYPE, #TYPE1, dst, src, preg, tagList, GetVcvtInstr);                      \
    }

#define REGISTER_VEC_CAST_PP_MASK_MODE(INTRI, TYPE, TYPE1)                                                   \
    void INTRI(TYPE &dst, TYPE1 src, vector_bool preg, int32_t tag0, int32_t tag1)                           \
    {                                                                                                        \
        ASCENDC_LOG(ASCENDC_LOG_DEBUG, "%s((%s)dst, (%s)src, (vector_bool)preg);", __func__, #TYPE, #TYPE1); \
        (void)(tag1);                                                                                        \
        std::vector<uint8_t> tagList;                                                                        \
        GetTagList(src, dst, tagList, castPpMap.at(tag0));                                                   \
        CastCompute<TYPE, TYPE1>(#TYPE, #TYPE1, dst, src, preg, tagList, GetVcvtInstr);                      \
    }

#define REGISTER_VEC_CAST_SAT_PP_MASK_MODE(INTRI, TYPE, TYPE1)                                               \
    void INTRI(TYPE &dst, TYPE1 src, vector_bool preg, int32_t tag0, int32_t tag1, int32_t tag2)             \
    {                                                                                                        \
        ASCENDC_LOG(ASCENDC_LOG_DEBUG, "%s((%s)dst, (%s)src, (vector_bool)preg);", __func__, #TYPE, #TYPE1); \
        (void)(tag2);                                                                                        \
        std::vector<uint8_t> tagList;                                                                        \
        GetTagList(src, dst, tagList, castSatMap.at(tag0), castPpMap.at(tag1));                              \
        CastCompute<TYPE, TYPE1>(#TYPE, #TYPE1, dst, src, preg, tagList, GetVcvtInstr);                      \
    }

#define REGISTER_VEC_CAST_RND_SAT_PART_MASK_MODE(INTRI, TYPE, TYPE1)                                           \
    void INTRI(TYPE &dst, TYPE1 src, vector_bool preg, int32_t tag0, int32_t tag1, int32_t tag2, int32_t tag3) \
    {                                                                                                          \
        ASCENDC_LOG(ASCENDC_LOG_DEBUG, "%s((%s)dst, (%s)src, (vector_bool)preg);", __func__, #TYPE, #TYPE1);   \
        (void)(tag3);                                                                                          \
        std::vector<uint8_t> tagList;                                                                          \
        GetTagList(src, dst, tagList, castRndMap.at(tag0), castSatMap.at(tag1), castPartMap.at(tag2));         \
        CastCompute<TYPE, TYPE1>(#TYPE, #TYPE1, dst, src, preg, tagList, GetVcvtInstr);                        \
    }

#define REGISTER_VEC_CAST_RND_SAT_MASK_MODE(INTRI, TYPE, TYPE1)                                              \
    void INTRI(TYPE &dst, TYPE1 src, vector_bool preg, int32_t tag0, int32_t tag1, int32_t tag2)             \
    {                                                                                                        \
        ASCENDC_LOG(ASCENDC_LOG_DEBUG, "%s((%s)dst, (%s)src, (vector_bool)preg);", __func__, #TYPE, #TYPE1); \
        (void)(tag2);                                                                                        \
        std::vector<uint8_t> tagList;                                                                        \
        GetTagList(src, dst, tagList, castRndMap.at(tag0), castSatMap.at(tag1));                             \
        CastCompute<TYPE, TYPE1>(#TYPE, #TYPE1, dst, src, preg, tagList, GetVcvtInstr);                      \
    }

#define REGISTER_VEC_CAST_SAT_RND_MASK_MODE(INTRI, TYPE, TYPE1)                                              \
    void INTRI(TYPE &dst, TYPE1 src, vector_bool preg, int32_t tag0, int32_t tag1, int32_t tag2)             \
    {                                                                                                        \
        ASCENDC_LOG(ASCENDC_LOG_DEBUG, "%s((%s)dst, (%s)src, (vector_bool)preg);", __func__, #TYPE, #TYPE1); \
        (void)(tag2);                                                                                        \
        std::vector<uint8_t> tagList;                                                                        \
        GetTagList(src, dst, tagList, castRndMap.at(tag1), castSatMap.at(tag0));                             \
        CastCompute<TYPE, TYPE1>(#TYPE, #TYPE1, dst, src, preg, tagList, GetVcvtInstr);                      \
    }

#define REGISTER_VEC_CAST_RND_PART_MASK_MODE(INTRI, TYPE, TYPE1)                                             \
    void INTRI(TYPE &dst, TYPE1 src, vector_bool preg, int32_t tag0, int32_t tag1, int32_t tag2)             \
    {                                                                                                        \
        ASCENDC_LOG(ASCENDC_LOG_DEBUG, "%s((%s)dst, (%s)src, (vector_bool)preg);", __func__, #TYPE, #TYPE1); \
        (void)(tag2);                                                                                        \
        std::vector<uint8_t> tagList;                                                                        \
        GetTagList(src, dst, tagList, castRndMap.at(tag0), castPartMap.at(tag1));                            \
        CastCompute<TYPE, TYPE1>(#TYPE, #TYPE1, dst, src, preg, tagList, GetVcvtInstr);                      \
    }

#define REGISTER_VEC_CAST_RND_MASK_MODE(INTRI, TYPE, TYPE1)                                                  \
    void INTRI(TYPE &dst, TYPE1 src, vector_bool preg, int32_t tag0, int32_t tag1)                           \
    {                                                                                                        \
        ASCENDC_LOG(ASCENDC_LOG_DEBUG, "%s((%s)dst, (%s)src, (vector_bool)preg);", __func__, #TYPE, #TYPE1); \
        (void)(tag1);                                                                                        \
        std::vector<uint8_t> tagList;                                                                        \
        GetTagList(src, dst, tagList, castRndMap.at(tag0));                                                  \
        CastCompute<TYPE, TYPE1>(#TYPE, #TYPE1, dst, src, preg, tagList, GetVcvtInstr);                      \
    }

#define REGISTER_VEC_CAST_RND_SAT_PP_MASK_MODE(INTRI, TYPE, TYPE1)                                             \
    void INTRI(TYPE &dst, TYPE1 src, vector_bool preg, int32_t tag0, int32_t tag1, int32_t tag2, int32_t tag3) \
    {                                                                                                          \
        ASCENDC_LOG(ASCENDC_LOG_DEBUG, "%s((%s)dst, (%s)src, (vector_bool)preg);", __func__, #TYPE, #TYPE1);   \
        (void)(tag3);                                                                                          \
        std::vector<uint8_t> tagList;                                                                          \
        GetTagList(src, dst, tagList, castRndMap.at(tag0), castSatMap.at(tag1), castPpMap.at(tag2));           \
        CastCompute<TYPE, TYPE1>(#TYPE, #TYPE1, dst, src, preg, tagList, GetVcvtInstr);                        \
    }

#define REGISTER_VEC_CAST_3_TAG(INTRI, TYPE, TYPE1)                                                 \
    void INTRI(TYPE& dst, TYPE1 src, vector_bool preg, Literal tag0, Literal tag1, Literal tag2)    \
    {                                                                                               \
        ASCENDC_LOG(ASCENDC_LOG_DEBUG,                                                              \
            "%s((%s)dst, (%s)src, (vector_bool)preg);",                                             \
            __func__, #TYPE, #TYPE1);                                                               \
        std::vector<uint8_t> tagList;                                                               \
        GetTagList(src, dst, tagList, tag0, tag1, tag2);                                            \
        CastCompute<TYPE, TYPE1>(#TYPE, #TYPE1, dst, src, preg, tagList, GetVcvtInstr);             \
    }

#define REGISTER_VEC_CAST_4_TAG(INTRI, TYPE, TYPE1)                                                            \
    void INTRI(TYPE &dst, TYPE1 src, vector_bool preg, Literal tag0, Literal tag1, Literal tag2, Literal tag3) \
    {                                                                                                          \
        ASCENDC_LOG(ASCENDC_LOG_DEBUG, "%s((%s)dst, (%s)src, (vector_bool)preg);", __func__, #TYPE, #TYPE1);   \
        std::vector<uint8_t> tagList;                                                                          \
        GetTagList(src, dst, tagList, tag0, tag1, tag2, tag3);                                                 \
        CastCompute<TYPE, TYPE1>(#TYPE, #TYPE1, dst, src, preg, tagList, GetVcvtInstr);                        \
    }

#define REGISTER_VEC_VTRC(INTRI, TYPE)                                                              \
    void INTRI(TYPE& dst, TYPE src, Literal mode, vector_bool preg)                                 \
    {                                                                                               \
        ASCENDC_LOG(ASCENDC_LOG_DEBUG,                                                              \
            "%s((%s)dst, (%s)src, (vector_bool)preg);",                                             \
            __func__, #TYPE, #TYPE);                                                                \
        std::vector<uint8_t> tagList;                                                               \
        GetTagList(src, dst, tagList, mode);                                                        \
        CastCompute<TYPE, TYPE>(#TYPE, #TYPE, dst, src, preg, tagList, GetVtrcInstr);               \
    }

#define REGISTER_VEC_VTRC_RND_MASK(INTRI, TYPE)                                                             \
    void INTRI(TYPE &dst, TYPE src, int32_t tag0, vector_bool preg, int32_t tag1)                           \
    {                                                                                                       \
        ASCENDC_LOG(ASCENDC_LOG_DEBUG, "%s((%s)dst, (%s)src, (vector_bool)preg);", __func__, #TYPE, #TYPE); \
        (void)(tag1);                                                                                       \
        std::vector<uint8_t> tagList;                                                                       \
        GetTagList(src, dst, tagList, castRndMap.at(tag0));                                                 \
        CastCompute<TYPE, TYPE>(#TYPE, #TYPE, dst, src, preg, tagList, GetVtrcInstr);                       \
    }

#define REGISTER_VEC_CAST_RND_PP_MASK_MODE(INTRI, TYPE, TYPE1)                                             \
    void INTRI(TYPE &dst, TYPE1 src, vector_bool preg, int32_t tag0, int32_t tag1, int32_t tag2)             \
    {                                                                                                        \
        ASCENDC_LOG(ASCENDC_LOG_DEBUG, "%s((%s)dst, (%s)src, (vector_bool)preg);", __func__, #TYPE, #TYPE1); \
        (void)(tag2);                                                                                        \
        std::vector<uint8_t> tagList;                                                                        \
        GetTagList(src, dst, tagList, castRndMap.at(tag0), castPpMap.at(tag1));                            \
        CastCompute<TYPE, TYPE1>(#TYPE, #TYPE1, dst, src, preg, tagList, GetVcvtInstr);                      \
    }

REGISTER_VEC_CAST_1_TAG(vcvt, vector_u16, vector_u8);
REGISTER_VEC_CAST_1_TAG(vcvt, vector_f16, vector_u8);
REGISTER_VEC_CAST_1_TAG(vcvt, vector_s16, vector_s8);
REGISTER_VEC_CAST_1_TAG(vcvt, vector_f16, vector_s8);
REGISTER_VEC_CAST_1_TAG(vcvt, vector_u32, vector_u16);
REGISTER_VEC_CAST_1_TAG(vcvt, vector_u32, vector_s16);
REGISTER_VEC_CAST_1_TAG(vcvt, vector_s32, vector_s16);
REGISTER_VEC_CAST_1_TAG(vcvt, vector_u32, vector_u8);
REGISTER_VEC_CAST_1_TAG(vcvt, vector_s32, vector_s8);
REGISTER_VEC_CAST_1_TAG(vcvt, vector_f32, vector_f8e5m2);
REGISTER_VEC_CAST_1_TAG(vcvt, vector_f32, vector_f8e4m3);
REGISTER_VEC_CAST_1_TAG(vcvt, vector_f32, vector_hif8);
REGISTER_VEC_CAST_1_TAG(vcvt, vector_f16, vector_hif8);
REGISTER_VEC_CAST_1_TAG(vcvt, vector_f32, vector_f16);
REGISTER_VEC_CAST_1_TAG(vcvt, vector_f32, vector_bf16);
REGISTER_VEC_CAST_1_TAG(vcvt, vector_f32, vector_s16);
REGISTER_VEC_CAST_1_TAG(vcvt, vector_s64, vector_s32);
REGISTER_VEC_CAST_1_TAG(vcvt, vector_f16, vector_s16);
REGISTER_VEC_CAST_1_TAG(vcvt, vector_f32, vector_s32);

REGISTER_VEC_CAST_3_TAG(vcvt, vector_f8e5m2, vector_f32);
REGISTER_VEC_CAST_3_TAG(vcvt, vector_f8e4m3, vector_f32);
REGISTER_VEC_CAST_3_TAG(vcvt, vector_hif8, vector_f32);
REGISTER_VEC_CAST_3_TAG(vcvt, vector_hif8, vector_f16);
REGISTER_VEC_CAST_3_TAG(vcvt, vector_s32, vector_bf16);
REGISTER_VEC_CAST_3_TAG(vcvt, vector_s64, vector_f32);
REGISTER_VEC_CAST_3_TAG(vcvt, vector_u8, vector_f16);
REGISTER_VEC_CAST_3_TAG(vcvt, vector_s8, vector_f16);
REGISTER_VEC_CAST_3_TAG(vcvt, vector_f16, vector_f32);
REGISTER_VEC_CAST_3_TAG(vcvt, vector_bf16, vector_f32);
REGISTER_VEC_CAST_3_TAG(vcvt, vector_s16, vector_f32);

REGISTER_VEC_CAST_2_TAG(vcvt, vector_f32, vector_f16);
REGISTER_VEC_CAST_2_TAG(vcvt, vector_s32, vector_f32);
REGISTER_VEC_CAST_2_TAG(vcvt, vector_s16, vector_f16);
REGISTER_VEC_CAST_2_TAG(vcvt, vector_s32, vector_f16);
REGISTER_VEC_CAST_2_TAG(vcvt, vector_u8, vector_u16);
REGISTER_VEC_CAST_2_TAG(vcvt, vector_u8, vector_s16);
REGISTER_VEC_CAST_2_TAG(vcvt, vector_u8, vector_u32);
REGISTER_VEC_CAST_2_TAG(vcvt, vector_u8, vector_s32);
REGISTER_VEC_CAST_2_TAG(vcvt, vector_u16, vector_u32);
REGISTER_VEC_CAST_2_TAG(vcvt, vector_u16, vector_s32);
REGISTER_VEC_CAST_2_TAG(vcvt, vector_s16, vector_u32);
REGISTER_VEC_CAST_2_TAG(vcvt, vector_s16, vector_s32);
REGISTER_VEC_CAST_2_TAG(vcvt, vector_s32, vector_s64);
REGISTER_VEC_CAST_2_TAG(vcvt, vector_f32, vector_s64);

REGISTER_VEC_CAST_PART_MASK_MODE(vcvt, vector_f32, vector_f16);
REGISTER_VEC_CAST_PART_MASK_MODE(vcvt, vector_f32, vector_bf16);
REGISTER_VEC_CAST_PART_MASK_MODE(vcvt, vector_u16, vector_u8);
REGISTER_VEC_CAST_PART_MASK_MODE(vcvt, vector_s16, vector_s8);
REGISTER_VEC_CAST_PART_MASK_MODE(vcvt, vector_u32, vector_u16);
REGISTER_VEC_CAST_PART_MASK_MODE(vcvt, vector_u32, vector_s16);
REGISTER_VEC_CAST_PART_MASK_MODE(vcvt, vector_s32, vector_s16);
REGISTER_VEC_CAST_PART_MASK_MODE(vcvt, vector_s64, vector_s32);
REGISTER_VEC_CAST_PART_MASK_MODE(vcvt, vector_f16, vector_u8);
REGISTER_VEC_CAST_PART_MASK_MODE(vcvt, vector_f16, vector_s8);
REGISTER_VEC_CAST_PART_MASK_MODE(vcvt, vector_f32, vector_s16);
REGISTER_VEC_CAST_PART_MASK_MODE(vcvt, vector_f16, vector_hif8);

REGISTER_VEC_CAST_SAT_PART_MASK_MODE(vcvt, vector_u8, vector_u16);
REGISTER_VEC_CAST_SAT_PART_MASK_MODE(vcvt, vector_u8, vector_s16);
REGISTER_VEC_CAST_SAT_PART_MASK_MODE(vcvt, vector_u16, vector_u32);
REGISTER_VEC_CAST_SAT_PART_MASK_MODE(vcvt, vector_s16, vector_u32);
REGISTER_VEC_CAST_SAT_PART_MASK_MODE(vcvt, vector_u16, vector_s32);
REGISTER_VEC_CAST_SAT_PART_MASK_MODE(vcvt, vector_s16, vector_s32);
REGISTER_VEC_CAST_SAT_PART_MASK_MODE(vcvt, vector_s32, vector_s64);

REGISTER_VEC_CAST_PP_MASK_MODE(vcvt, vector_u32, vector_u8);
REGISTER_VEC_CAST_PP_MASK_MODE(vcvt, vector_s32, vector_s8);
REGISTER_VEC_CAST_PP_MASK_MODE(vcvt, vector_f32, vector_hif8);
REGISTER_VEC_CAST_PP_MASK_MODE(vcvt, vector_f32, vector_f8e4m3);
REGISTER_VEC_CAST_PP_MASK_MODE(vcvt, vector_f32, vector_f8e5m2);
REGISTER_VEC_CAST_PP_MASK_MODE(vcvt, vector_bf16, vector_f4e2m1x2);
REGISTER_VEC_CAST_PP_MASK_MODE(vcvt, vector_bf16, vector_f4e1m2x2);
REGISTER_VEC_CAST_PP_MASK_MODE(vcvt_s42f16, vector_f16, vector_s4x2);
REGISTER_VEC_CAST_PP_MASK_MODE(vcvt_s42bf16, vector_bf16, vector_s4x2);
REGISTER_VEC_CAST_PP_MASK_MODE(vcvt_s42s16, vector_s16, vector_s4x2);

REGISTER_VEC_CAST_SAT_PP_MASK_MODE(vcvt, vector_u8, vector_u32);
REGISTER_VEC_CAST_SAT_PP_MASK_MODE(vcvt, vector_u8, vector_s32);

REGISTER_VEC_CAST_RND_SAT_PART_MASK_MODE(vcvt, vector_s16, vector_f32);
REGISTER_VEC_CAST_RND_SAT_PART_MASK_MODE(vcvt, vector_u8, vector_f16);
REGISTER_VEC_CAST_RND_SAT_PART_MASK_MODE(vcvt, vector_s8, vector_f16);
REGISTER_VEC_CAST_RND_SAT_PART_MASK_MODE(vcvt, vector_s32, vector_bf16);
REGISTER_VEC_CAST_RND_SAT_PART_MASK_MODE(vcvt, vector_s64, vector_f32);
REGISTER_VEC_CAST_RND_SAT_PART_MASK_MODE(vcvt, vector_f16, vector_f32);
REGISTER_VEC_CAST_RND_SAT_PART_MASK_MODE(vcvt, vector_bf16, vector_f32);
REGISTER_VEC_CAST_RND_SAT_PART_MASK_MODE(vcvt, vector_hif8, vector_f16);

REGISTER_VEC_CAST_RND_SAT_MASK_MODE(vcvt, vector_s32, vector_f32);
REGISTER_VEC_CAST_RND_SAT_MASK_MODE(vcvt, vector_s16, vector_f16);

REGISTER_VEC_CAST_RND_PART_MASK_MODE(vcvt, vector_s32, vector_f16);
REGISTER_VEC_CAST_RND_PART_MASK_MODE(vcvt, vector_f32, vector_s64);

REGISTER_VEC_CAST_RND_MASK_MODE(vcvt, vector_f16, vector_s16);
REGISTER_VEC_CAST_RND_MASK_MODE(vcvt, vector_f32, vector_s32);
REGISTER_VEC_CAST_RND_MASK_MODE(vcvt, vector_bf16, vector_f16);

REGISTER_VEC_CAST_RND_SAT_PP_MASK_MODE(vcvt, vector_hif8, vector_f32);
REGISTER_VEC_CAST_RND_SAT_PP_MASK_MODE(vcvt, vector_f8e4m3, vector_f32);
REGISTER_VEC_CAST_RND_SAT_PP_MASK_MODE(vcvt, vector_f8e5m2, vector_f32);
REGISTER_VEC_CAST_RND_SAT_PP_MASK_MODE(vcvt_f162s4, vector_s4x2, vector_f16);

REGISTER_VEC_CAST_SAT_RND_MASK_MODE(vcvt, vector_f16, vector_bf16);

REGISTER_VEC_CAST_RND_PP_MASK_MODE(vcvt, vector_f4e2m1x2, vector_bf16);
REGISTER_VEC_CAST_RND_PP_MASK_MODE(vcvt, vector_f4e1m2x2, vector_bf16);

REGISTER_VEC_CAST_4_TAG(vcvt, vector_s64, vector_f32);
REGISTER_VEC_CAST_4_TAG(vcvt, vector_f16, vector_f32);

REGISTER_VEC_CAST_PART_2_TAG_NO_MASK(vcvt, vector_u8, vector_u16);
REGISTER_VEC_CAST_PART_2_TAG_NO_MASK(vcvt, vector_u8, vector_s16);
REGISTER_VEC_CAST_PART_2_TAG_NO_MASK(vcvt, vector_u16, vector_u32);
REGISTER_VEC_CAST_PART_2_TAG_NO_MASK(vcvt, vector_s16, vector_u32);
REGISTER_VEC_CAST_PART_2_TAG_NO_MASK(vcvt, vector_u16, vector_s32);
REGISTER_VEC_CAST_PART_2_TAG_NO_MASK(vcvt, vector_s16, vector_s32);

REGISTER_VEC_CAST_PART_1_TAG_NO_MASK(vcvt, vector_u16, vector_u8);
REGISTER_VEC_CAST_PART_1_TAG_NO_MASK(vcvt, vector_s16, vector_s8);
REGISTER_VEC_CAST_PART_1_TAG_NO_MASK(vcvt, vector_u32, vector_u16);
REGISTER_VEC_CAST_PART_1_TAG_NO_MASK(vcvt, vector_u32, vector_s16);
REGISTER_VEC_CAST_PART_1_TAG_NO_MASK(vcvt, vector_s32, vector_s16);

REGISTER_VEC_CAST_PP_1_TAG_NO_MASK(vcvt, vector_u32, vector_u8);
REGISTER_VEC_CAST_PP_1_TAG_NO_MASK(vcvt, vector_s32, vector_s8);

REGISTER_VEC_CAST_PP_2_TAG_NO_MASK(vcvt, vector_u8, vector_u32);
REGISTER_VEC_CAST_PP_2_TAG_NO_MASK(vcvt, vector_u8, vector_s32);

REGISTER_VEC_VTRC(vtrc, vector_f32);
REGISTER_VEC_VTRC_RND_MASK(vtrc, vector_f32);
REGISTER_VEC_VTRC_RND_MASK(vtrc, vector_f16);
REGISTER_VEC_VTRC_RND_MASK(vtrc, vector_bf16);
} // namespace AscendC
