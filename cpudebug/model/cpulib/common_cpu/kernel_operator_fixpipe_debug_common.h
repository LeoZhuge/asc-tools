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
 * \file kernel_operator_fixpipe_debug_common.h
 * \brief
 */

#ifndef KERNEL_OPERATOR_FIXPIPE_DEBUG_COMMON_H
#define KERNEL_OPERATOR_FIXPIPE_DEBUG_COMMON_H
#include "ascendc_log.h"
namespace AscendC {
template <typename SrcT> uint8_t InferSrcType()
{
    uint8_t srcType = 0b00;
    if (std::is_same<SrcT, int32_t>::value) {
        srcType = 0b01;
    }
    if (std::is_same<SrcT, float>::value) {
        srcType = 0b00;
    }
#if defined (__NPU_ARCH__) && ((__NPU_ARCH__ == 3003) || (__NPU_ARCH__ == 3103) || (__NPU_ARCH__ == 3113))
    if (std::is_same<SrcT, half>::value) {
        srcType = 0b10;
    }
#endif
    return srcType;
}

inline uint8_t InferDstPos(PVMemScope dstScope)
{
    uint8_t dstPos = 0;
    if (dstScope == PVMemScope::L1) {
        dstPos = 0b11; // 0b11->L1
    }
    if (dstScope == PVMemScope::OUT) {
        dstPos = 0b10; // 0b10->OUT
    }
    if (dstScope == PVMemScope::UB) {
        dstPos = 0b01; // 0b01->UB
    }
    return dstPos;
}
} // namespace AscendC
#endif