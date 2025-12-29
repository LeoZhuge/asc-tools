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

#include <chrono>
#include <string>
#include <fstream>
#include <map>
#include <set>
#include <list>
#include <llvm/ADT/StringRef.h>
#include <llvm/Support/raw_ostream.h>
#if LLVM_VERSION_MAJOR > 3
#include "clang/Basic/Cuda.h"
#endif
#include "string_utils.h"

namespace chr = std::chrono;

enum ConvTypes {
  //  driver::UNKNOWN
  // runtime::UNKNOWN
  CONV_UNKNOWN = 0,
  //  driver::INIT
  CONV_INIT,
  //  driver::VERSION
  // runtime::VERSION
  CONV_VERSION,
  //  driver::DEVICE
  //  driver::DEVICE_DEPRECATED
  // runtime::DEVICE
  CONV_DEVICE,
  //  driver::PRIMARY_CONTEXT
  //  driver::CONTEXT
  //  driver::CONTEXT_DEPRECATED
  CONV_CONTEXT,
  //  driver::MODULE
  //  driver::MODULE_DEPRECATED
  CONV_MODULE,
  //  driver::LIBRARY
  CONV_LIBRARY,
  //  driver::MEMORY
  // runtime::MEMORY
  // runtime::MEMORY_DEPRECATED
  CONV_MEMORY,
  //  driver::VIRTUAL_MEMORY
  CONV_VIRTUAL_MEMORY,
  //  driver::ORDERED_MEMORY
  // runtime::ORDERED_MEMORY
  CONV_ORDERED_MEMORY,
  //  driver::MULTICAST
  CONV_MULTICAST,
  //  driver::UNIFIED
  // runtime::UNIFIED
  CONV_UNIFIED,
  //  driver::STREAM
  // runtime::STREAM
  CONV_STREAM,
  //  driver::EVENT
  // runtime::EVENT
  CONV_EVENT,
  //  driver::EXTERNAL_RES
  // runtime::EXTERNAL_RES
  CONV_EXTERNAL_RES,
  //  driver::STREAM_MEMORY
  CONV_STREAM_MEMORY,
  //  driver::EXECUTION
  //  driver::EXECUTION_DEPRECATED
  // runtime::EXECUTION
  // runtime::EXECUTION_REMOVED
  CONV_EXECUTION,
  //  driver::GRAPH
  // runtime::GRAPH
  CONV_GRAPH,
  //  driver::OCCUPANCY
  // runtime::OCCUPANCY
  CONV_OCCUPANCY,
  //  driver::TEXTURE_DEPRECATED
  //  driver::TEXTURE
  // runtime::TEXTURE
  // runtime::TEXTURE_REMOVED
  CONV_TEXTURE,
  //  driver::SURFACE_DEPRECATED
  //  driver::SURFACE
  // runtime::SURFACE
  // runtime::SURFACE_REMOVED
  CONV_SURFACE,
  //  driver::TENSOR
  CONV_TENSOR,
  //  driver::PEER
  // runtime::PEER
  CONV_PEER,
  //  driver::GRAPHICS
  // runtime::GRAPHICS
  CONV_GRAPHICS,
  //  driver::DRIVER_ENTRY_POINT
  // runtime::DRIVER_ENTRY_POINT
  CONV_DRIVER_ENTRY_POINT,
  // runtime::CPP
  CONV_CPP,
  //  driver::COREDUMP
  CONV_COREDUMP,
  //  driver::GREEN_CONTEXT
  CONV_GREEN_CONTEXT,
  //  driver::ERROR_LOG
  // runtime::ERROR_LOG
  CONV_ERROR_LOG,
  // runtime::DRIVER_INTERACT
  CONV_DRIVER_INTERACT,
  //  driver::PROFILER_DEPRECATED
  //  driver::PROFILER
  // runtime::PROFILER
  // runtime::PROFILER_REMOVED
  CONV_PROFILER,
  //  driver::OPENGL
  // runtime::OPENGL
  // runtime::OPENGL_DEPRECATED
  CONV_OPENGL,
  //  driver::D3D9
  // runtime::D3D9
  // runtime::D3D9_DEPRECATED
  CONV_D3D9,
  //  driver::D3D10
  // runtime::D3D10
  // runtime::D3D10_DEPRECATED
  CONV_D3D10,
  //  driver::D3D11
  // runtime::D3D11
  // runtime::D3D11_DEPRECATED
  CONV_D3D11,
  //  driver::VDPAU
  // runtime::VDPAU
  CONV_VDPAU,
  //  driver::EGL
  // runtime::EGL
  CONV_EGL,
  // runtime::THREAD_DEPRECATED
  CONV_THREAD,
  CONV_COMPLEX,
  CONV_LIB_FUNC,
  CONV_LIB_DEVICE_FUNC,
  CONV_DEVICE_FUNC,
  CONV_DEVICE_TYPE,
  CONV_INCLUDE,
  CONV_INCLUDE_CUDA_MAIN_H,
  CONV_INCLUDE_CUDA_MAIN_V2_H,
  CONV_TYPE,
  CONV_LITERAL,
  CONV_NUMERIC_LITERAL,
  CONV_DEFINE,
  CONV_EXTERN_SHARED,
  CONV_KERNEL_LAUNCH,
  CONV_LAST
};
constexpr int NUM_CONV_TYPES = (int) ConvTypes::CONV_LAST;

