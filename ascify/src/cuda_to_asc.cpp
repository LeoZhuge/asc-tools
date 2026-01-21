/*
Copyright (c) 2015 - present Advanced Micro Devices, Inc. All rights reserved.

Permission is hereby granted, free of charge, to any person obtaining a copy
of this software and associated documentation files (the "Software"), to deal
in the Software without restriction, including without limitation the rights
to use, copy, modify, merge, publish, distribute, sublicense, and/or sell
copies of the Software, and to permit persons to whom the Software is
furnished to do so, subject to the following conditions:

The above copyright notice and this permission notice shall be included in
all copies or substantial portions of the Software.

THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT.  IN NO EVENT SHALL THE
AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN
THE SOFTWARE.

Modified by Huawei Technologies Co., Ltd. on 2025-12-27
Modifications: translate CUDA source kernel code into pure simt
*/

#include "cuda_to_asc.h"

// Maps CUDA header names to ASCIFY header names
const std::map <llvm::StringRef, ascCounter> CUDA_INCLUDE_MAP {
  // CUDA includes
  {"device_functions.h", {"device_functions.h", CONV_INCLUDE, API_RUNTIME, 0}},
  {"cuda_bf16.h"       , {"asc_bf16.h"        , CONV_INCLUDE, API_RUNTIME, 0}},
  {"cuda_fp16.h"       , {"asc_fp16.h"        , CONV_INCLUDE, API_RUNTIME, 0}},
};

const std::map<llvm::StringRef, ascCounter> &CUDA_RENAMES_MAP() {
  static std::map<llvm::StringRef, ascCounter> ret;
  if (!ret.empty())
    return ret;
  ret.insert(CUDA_DEVICE_FUNCTION_MAP.begin(), CUDA_DEVICE_FUNCTION_MAP.end());
  return ret;
};

const std::map<llvm::StringRef, cudaAPIUnsupportedVersions> &CUDA_UNSUPPORTED_VER_MAP() {
  static std::map<llvm::StringRef, cudaAPIUnsupportedVersions> ret;
  if (!ret.empty())
    return ret;
  return ret;
};