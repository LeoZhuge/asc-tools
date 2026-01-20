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
project(ascendc_cpulib)

if(BUILD_OPEN_PROJECT)
  set(ASCENDC_FRAMEWORK_DIR ${CMAKE_CURRENT_SOURCE_DIR})

  add_library(tikcfw_headers INTERFACE)
  target_include_directories(tikcfw_headers INTERFACE
    $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/utils>
    $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/utils/include>
    $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/utils/include/utils>
    $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/utils/include/basic_api>

    $<INSTALL_INTERFACE:include>
    $<INSTALL_INTERFACE:include/ascendc>
    $<INSTALL_INTERFACE:include/ascendc/include>
    $<INSTALL_INTERFACE:include/ascendc/include/basic_api>
    $<INSTALL_INTERFACE:include/ascendc/include/basic_api/impl>
    $<INSTALL_INTERFACE:include/ascendc/include/basic_api/interface>
  )

endif()

set(PRODUCT_TYPE_LIST ascend910 ascend310p ascend910B1 ascend310B1)
if (NOT ENABLE_TAR)
  list(APPEND PRODUCT_TYPE_LIST ascend610 ascend610Lite ascend910_9599 bs9sx2aa mc61am21aa mc62cm12aa)
endif()

if (CMAKE_SYSTEM_PROCESSOR MATCHES "x86_64" AND KIRIN_BUILD_CPU_DEBUG)
  message(STATUS "build kirin cpudebug with dependency packs")
  list(APPEND PRODUCT_TYPE_LIST kirinx90 kirin9030)
endif()

set(CPULIB_SRC_DIR ${CMAKE_CURRENT_SOURCE_DIR})
set(CPULIB_GEN_DIR ${CMAKE_CURRENT_BINARY_DIR}/generated)
file(MAKE_DIRECTORY ${CPULIB_GEN_DIR})

include(cmake/fun.cmake)

gen_stubs(tar_stub ${CMAKE_CURRENT_SOURCE_DIR}/model/scripts/cce_intri.json
  ${CPULIB_GEN_DIR}/stub_fun.h)

add_subdirectory(src/regfwk)
add_subdirectory(model/ccelib)
add_subdirectory(model/npuchklib)
add_subdirectory(model/cpulib)
if (NOT ENABLE_TAR)
  add_subdirectory(src/acl_stub)
endif()

