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
 * \file instr_encoding.h
 * \brief
 */
#ifndef ASCENDC_INSTR_ENCODING_H
#define ASCENDC_INSTR_ENCODING_H
#ifdef __DAV_M200__
#include "encoding_DAV_M200.h"
#elif defined __DAV_C100__
#include "encoding_DAV_C100.h"
#elif defined __DAV_C220__
#include "encoding_DAV_C220.h"
#elif defined __DAV_M300__
#include "encoding_DAV_M300.h"
#elif defined (__NPU_ARCH__) && __NPU_ARCH__ == 3102
#include "encoding_DAV_M310.h"
#elif defined (__NPU_ARCH__) && (__NPU_ARCH__ == 3101)
#include "encoding_DAV_C310.h"
#elif defined (__NPU_ARCH__) && (__NPU_ARCH__ == 5102)
#include "encoding_DAV_510R2.h"
#elif defined (__NPU_ARCH__) && (__NPU_ARCH__ == 3003)
#include "encoding_DAV_L300.h"
#elif defined (__NPU_ARCH__) && (__NPU_ARCH__ == 3113)
#include "encoding_DAV_L311.h"
#endif
#endif // ASCENDC_INSTR_ENCODING_H