enum ApiTypes {
  API_UNKNOWN = 0,
  API_DRIVER,
  API_RUNTIME,
  API_COMPLEX,
  API_ATOMIC,
  API_LAST
};
constexpr int NUM_API_TYPES = (int) ApiTypes::API_LAST;

enum SupportDegree {
  FULL = 0x0,
  ASC_UNSUPPORTED = 0x1,
  ROC_UNSUPPORTED = 0x2,
  UNSUPPORTED = 0x4,
  CUDA_DEPRECATED = 0x8,
  ASC_DEPRECATED = 0x10,
  ROC_DEPRECATED = 0x20,
  DEPRECATED = 0x40,
  CUDA_REMOVED = 0x80,
  ASC_REMOVED = 0x100,
  ROC_REMOVED = 0x200,
  REMOVED = 0x400,
  ASC_EXPERIMENTAL = 0x800,
  ASC_SUPPORTED_V2_ONLY = 0x1000,
  CUDA_OVERLOADED = 0x2000,
  ASC_PARTIALLY_SUPPORTED = 0x4000,
  ROC_PARTIALLY_SUPPORTED = 0x8000,
};

enum cudaVersions {
  CUDA_0 = 0, // Unknown version
  CUDA_10 = 1000,
  CUDA_11 = 1010,
  CUDA_20 = 2000,
  CUDA_21 = 2010,
  CUDA_22 = 2020,
  CUDA_23 = 2030,
  CUDA_30 = 3000,
  CUDA_31 = 3010,
  CUDA_32 = 3020,
  CUDA_40 = 4000,
  CUDA_41 = 4010,
  CUDA_42 = 4020,
  CUDA_50 = 5000,
  CUDA_55 = 5050,
  CUDA_60 = 6000,
  CUDA_65 = 6050,
  CUDA_70 = 7000,
  CUDA_75 = 7050,
  CUDA_80 = 8000,
  CUDA_90 = 9000,
  CUDA_91 = 9010,
  CUDA_92 = 9020,
  CUDA_100 = 10000,
  CUDA_101 = 10010,
  CUDA_102 = 10020,
  CUDA_110 = 11000,
  CUDA_111 = 11010,
  CUDA_112 = 11020,
  CUDA_113 = 11030,
  CUDA_114 = 11040,
  CUDA_115 = 11050,
  CUDA_116 = 11060,
  CUDA_117 = 11070,
  CUDA_118 = 11080,
  CUDA_120 = 12000,
  CUDA_121 = 12010,
  CUDA_122 = 12020,
  CUDA_123 = 12030,
  CUDA_124 = 12040,
  CUDA_125 = 12050,
  CUDA_126 = 12060,
  CUDA_128 = 12080,
  CUDA_129 = 12090,
  CUDA_130 = 13000,
  CUDA_LATEST = CUDA_129,
  CUDA_PARTIALLY_SUPPORTED = CUDA_130,
  CUDNN_10 = 100,
  CUDNN_20 = 200,
  CUDNN_30 = 300,
  CUDNN_40 = 400,
  CUDNN_50 = 500,
  CUDNN_51 = 510,
  CUDNN_60 = 600,
  CUDNN_704 = 704,
  CUDNN_705 = 705,
  CUDNN_712 = 712,
  CUDNN_713 = 713,
  CUDNN_714 = 714,
  CUDNN_721 = 721,
  CUDNN_730 = 730,
  CUDNN_731 = 731,
  CUDNN_741 = 741,
  CUDNN_742 = 742,
  CUDNN_750 = 750,
  CUDNN_751 = 751,
  CUDNN_760 = 760,
  CUDNN_761 = 761,
  CUDNN_762 = 762,
  CUDNN_763 = 763,
  CUDNN_764 = 764,
  CUDNN_765 = 765,
  CUDNN_801 = 801,
  CUDNN_802 = 802,
  CUDNN_803 = 803,
  CUDNN_804 = 804,
  CUDNN_805 = 805,
  CUDNN_810 = 810,
  CUDNN_811 = 811,
  CUDNN_820 = 820,
  CUDNN_830 = 830,
  CUDNN_840 = 840,
  CUDNN_850 = 850,
  CUDNN_860 = 860,
  CUDNN_870 = 870,
  CUDNN_880 = 880,
  CUDNN_881 = 881,
  CUDNN_890 = 890,
  CUDNN_891 = 891,
  CUDNN_892 = 892,
  CUDNN_893 = 893,
  CUDNN_894 = 894,
  CUDNN_895 = 895,
  CUDNN_896 = 896,
  CUDNN_897 = 897,
  CUDNN_900 = 900,
  CUDNN_910 = 910,
  CUDNN_920 = 920,
  CUDNN_930 = 930,
  CUDNN_940 = 940,
  CUDNN_950 = 950,
  CUDNN_960 = 960,
  CUDNN_970 = 970,
  CUDNN_980 = 980,
  CUDNN_990 = 990,
  CUDNN_9100 = 9100,
  CUDNN_9110 = 9110,
  CUDNN_9120 = 9120,
  CUDNN_9130 = 9130,
  CUDNN_9140 = 9140,
  CUDNN_9150 = 9150,
  CUDNN_LATEST = CUDNN_9150,
  CUTENSOR_1010 = 100010,
  CUTENSOR_1100 = 100100,
  CUTENSOR_1200 = 100200,
  CUTENSOR_1210 = 100210,
  CUTENSOR_1220 = 100220,
  CUTENSOR_1300 = 100300,
  CUTENSOR_1310 = 100310,
  CUTENSOR_1320 = 100320,
  CUTENSOR_1330 = 100330,
  CUTENSOR_1400 = 100400,
  CUTENSOR_1500 = 100500,
  CUTENSOR_1600 = 100600,
  CUTENSOR_1610 = 100610,
  CUTENSOR_1620 = 100620,
  CUTENSOR_1700 = 100700,
  CUTENSOR_2000 = 200000,
  CUTENSOR_2010 = 200010,
  CUTENSOR_2020 = 200020,
  CUTENSOR_2021 = 200021,
  CUTENSOR_2109 = 200109,
  CUTENSOR_2200 = 200200,
  CUTENSOR_2300 = 200300,
  CUTENSOR_2400 = 200400,
  CUTENSOR_LATEST = CUTENSOR_2400,
};

