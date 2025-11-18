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
project(ascendc_npuchk)

set(CFG_FILES ${CPULIB_SRC_DIR}/model/scripts/cfg_ascend910b.json
  ${CPULIB_SRC_DIR}/model/scripts/cfg_ascend910_95.json
  ${CPULIB_SRC_DIR}/model/scripts/cfg_mc62cm12aa.json
  ${CPULIB_SRC_DIR}/model/scripts/cfg_ascend610.json
  ${CPULIB_SRC_DIR}/model/scripts/cfg_ascend910.json
  ${CPULIB_SRC_DIR}/model/scripts/cfg_ascend310b1.json
  ${CPULIB_SRC_DIR}/model/scripts/cfg_ascend610lite.json)
gen_merge_cfg(tar_merge_config "${CFG_FILES}" ${CMAKE_CURRENT_BINARY_DIR}/all_cfg.json)
gen_npuchk_stub(tar_npuchk_stub ${CMAKE_CURRENT_BINARY_DIR}/all_cfg.json
  ${CPULIB_GEN_DIR}/npuchk_stub.cc)
add_dependencies(tar_npuchk_stub tar_merge_config)

add_library(tikicpulib_npuchk SHARED
  npuchk.cpp
  engine.cpp
  executor.cpp
  mem_check_manager.cpp
  block_mem_check.cpp
  npucheck_common.cpp
  ${CPULIB_GEN_DIR}/npuchk_stub.cc)

add_dependencies(tikicpulib_npuchk tar_npuchk_stub)

target_compile_options(tikicpulib_npuchk PRIVATE 
  -DCMAKE_C_COMPILER_LAUNCHER=${CCACHE_PROGRAM}
  -DCMAKE_CXX_COMPILER_LAUNCHER=${CCACHE_PROGRAM}
)

if(BUILD_OPEN_PROJECT)
  target_include_directories(tikicpulib_npuchk PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}
    ${CPULIB_SRC_DIR}/include
    ${CPULIB_SRC_DIR}/model/cpulib
    ${CPULIB_GEN_DIR}
  )
else()
  target_include_directories(tikicpulib_npuchk PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}
    ${CPULIB_SRC_DIR}/include
    ${CPULIB_SRC_DIR}/model/cpulib
    ${CPULIB_GEN_DIR}
    ${TOP_DIR}/abl/libc_sec/include)
endif()


target_link_libraries(tikicpulib_npuchk PRIVATE
  tikicpulib_stubreg
  c_sec
  $<BUILD_INTERFACE:intf_pub>)

target_compile_options(tikicpulib_npuchk PRIVATE
  -fno-common
  -Wextra
  -DCMAKE_C_COMPILER_LAUNCHER=${CCACHE_PROGRAM}
  -DCMAKE_CXX_COMPILER_LAUNCHER=${CCACHE_PROGRAM}
)

if(BUILD_OPEN_PROJECT)
  install(TARGETS tikicpulib_npuchk EXPORT targets-tikicpulib
    LIBRARY DESTINATION tools/tikicpulib/lib OPTIONAL)
else()
  install(TARGETS tikicpulib_npuchk EXPORT targets-tikicpulib
    LIBRARY DESTINATION lib OPTIONAL)
endif()