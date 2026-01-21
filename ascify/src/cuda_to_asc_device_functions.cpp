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

const std::map<llvm::StringRef, ascCounter> CUDA_DEVICE_FUNCTION_MAP {
  // TODO math functions;static math functions declared in device-functions.h;device functions;device double functions;SIMD functions;built-ins;fp16 functions;bfp16 functions;clock functions;common functions;fp128 functions;fp8 functions;fp6 functions;fp4 functions;intrinsics;vector functions
  // atomic functions
  {"atomicAdd", {"asc_atomic_add", CONV_DEVICE_FUNC, API_ATOMIC, 1}},
  {"atomicMin", {"asc_atomic_min", CONV_DEVICE_FUNC, API_ATOMIC, 1}},
  {"atomicMax", {"asc_atomic_max", CONV_DEVICE_FUNC, API_ATOMIC, 1}},
};