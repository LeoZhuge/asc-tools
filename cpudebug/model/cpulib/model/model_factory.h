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
 * \file model_factory.h
 * \brief
 */
#ifndef ASCENDC_MODEL_FACTORY_H
#define ASCENDC_MODEL_FACTORY_H
#if defined(__DAV_C100__) || defined(__DAV_M200__) || defined(__DAV_M200_VEC__)
#include "tik_pv_factory.h"
#elif defined(__DAV_M300__)
#include "ascend310B1_pv_factory.h"
#elif defined (__NPU_ARCH__) && __NPU_ARCH__ == 3102
#include "ascend610Lite_pv_factory.h"
#elif defined (__NPU_ARCH__) && (__NPU_ARCH__ == 3101)
#include "ascend910_9599_pv_factory.h"
#elif defined (__NPU_ARCH__) && (__NPU_ARCH__ == 5102)
#include "mc62cm12aa_pv_factory.h"
#elif defined (__NPU_ARCH__) && ((__NPU_ARCH__ == 3003) || (__NPU_ARCH__ == 3113))
#include "kirin_pv_factory.h"
#else
#include "k3_pv_factory.h"
#endif
#endif // ASCENDC_MODEL_FACTORY_H