foreach(product_type ${PRODUCT_TYPE_LIST})
  add_library(tikicpulib_${product_type} INTERFACE)
  target_compile_definitions(tikicpulib_${product_type} INTERFACE
    $<$<STREQUAL:${product_type},ascend910>:__CCE_AICORE__=100;__DAV_C100__;__NPU_ARCH__=1001>
    $<$<STREQUAL:${product_type},ascend610>:__CCE_AICORE__=200;__DAV_M200__;__NPU_ARCH__=2002>
    $<$<STREQUAL:${product_type},ascend310p>:__CCE_AICORE__=200;__DAV_M200__;__NPU_ARCH__=2002>
    $<$<STREQUAL:${product_type},ascend910B1>:__CCE_AICORE__=220;__DAV_C220__;__NPU_ARCH__=2201>
    $<$<STREQUAL:${product_type},ascend310B1>:__CCE_AICORE__=300;__DAV_M300__;__NPU_ARCH__=3002>
    $<$<STREQUAL:${product_type},ascend610Lite>:__CCE_AICORE__=310;__DAV_M310__;__NPU_ARCH__=3102>
    $<$<STREQUAL:${product_type},bs9sx2aa>:__CCE_AICORE__=310;__DAV_M310__;__NPU_ARCH__=3102>
    $<$<STREQUAL:${product_type},mc61am21aa>:__CCE_AICORE__=310;__DAV_M310__;__NPU_ARCH__=3102>
    $<$<STREQUAL:${product_type},ascend910_9599>:__CCE_AICORE__=310;__DAV_C310__;__NPU_ARCH__=3101>
    $<$<STREQUAL:${product_type},mc62cm12aa>:__NPU_ARCH__=5102>
    $<$<STREQUAL:${product_type},kirinx90>:__CCE_AICORE__=300;__DAV_L300__;__NPU_ARCH__=3003>
    $<$<STREQUAL:${product_type},kirin9030>:__CCE_AICORE__=311;__DAV_L311__;__NPU_ARCH__=3113>
    _GLIBCXX_USE_CXX11_ABI=0
    __CCE_KT_TEST__=1
    ASCENDC_CPU_DEBUG=1
    ASCENDC_DEBUG=1)
  target_link_libraries(tikicpulib_${product_type} INTERFACE
    $<BUILD_INTERFACE:tikcfw_headers>
    -Wl,-Bdynamic,--no-as-needed
    c_sec
    $<BUILD_INTERFACE:tikcpp_debug_${product_type}>
    $<INSTALL_INTERFACE:$<$<STREQUAL:${product_type},ascend910>:-l_pvmodel>>
    $<INSTALL_INTERFACE:$<$<STREQUAL:${product_type},ascend610>:-l_pvmodel>>
    $<INSTALL_INTERFACE:$<$<STREQUAL:${product_type},ascend310p>:-l_pvmodel>>
    $<INSTALL_INTERFACE:$<$<STREQUAL:${product_type},ascend910B1>:-lpem_davinci>>
    $<INSTALL_INTERFACE:$<$<STREQUAL:${product_type},ascend310B1>:-lpem_davinci>>
    $<INSTALL_INTERFACE:$<$<STREQUAL:${product_type},ascend910_9599>:-lpem_davinci>>
    $<INSTALL_INTERFACE:$<$<STREQUAL:${product_type},ascend910_9599>:pthread>>
    $<INSTALL_INTERFACE:$<$<STREQUAL:${product_type},ascend610Lite>:-lpem_davinci>>
    $<INSTALL_INTERFACE:$<$<STREQUAL:${product_type},bs9sx2aa>:-lpem_davinci>>
    $<INSTALL_INTERFACE:$<$<STREQUAL:${product_type},mc61am21aa>:-lpem_davinci>>
    $<INSTALL_INTERFACE:$<$<STREQUAL:${product_type},mc62cm12aa>:-lpem_davinci>>
    $<INSTALL_INTERFACE:$<$<STREQUAL:${product_type},mc62cm12aa>:pthread>>
    $<INSTALL_INTERFACE:$<$<STREQUAL:${product_type},kirinx90>:-lpem_davinci>>
    $<INSTALL_INTERFACE:$<$<STREQUAL:${product_type},kirinx90>:pthread>>
    $<INSTALL_INTERFACE:$<$<STREQUAL:${product_type},kirin9030>:-lpem_davinci>>
    $<INSTALL_INTERFACE:$<$<STREQUAL:${product_type},kirin9030>:pthread>>
    $<INSTALL_INTERFACE:-lcpudebug>
    cpudebug_stubreg cpudebug_cceprint cpudebug_npuchk
    -Wl,--as-needed)
  product_dir(${product_type} Product_cap)
  target_link_directories(tikicpulib_${product_type} INTERFACE
    $<INSTALL_INTERFACE:lib>
    $<INSTALL_INTERFACE:lib/${Product_cap}>
    $<INSTALL_INTERFACE:../simulator/${Product_cap}/lib>
    $<INSTALL_INTERFACE:../../lib64>)
  target_include_directories(tikicpulib_${product_type} INTERFACE
    $<BUILD_INTERFACE:${CPULIB_GEN_DIR}>
    $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
    $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/model/cpulib>
    $<INSTALL_INTERFACE:lib/include>
    $<INSTALL_INTERFACE:../../include>
    $<INSTALL_INTERFACE:../../compiler/tikcpp/tikcfw>
    $<INSTALL_INTERFACE:../../compiler/tikcpp/tikcfw/impl>
    $<INSTALL_INTERFACE:../../compiler/tikcpp/tikcfw/interface>
    $<INSTALL_INTERFACE:../../compiler/ascendc/include/highlevel_api/lib/>
    $<INSTALL_INTERFACE:../../compiler/ascendc/include/highlevel_api/impl/>
    $<INSTALL_INTERFACE:../../compiler/ascendc/include/highlevel_api/lib/matmul>
    $<INSTALL_INTERFACE:../../include/base>)
  target_compile_options(tikicpulib_${product_type} INTERFACE
    $<INSTALL_INTERFACE:-std=c++17>
  )
  add_library(tikicpulib::${product_type} ALIAS tikicpulib_${product_type})
  install(TARGETS tikicpulib_${product_type} EXPORT targets-tikicpulib
    LIBRARY DESTINATION lib OPTIONAL)
