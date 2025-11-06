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
 * \file kernel_process_lock.cpp
 * \brief
 */
#if ASCENDC_CPU_DEBUG
#include "kernel_process_lock.h"
#include <sys/mman.h>
#include <cstdint>
#include <cerrno>
#include <csignal>
#include "stub_def.h"
#include "ascendc_log.h"
namespace AscendC {
ProcessLock* ProcessLock::processLock = nullptr;
void ProcessLock::Init()
{
    pthread_rwlockattr_init(&attr);
    pthread_rwlockattr_setpshared(&attr, PTHREAD_PROCESS_SHARED);
    pthread_rwlock_init(&lock, &attr);
}
void ProcessLock::UnInit()
{
    pthread_rwlock_destroy(&lock);
    pthread_rwlockattr_destroy(&attr);
}
int ProcessLock::Write()
{
    return pthread_rwlock_wrlock(&lock);
}
int ProcessLock::Unlock()
{
    return pthread_rwlock_unlock(&lock);
}

ProcessLock* ProcessLock::CreateLock()
{
    if (processLock == nullptr) {
        processLock =
            (ProcessLock*)mmap(nullptr, sizeof(ProcessLock), PROT_READ | PROT_WRITE, MAP_SHARED | MAP_ANON, -1, 0);
        if (static_cast<int>(reinterpret_cast<intptr_t>(processLock)) == -1) {
            ASCENDC_LOG(ASCENDC_LOG_ERROR, "CreateLock Fail : ProcessLock map fail. Error Code : %d", errno);
            raise(SIGABRT);
        } else {
            processLock->Init();
        }
    }
    return processLock;
}
void ProcessLock::FreeLock()
{
    if (processLock == nullptr) {
        return;
    }
    processLock->UnInit();
    if (munmap(processLock, sizeof(ProcessLock)) == -1) {
        ASCENDC_LOG(ASCENDC_LOG_ERROR,
            "FreeLock Fail : ProcessLock unmap fail. Error Code : %d",
            errno);
    }
    processLock = nullptr;
}
ProcessLock::~ProcessLock()
{
    if (processLock == nullptr) {
        return;
    }
    pthread_rwlock_destroy(&lock);
    pthread_rwlockattr_destroy(&attr);
}
} // namespace AscendC
#endif // ASCENDC_CPU_DEBUG
