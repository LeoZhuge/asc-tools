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
 * \file ascendc_log.h
 * \brief
 */
#ifndef ASCENDC_MODULE_ASCENDC_LOG_H
#define ASCENDC_MODULE_ASCENDC_LOG_H
// #include "common/util/error_manager/error_manager.h"
#include "alog_pub.h"
#include "mmpa/mmpa_api.h"

#define ASCENDC_MODULE_NAME static_cast<int32_t>(ASCENDCKERNEL)
namespace AscendC {
enum class AscendCLogLevel {
    ASCENDC_LOG_DEBUG = 0,
    ASCENDC_LOG_INFO = 1,
    ASCENDC_LOG_WARN = 2,
    ASCENDC_LOG_ERROR = 3,
    ASCENDC_LOG_NULL = 4,
    ASCENDC_LOG_TRACE = 5,
    ASCENDC_LOG_OPLOG = 6,
    ASCENDC_LOG_EVENT = 0x10
};

#define ASCENDC_LOG(level, format, ...) ASCENDC_LOG_##level(format, ##__VA_ARGS__)

#define ASCENDC_LOG_ASCENDC_LOG_DEBUG(format, ...)                                                                     \
    do {                                                                                                               \
        if (AlogCheckDebugLevel(ASCENDC_MODULE_NAME, DLOG_DEBUG) == 1) {                                               \
            AlogRecord(ASCENDC_MODULE_NAME, DLOG_TYPE_DEBUG, DLOG_DEBUG,                                               \
                       " block_idx: %ld, core_type: %s %d %s: " format "\n", block_idx, g_strCoreType.c_str(),          \
                       mmGetTid(), __FUNCTION__, ##__VA_ARGS__);                                                       \
        }                                                                                                              \
    } while (0)

#define ASCENDC_LOG_ASCENDC_LOG_INFO(format, ...)                                                                      \
    do {                                                                                                               \
        if (AlogCheckDebugLevel(ASCENDC_MODULE_NAME, DLOG_INFO) == 1) {                                                \
            AlogRecord(ASCENDC_MODULE_NAME, DLOG_TYPE_DEBUG, DLOG_INFO,                                                \
                       " block_idx: %ld, core_type: %s %d %s: " format "\n", block_idx, g_strCoreType.c_str(),          \
                       mmGetTid(), __FUNCTION__, ##__VA_ARGS__);                                                       \
        }                                                                                                              \
    } while (0)

#define ASCENDC_LOG_ASCENDC_LOG_WARN(format, ...)                                                                      \
    do {                                                                                                               \
        if (AlogCheckDebugLevel(ASCENDC_MODULE_NAME, DLOG_WARN) == 1) {                                                \
            AlogRecord(ASCENDC_MODULE_NAME, DLOG_TYPE_DEBUG, DLOG_WARN,                                                \
                       " block_idx: %ld, core_type: %s %d %s: " format "\n", block_idx, g_strCoreType.c_str(),          \
                       mmGetTid(), __FUNCTION__, ##__VA_ARGS__);                                                       \
        }                                                                                                              \
    } while (0)

#define ASCENDC_LOG_ASCENDC_LOG_ERROR(format, ...)                                                                     \
    do {                                                                                                               \
        if (AlogCheckDebugLevel(ASCENDC_MODULE_NAME, DLOG_ERROR) == 1) {                                               \
            AlogRecord(ASCENDC_MODULE_NAME, DLOG_TYPE_DEBUG, DLOG_ERROR,                                               \
                       " block_idx: %ld, core_type: %s %d %s:" format "\n", block_idx, g_strCoreType.c_str(),         \
                       mmGetTid(), __FUNCTION__, ##__VA_ARGS__);   \
        }                                                                                                              \
    } while (0)

#define ASCENDC_LOG_ASCENDC_LOG_EVENT(format, ...)                                                                     \
    do {                                                                                                               \
        if (AlogCheckDebugLevel(ASCENDC_MODULE_NAME, DLOG_EVENT) == 1) {                                               \
            AlogRecord(ASCENDC_MODULE_NAME, DLOG_TYPE_DEBUG, DLOG_EVENT,                                               \
                       " block_idx: %ld, core_type: %s %d %s: " format "\n", block_idx, g_strCoreType.c_str(),          \
                       mmGetTid(), __FUNCTION__, ##__VA_ARGS__);                                                       \
        }                                                                                                              \
    } while (0)

} // namespace AscendC
#endif // ASCENDC_MODULE_ASCENDC_LOG_H