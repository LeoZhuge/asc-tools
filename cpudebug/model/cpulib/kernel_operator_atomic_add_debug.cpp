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
 * \file kernel_operator_atomic_add_debug.cpp
 * \brief
 */
#if defined(ASCENDC_CPU_DEBUG)
#include <bitset>
#include <string>
#include "kernel_utils.h"
#include "ascendc_log.h"
#include "kernel_process_lock.h"
#include "simt_api/dav_c310/kernel_simt_cpu.h"
#include "stub_def.h"
#endif

namespace AscendC {
#if defined(ASCENDC_CPU_DEBUG)
template <typename T>
T AtomicAddCompute(__gm__ T *address, T val)
{
    T ret;
    ProcessLock::GetProcessLock()->Write();
    ret = *address;
    Simt::ThreadBlock::GetBlockInstance().AtomicOp([address, val]() { *address += val; });
    ProcessLock::GetProcessLock()->Unlock();
    return ret;
}

template <typename T>
T AtomicMaxCompute(__gm__ T *address, T val)
{
    T ret;
    ProcessLock::GetProcessLock()->Write();
    ret = *address;
    Simt::ThreadBlock::GetBlockInstance().AtomicOp([address, val]() {
        if (*address < val) {
            *address = val;
        }
    });
    ProcessLock::GetProcessLock()->Unlock();
    return ret;
}

template <typename T>
T AtomicMinCompute(__gm__ T *address, T val)
{
    T ret;
    ProcessLock::GetProcessLock()->Write();
    ret = *address;
    Simt::ThreadBlock::GetBlockInstance().AtomicOp([address, val]() {
        if (*address > val) {
            *address = val;
        }
    });
    ProcessLock::GetProcessLock()->Unlock();
    return ret;
}

template <typename T>
T AtomicExchCompute(__gm__ T *address, T val)
{
    T ret;
    ProcessLock::GetProcessLock()->Write();
    ret = *address;
    Simt::ThreadBlock::GetBlockInstance().AtomicOp([address, val]() { *address = val; });
    ProcessLock::GetProcessLock()->Unlock();
    return ret;
}

template <typename T>
T AtomicCasCompute(__gm__ T *address, T compare, T val)
{
    T ret;
    ProcessLock::GetProcessLock()->Write();
    ret = *address;
    Simt::ThreadBlock::GetBlockInstance().AtomicOp([address, compare, val]() {
        if (*address == compare) {
            *address = val;
        }
    });
    ProcessLock::GetProcessLock()->Unlock();
    return ret;
}

#define REGISTER_ATOMIC_ADD(INTRI, TYPE)                                        \
    TYPE INTRI(__gm__ TYPE *dst, TYPE val)                                      \
    {                                                                           \
        ASCENDC_LOG(ASCENDC_LOG_DEBUG,                                          \
            "%s((%s)dst, (%s)val);",                                            \
            __func__, #TYPE, #TYPE);                                            \
        return AtomicAddCompute<TYPE>(dst, val);                                \
    }

#if defined (__NPU_ARCH__) && ((__NPU_ARCH__ == 3101) || (__NPU_ARCH__ == 5102))
REGISTER_ATOMIC_ADD(atomicAdd, uint32_t);
REGISTER_ATOMIC_ADD(atomicAdd, int32_t);
REGISTER_ATOMIC_ADD(atomicAdd, uint64_t);
REGISTER_ATOMIC_ADD(atomicAdd, int64_t);
REGISTER_ATOMIC_ADD(atomicAdd, float);
#endif

#define REGISTER_ATOMIC_MAX(INTRI, TYPE)                                        \
    TYPE INTRI(__gm__ TYPE *dst, TYPE val)                                      \
    {                                                                           \
        ASCENDC_LOG(ASCENDC_LOG_DEBUG,                                          \
            "%s((%s)dst, (%s)val);",                                            \
            __func__, #TYPE, #TYPE);                                            \
        return AtomicMaxCompute<TYPE>(dst, val);                                \
    }

#if defined (__NPU_ARCH__) && ((__NPU_ARCH__ == 3101) || (__NPU_ARCH__ == 5102))
REGISTER_ATOMIC_MAX(atomicMax, uint32_t);
REGISTER_ATOMIC_MAX(atomicMax, int32_t);
REGISTER_ATOMIC_MAX(atomicMax, uint64_t);
REGISTER_ATOMIC_MAX(atomicMax, int64_t);
REGISTER_ATOMIC_MAX(atomicMax, float);
#endif

#define REGISTER_ATOMIC_MIN(INTRI, TYPE)                                        \
    TYPE INTRI(__gm__ TYPE *dst, TYPE val)                                      \
    {                                                                           \
        ASCENDC_LOG(ASCENDC_LOG_DEBUG,                                          \
            "%s((%s)dst, (%s)val);",                                            \
            __func__, #TYPE, #TYPE);                                            \
        return AtomicMinCompute<TYPE>(dst, val);                                \
    }

#if defined (__NPU_ARCH__) && ((__NPU_ARCH__ == 3101) ||(__NPU_ARCH__ == 5102))
REGISTER_ATOMIC_MIN(atomicMin, uint32_t);
REGISTER_ATOMIC_MIN(atomicMin, int32_t);
REGISTER_ATOMIC_MIN(atomicMin, uint64_t);
REGISTER_ATOMIC_MIN(atomicMin, int64_t);
REGISTER_ATOMIC_MIN(atomicMin, float);
#endif

#define REGISTER_ATOMIC_EXCH(INTRI, TYPE)                                       \
    TYPE INTRI(__gm__ TYPE *dst, TYPE val)                                      \
    {                                                                           \
        ASCENDC_LOG(ASCENDC_LOG_DEBUG,                                          \
            "%s((%s)dst, (%s)val);",                                            \
        __func__, #TYPE, #TYPE);                                                \
        return AtomicExchCompute<TYPE>(dst, val);                               \
    }

#if defined (__NPU_ARCH__) && ((__NPU_ARCH__ == 3101) ||(__NPU_ARCH__ == 5102))
REGISTER_ATOMIC_EXCH(atomicExch, uint32_t);
REGISTER_ATOMIC_EXCH(atomicExch, uint64_t);
#endif

#define REGISTER_ATOMIC_CAS(INTRI, TYPE)                                        \
    TYPE INTRI(__gm__ TYPE *dst, TYPE val1, TYPE val2)                          \
    {                                                                           \
        ASCENDC_LOG(ASCENDC_LOG_DEBUG,                                          \
            "%s((%s)dst, (%s)val1, (%s)val2);",                                 \
            __func__, #TYPE, #TYPE, #TYPE);                                     \
        return AtomicCasCompute<TYPE>(dst, val1, val2);                         \
    }

#if defined (__NPU_ARCH__) && ((__NPU_ARCH__ == 3101) ||(__NPU_ARCH__ == 5102))
REGISTER_ATOMIC_CAS(atomicCAS, uint32_t);
REGISTER_ATOMIC_CAS(atomicCAS, uint64_t);
#endif

#endif
} // namespace AscendC