enum ascifyVersions {
  ASC_0 = 0, // Unknown version
  ASC_1 = 1,
  ASC_LATEST = ASC_1,
};

struct cudaAPIversions {
  cudaVersions appeared;
  cudaVersions deprecated;
  cudaVersions removed;
};

struct ascifyApiVersions {
  ascifyVersions appeared;
  ascifyVersions deprecated;
  ascifyVersions removed;
  ascifyVersions experimental = ASC_0;
};

typedef std::list<cudaVersions> cudaAPIUnsupportedVersions;

// The names of various fields in in the statistics reports.
extern const char *counterNames[NUM_CONV_TYPES];
extern const char *apiNames[NUM_API_TYPES];

struct ascCounter {
  llvm::StringRef ascName;
  ConvTypes type;
  ApiTypes apiType;
  unsigned int apiSection;
  unsigned int supportDegree;
};

/**
  * Tracks a set of named counters, as well as counters for each of the type enums defined above.
  */
class StatCounter {
private:
  // Each thing we track is either "supported" or "unsupported"...
  std::map<std::string, int> counters;
  int apiCounters[NUM_API_TYPES] = {};
  int convTypeCounters[NUM_CONV_TYPES] = {};
  std::map<std::string, std::set<unsigned int>> lineMap;

public:
  StatCounter() : counters({}), lineMap({}) {}
  void incrementCounter(const ascCounter &counter, const std::string &name, unsigned int lineNumer);
  // Add the counters from `other` onto the counters of this object.
  void add(const StatCounter &other);
  int getConvSum();
  void print(std::ostream *csv, llvm::raw_ostream *printOut, const std::string &prefix);
};

