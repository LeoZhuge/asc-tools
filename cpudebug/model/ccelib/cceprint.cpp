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
 * \file cceprint.cpp
 * \brief
 */
#include <fstream>
#include <sstream>
#include <iostream>
#include <cstdlib>
#include <unistd.h>
#include <limits.h>
#include <sys/stat.h>
#include "stub_def.h"

namespace cceprint {
static std::ofstream g_cceStream = std::ofstream("/dev/null");

std::ofstream& GetCceStream(void)
{
    return g_cceStream;
}

void AscendCKernelBegin(const char* kernName, int32_t argn, uint64_t* argv)
{
    (void)kernName;
    for (int32_t i = 0; i < argn; i++) {
        std::ostringstream oss;
        oss << "arg" << i;
        AscendC::AddNameArg(static_cast<const char*>(oss.str().c_str()), argv[i]);
    }
}

void AscendCBlockBegin(int32_t blkidx, const char* kernName, int32_t argn, const uint64_t* argv)
{
    (void)argv;
    std::ostringstream oss;
    std::string coreType = (g_coreType == 0) ? "mix" : (g_coreType == 1 ? "cub" : "vec");
    if (g_cceStream.is_open()) {
        g_cceStream.close();
    }
    char* logPath = getenv("TIK_ICPU_LOG_DIR");
    if (logPath != nullptr) {
        char resolvedPath[PATH_MAX] = { 0 };
        if (realpath(logPath, resolvedPath) == nullptr) {
            std::cout << "warn: realpath return nullptr" << std::endl;
            return;
        }
        oss << resolvedPath << "/";
    }
    std::string pathName = "cceprint";
    // check if exist
    if (access(pathName.c_str(), F_OK) != 0) {
        int status = mkdir(pathName.c_str(), S_IRWXU | S_IRGRP); // 740
        if (status != 0) {
            return;
        }
    }
    oss << pathName << "/";
    oss << kernName << "_" << blkidx << "_" << sub_block_idx << "_" << coreType << ".cce";
    g_cceStream = std::ofstream(oss.str());
    g_cceStream << "extern \"C\" __global__ [aicore] void ";
    g_cceStream << kernName << "(";
    for (int32_t i = 0; i < argn; i++) {
        g_cceStream << "__gm__ uint8_t* __restrict__ arg" << i;
        if (i != argn - 1) {
            g_cceStream << ", ";
        }
    }
    g_cceStream << ") {" << std::endl;
}
void AscendCBlockEnd(int32_t blkidx, const char* kernName, int32_t argn, const uint64_t* argv)
{
    (void)argv;
    (void)argn;
    if (g_cceStream.is_open()) {
        g_cceStream << "}" << std::endl;
        g_cceStream.close();
    }
    std::ostringstream oss;
    std::string coreType = (g_coreType == 0) ? "mix" : (g_coreType == 1 ? "cub" : "vec");
    if (getenv("TIK_ICPU_LOG_DIR") != nullptr) {
        oss << getenv("TIK_ICPU_LOG_DIR") << "/";
    }
    std::string pathName = "cceprint";
    oss << pathName << "/";
    oss << kernName << "_" << blkidx << "_" << sub_block_idx << "_" << coreType << ".cce";
    if (access(oss.str().c_str(), F_OK) != 0) {
        return;
    }
    int ret = chmod(oss.str().c_str(), S_IRUSR);
    if (ret != 0) {
        std::cout << "chmod cce file failed" << std::endl;
    }
}
} // namespace cceprint
