# ----------------------------------------------------------------------------------------------------------
# Copyright (c) 2025 Huawei Technologies Co., Ltd.
# This program is free software, you can redistribute it and/or modify it under the terms and conditions of
# CANN Open Software License Agreement Version 2.0 (the "License").
# Please refer to the License for details. You may not use this file except in compliance with the License.
# THIS SOFTWARE IS PROVIDED ON AN "AS IS" BASIS, WITHOUT WARRANTIES OF ANY KIND, EITHER EXPRESS OR IMPLIED,
# INCLUDING BUT NOT LIMITED TO NON-INFRINGEMENT, MERCHANTABILITY, OR FITNESS FOR A PARTICULAR PURPOSE.
# See LICENSE in the root of the software repository for the full text of the License.
# ----------------------------------------------------------------------------------------------------------
cmake_minimum_required(VERSION 3.16.0)
project(ascendc_cceprint)

gen_cce_stub(tar_cce ${CPULIB_GEN_DIR}/stub_fun.h
  ${CPULIB_GEN_DIR}/cce_stub.cc)
add_dependencies(tar_cce tar_stub)

add_library(tikicpulib_cceprint SHARED ${CPULIB_GEN_DIR}/cce_stub.cc
  cceprint.cpp)
add_dependencies(tikicpulib_cceprint tar_cce)
target_include_directories(tikicpulib_cceprint PRIVATE ${CPULIB_SRC_DIR}/include
  ${CPULIB_SRC_DIR}/model/cpulib
  ${CPULIB_GEN_DIR})
target_link_libraries(tikicpulib_cceprint PRIVATE tikicpulib_stubreg
  $<BUILD_INTERFACE:intf_pub>)

target_compile_options(tikicpulib_cceprint PRIVATE 
  -DCMAKE_C_COMPILER_LAUNCHER=${CCACHE_PROGRAM}
  -DCMAKE_CXX_COMPILER_LAUNCHER=${CCACHE_PROGRAM}
)

if(BUILD_OPEN_PROJECT)
  install(TARGETS tikicpulib_cceprint EXPORT targets-tikicpulib
    LIBRARY DESTINATION tools/tikicpulib/lib OPTIONAL)
else()
  install(TARGETS tikicpulib_cceprint EXPORT targets-tikicpulib
    LIBRARY DESTINATION lib OPTIONAL)
endif()