/**
  * Tracks the statistics for a single input file.
  */
class AscifyStatistics {
  friend class AscifyAction;
  StatCounter supported;
  StatCounter unsupported;
  std::string fileName;
  std::set<int> touchedLinesSet = {};
  unsigned touchedLines = 0;
  unsigned totalLines = 0;
  unsigned touchedBytes = 0;
  unsigned totalBytes = 0;
  chr::steady_clock::time_point startTime;
  chr::steady_clock::time_point completionTime;
  static cudaVersions cudaVersionUsedByClang;
  static unsigned cudaVersion;

public:
  AscifyStatistics(const std::string &name);
  void incrementCounter(const ascCounter &counter, const std::string &name, unsigned int lineNumer, bool convert = true);
  // Add the counters from `other` onto the counters of this object.
  void add(const AscifyStatistics &other);
  void lineTouched(unsigned int lineNumber);
  void bytesChanged(unsigned int bytes);
  // Set the completion timestamp to now.
  void markCompletion();

public:
  /**
    * Pretty-print the statistics stored in this object.
    *
    * @param csv Pointer to an output stream for the CSV to write. If null, no CSV is written
    * @param printOut Pointer to an output stream to print human-readable textual stats to. If null, no
    *                 such stats are produced.
    */
  void print(std::ostream *csv, llvm::raw_ostream *printOut, bool skipHeader = false);
  // The AscifyStatistics for each input file.
  static std::map<std::string, AscifyStatistics> stats;
  // The AscifyStatistics objects for the currently-being-processed input file.
  static AscifyStatistics *currentStatistics;
  /**
    * Convenient global entry point for updating the "active" AscifyStatistics. Since we operate single-threadedly
    * processing one file at a time, this allows us to simply expose the stats for the current file globally,
    * simplifying things.
    */
  static AscifyStatistics &current();
  /**
    * Set the active AscifyStatistics object to the named one, creating it if necessary, and write the completion
    * timestamp into the currently active one.
    */
  static void setActive(const std::string &name);
  // Check whether the counter is ASC_PARTIALLY_SUPPORTED or not.
  static bool isAscPartiallySupported(const ascCounter &counter);
  // Check whether the counter is ASC_UNSUPPORTED or not.
  static bool isAscUnsupported(const ascCounter &counter);
  // Check whether the counter is ROC_UNSUPPORTED/ASC_UNSUPPORTED/UNSUPPORTED or not.
  static bool isUnsupported(const ascCounter &counter);
  // Check whether the counter is CUDA_DEPRECATED or not.
  static bool isCudaDeprecated(const ascCounter &counter);
  // Get string CUDA version.
  static std::string getCudaVersion(const cudaVersions &ver);
  // Set this flag in case of ascification errors.
  bool hasErrors = false;
#if LLVM_VERSION_MAJOR > 3
  // Converts CUDA version used by clang to CUDA version ASCIFY type.
  static cudaVersions convertCudaToolkitVersion(const clang::CudaVersion &ver);
#endif
  // Get CUDA version used by clang in the ASCIFY CUDA version format.
  static cudaVersions getCudaVersionUsedByClang() { return cudaVersionUsedByClang; }
  // Get actual CUDA version.
  static unsigned getCudaVersion() { return cudaVersion; }
};
