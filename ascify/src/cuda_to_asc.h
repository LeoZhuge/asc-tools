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

#pragma once

#include "llvm/ADT/StringRef.h"
#include <set>
#include <map>
#include "ascify_statistics.h"

// Maps CUDA header names to ASCIFY header names
extern const std::map<llvm::StringRef, ascCounter> CUDA_INCLUDE_MAP;

// Maps the names of CUDA Device functions to the corresponding ASCIFY functions
extern const std::map<llvm::StringRef, ascCounter> CUDA_DEVICE_FUNCTION_MAP;

/**
  * The union of all the above maps, except includes.
  *
  * This should be used rarely, but is still needed to convert macro definitions (which can
  * contain any combination of the above things). AST walkers can usually get away with just
  * looking in the lookup table for the type of element they are processing, however, saving
  * a great deal of time.
  */
const std::map<llvm::StringRef, ascCounter> &CUDA_RENAMES_MAP();

// The union of all the above maps.
const std::map<llvm::StringRef, cudaAPIversions> &CUDA_VERSIONS_MAP();

// The union of all the above maps.
const std::map<llvm::StringRef, cudaAPIUnsupportedVersions> &CUDA_UNSUPPORTED_VER_MAP();

namespace driver {
  enum CUDA_DRIVER_API_SECTIONS {
    DATA_TYPES = 1,
    ERROR = 2,
    INIT = 3,
    VERSION = 4,
    DEVICE = 5,
    DEVICE_DEPRECATED = 6,
    PRIMARY_CONTEXT = 7,
    CONTEXT = 8,
    CONTEXT_DEPRECATED = 9,
    MODULE = 10,
    MODULE_DEPRECATED = 11,
    LIBRARY = 12,
    MEMORY = 13,
    VIRTUAL_MEMORY = 14,
    ORDERED_MEMORY = 15,
    MULTICAST = 16,
    UNIFIED = 17,
    STREAM = 18,
    EVENT = 19,
    EXTERNAL_RES = 20,
    STREAM_MEMORY = 21,
    EXECUTION = 22,
    EXECUTION_DEPRECATED = 23,
    GRAPH = 24,
    OCCUPANCY = 25,
    TEXTURE_DEPRECATED = 26,
    SURFACE_DEPRECATED = 27,
    TEXTURE = 28,
    SURFACE = 29,
    TENSOR = 30,
    PEER = 31,
    GRAPHICS = 32,
    DRIVER_ENTRY_POINT = 33,
    COREDUMP = 34,
    GREEN_CONTEXT = 35,
    ERROR_LOG = 36,
    CHECKPOINTING = 37,
    PROFILER_DEPRECATED = 38,
    PROFILER = 39,
    OPENGL = 40,
    D3D9 = 41,
    D3D10 = 42,
    D3D11 = 43,
    VDPAU = 44,
    EGL = 45,
  };
}

namespace runtime {
  enum CUDA_RUNTIME_API_SECTIONS {
    DEVICE = 1,
    DEVICE_DEPRECATED = 2,
    ERROR = 3,
    STREAM = 4,
    EVENT = 5,
    EXTERNAL_RES = 6,
    EXECUTION = 7,
    EXECUTION_DEPRECATED = 8,
    OCCUPANCY = 9,
    MEMORY = 10,
    MEMORY_DEPRECATED = 11,
    ORDERED_MEMORY = 12,
    UNIFIED = 13,
    PEER = 14,
    OPENGL = 15,
    OPENGL_DEPRECATED = 16,
    D3D9 = 17,
    D3D9_DEPRECATED = 18,
    D3D10 = 19,
    D3D10_DEPRECATED = 20,
    D3D11 = 21,
    D3D11_DEPRECATED = 22,
    VDPAU = 23,
    EGL = 24,
    GRAPHICS = 25,
    TEXTURE = 26,
    SURFACE = 27,
    VERSION = 28,
    ERROR_LOG = 29,
    GRAPH = 30,
    DRIVER_ENTRY_POINT = 31,
    LIBRARY = 32,
    CPP = 33,
    DRIVER_INTERACT = 34,
    PROFILER = 35,
    DATA_TYPES = 36,
    EXECUTION_REMOVED = 37,
    TEXTURE_REMOVED = 38,
    SURFACE_REMOVED = 39,
    PROFILER_REMOVED = 40,
    THREAD_REMOVED = 41
  };
}

namespace blas {
  enum BLAS_API_SECTIONS {
    BLAS_DATA_TYPES = 1,
    CUDA_DATA_TYPES = 2,
    BLAS_LT_DATA_TYPES = 3,
    BLAS_HELPER = 4,
    BLAS_LEVEL_1 = 5,
    BLAS_LEVEL_2 = 6,
    BLAS_LEVEL_3 = 7,
    BLAS_EXT = 8,
    BLAS_LT = 9,
  };
}