endforeach()

if (ENABLE_TAR)
  gen_ut_stubs(tar_ut_stub ${CMAKE_CURRENT_SOURCE_DIR}/model/scripts/cce_intri.json
    ${CPULIB_GEN_DIR}/stub_fun_ut.h)
  add_dependencies(tar_stub tar_ut_stub)

  install(FILES
    ${CPULIB_GEN_DIR}/stub_fun.h
    ${CPULIB_GEN_DIR}/stub_fun_ut.h
    DESTINATION lib/include OPTIONAL
  )
  install(FILES
    ${CMAKE_CURRENT_SOURCE_DIR}/model/scripts/compile_options_config.json
    DESTINATION lib/scripts OPTIONAL
  )
  install(EXPORT targets-tikicpulib
    DESTINATION lib/cmake OPTIONAL
  )
else()
  if(BUILD_OPEN_PROJECT)
    install(FILES
      ${CPULIB_GEN_DIR}/stub_fun.h
      include/intri_fun.h
      include/intri_fmt.h
      include/stub_def.h
      include/stub_reg.h
      include/kernel_fp16.h
      include/kernel_vectorized.h
      include/kernel_bf16.h
      include/kernel_fp8_e4m3.h
      include/kernel_fp8_e5m2.h
      include/kernel_fp8_e8m0.h
      include/kernel_fp4_e2m1.h
      include/kernel_fp4_e1m2.h
      include/kernel_hif8.h
      include/kernel_print_lock.h
      include/kern_fwk.h
      include/tikicpulib.h
      include/kernel_raise_signal.h
      DESTINATION lib/include OPTIONAL
    )
  else()
    install(FILES
      ${CPULIB_GEN_DIR}/stub_fun.h
      include/intri_fun.h
      include/intri_fmt.h
      include/stub_def.h
      include/stub_reg.h
      include/kernel_fp16.h
      include/kernel_vectorized.h
      include/kernel_bf16.h
      include/kernel_fp8_e4m3.h
      include/kernel_fp8_e5m2.h
      include/kernel_fp8_e8m0.h
      include/kernel_fp4_e2m1.h
      include/kernel_fp4_e1m2.h
      include/kernel_hif8.h
      include/kernel_print_lock.h
      include/kern_fwk.h
      include/tikicpulib.h
      include/kernel_raise_signal.h
      DESTINATION ${INSTALL_LIBRARY_DIR}/include OPTIONAL
    )
  endif()

  include(CMakePackageConfigHelpers)
  configure_package_config_file(cmake/tikicpulib-config.cmake.in
    ${CMAKE_CURRENT_BINARY_DIR}/tikicpulib-config.cmake
    INSTALL_DESTINATION ${INSTALL_LIBRARY_DIR}/cmake
  )
  
  if(BUILD_OPEN_PROJECT)
    install(EXPORT targets-tikicpulib
      DESTINATION lib/cmake OPTIONAL
    )
    install(FILES
      ${CMAKE_CURRENT_BINARY_DIR}/tikicpulib-config.cmake
      DESTINATION lib/cmake OPTIONAL
    )
  else()
    install(EXPORT targets-tikicpulib
      DESTINATION ${INSTALL_LIBRARY_DIR}/cmake OPTIONAL
    )
  
    install(FILES
      ${CMAKE_CURRENT_BINARY_DIR}/tikicpulib-config.cmake
      DESTINATION ${INSTALL_LIBRARY_DIR}/cmake OPTIONAL
    )
  endif()
endif()