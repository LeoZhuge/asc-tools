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
    # $<BUILD_INTERFACE:${ASCEND_CANN_PACKAGE_PATH}/${CMAKE_SYSTEM_PROCESSOR}-linux/tikcpp/tikcfw>    # 3.1 4.2.1
    # $<BUILD_INTERFACE:${ASCEND_CANN_PACKAGE_PATH}/${CMAKE_SYSTEM_PROCESSOR}-linux/tikcpp/tikcfw/interface>
    # $<BUILD_INTERFACE:${ASCEND_CANN_PACKAGE_PATH}/${CMAKE_SYSTEM_PROCESSOR}-linux/tikcpp/tikcfw/impl>
    # $<BUILD_INTERFACE:${ASCEND_CANN_PACKAGE_PATH}/${CMAKE_SYSTEM_PROCESSOR}-linux/include>
    $<BUILD_INTERFACE:${ASCEND_CANN_PACKAGE_PATH}/compiler/tikcpp/tikcfw>
    $<BUILD_INTERFACE:${ASCEND_CANN_PACKAGE_PATH}/compiler/tikcpp/tikcfw/interface>
    $<BUILD_INTERFACE:${ASCEND_CANN_PACKAGE_PATH}/compiler/tikcpp/tikcfw/impl>
    $<BUILD_INTERFACE:${ASCEND_CANN_PACKAGE_PATH}/compiler/include>

    $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/utils>
    $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/utils/impl/utils>
    $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/utils/impl>
    $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/utils/include>

    $<INSTALL_INTERFACE:include>
    $<INSTALL_INTERFACE:include/ascendc>
    $<INSTALL_INTERFACE:include/ascendc/include>
    $<INSTALL_INTERFACE:include/ascendc/include/basic_api>
    $<INSTALL_INTERFACE:include/ascendc/include/basic_api/impl>
    $<INSTALL_INTERFACE:include/ascendc/include/basic_api/interface>
  )

  # include(cmake/intf_pub_linux.cmake)
  # include(cmake/dependencies.cmake)
  # include(cmake/third_party/pvmodel.cmake)
endif()

set(PRODUCT_TYPE_LIST ascend610 ascend910 ascend310p ascend910B1 ascend310B1 ascend610Lite ascend910_9599 bs9sx2aa mc61am21aa mc62cm12aa)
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
    _GLIBCXX_USE_CXX11_ABI=0
    __CCE_KT_TEST__=1
    ASCENDC_CPU_DEBUG=1
    ASCENDC_DEBUG=1)
  target_link_libraries(tikicpulib_${product_type} INTERFACE
    $<BUILD_INTERFACE:tikcfw_headers>
    -Wl,--no-as-needed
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
    $<INSTALL_INTERFACE:-ltikcpp_debug>
    tikicpulib_stubreg tikicpulib_cceprint tikicpulib_npuchk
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
    include/kernel_fp4_e2m1.h
    include/kernel_fp4_e1m2.h
    include/kernel_hif8.h
    include/kernel_print_lock.h
    include/kern_fwk.h
    include/tikicpulib.h
    include/kernel_raise_signal.h
    DESTINATION tools/tikicpulib/lib/include OPTIONAL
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
    DESTINATION tools/tikicpulib/lib/cmake OPTIONAL
  )
  install(FILES
    ${CMAKE_CURRENT_BINARY_DIR}/tikicpulib-config.cmake
    DESTINATION tools/tikicpulib/lib/cmake OPTIONAL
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


######################## libcpudbg_xxx.a ########################
# gen_cce_stub(tar_cce ${CPULIB_GEN_DIR}/stub_fun.h
#   ${CPULIB_GEN_DIR}/cce_stub.cc)
# add_dependencies(tar_cce tar_stub)

# set(CFG_FILES ${CPULIB_SRC_DIR}/model/scripts/cfg_ascend910b.json
#   ${CPULIB_SRC_DIR}/model/scripts/cfg_ascend910_95.json
#   ${CPULIB_SRC_DIR}/model/scripts/cfg_mc62cm12aa.json
#   ${CPULIB_SRC_DIR}/model/scripts/cfg_ascend610.json
#   ${CPULIB_SRC_DIR}/model/scripts/cfg_ascend910.json
#   ${CPULIB_SRC_DIR}/model/scripts/cfg_ascend310b1.json
#   ${CPULIB_SRC_DIR}/model/scripts/cfg_ascend610lite.json)
# gen_merge_cfg(tar_merge_config "${CFG_FILES}" ${CMAKE_CURRENT_BINARY_DIR}/all_cfg.json)
# gen_npuchk_stub(tar_npuchk_stub ${CMAKE_CURRENT_BINARY_DIR}/all_cfg.json
#   ${CPULIB_GEN_DIR}/npuchk_stub.cc)
# add_dependencies(tar_npuchk_stub tar_merge_config)

# set(CCE_PATH ${CMAKE_CURRENT_SOURCE_DIR}/model/ccelib)
# set(CPU_PATH ${CMAKE_CURRENT_SOURCE_DIR}/model/cpulib)
# set(NPU_PATH ${CMAKE_CURRENT_SOURCE_DIR}/model/npuchklib)

# file(GLOB CCE_LIB_SRC
#     ${CPULIB_GEN_DIR}/cce_stub.cc
#     ${CCE_PATH}/cceprint.cpp
# )

# file(GLOB CPU_LIB_SRC
#     ${CPU_PATH}/kernel_fp16.cpp
#     ${CPU_PATH}/kernel_bf16.cpp
#     ${CPU_PATH}/kernel_fp8_e5m2.cpp
#     ${CPU_PATH}/kernel_fp8_e4m3.cpp
#     ${CPU_PATH}/kernel_fp4_e2m1.cpp
#     ${CPU_PATH}/kernel_fp4_e1m2.cpp
#     ${CPU_PATH}/kernel_hif8.cpp
#     ${CPU_PATH}/kernel_utils.cpp
#     ${CPU_PATH}/kernel_tpipe.cpp
#     ${CPU_PATH}/kernel_process_lock.cpp
#     ${CPU_PATH}/kernel_operator_data_copy_debug.cpp
#     ${CPU_PATH}/kernel_operator_set_atomic_add_debug.cpp
#     ${CPU_PATH}/kernel_operator_set_aipp_debug.cpp
#     ${CPU_PATH}/kernel_operator_atomic_add_debug.cpp
#     ${CPU_PATH}/model/pv_factory_base.cpp
# )

# file(GLOB CPU_LIB_MEM_BASE_SRC
#     ${CPU_PATH}/mem_base/kernel_operator_fixpipe_debug.cpp
#     ${CPU_PATH}/mem_base/kernel_operator_mm_debug.cpp
#     ${CPU_PATH}/mem_base/kernel_operator_vec_binary_debug.cpp
#     ${CPU_PATH}/mem_base/kernel_operator_vec_binary_scalar_debug.cpp
#     ${CPU_PATH}/mem_base/kernel_operator_vec_cmpsel_debug.cpp
#     ${CPU_PATH}/mem_base/kernel_operator_vec_duplicate_debug.cpp
#     ${CPU_PATH}/mem_base/kernel_operator_vec_reduce_debug.cpp
#     ${CPU_PATH}/mem_base/kernel_operator_vec_gather_mask_debug.cpp
#     ${CPU_PATH}/mem_base/kernel_operator_vec_ternary_scalar_debug.cpp
#     ${CPU_PATH}/mem_base/kernel_operator_vec_transpose_debug.cpp
#     ${CPU_PATH}/mem_base/kernel_operator_vec_unary_debug.cpp
#     ${CPU_PATH}/mem_base/kernel_operator_vec_vconv_debug.cpp
#     ${CPU_PATH}/mem_base/kernel_operator_vec_gather_debug.cpp
#     ${CPU_PATH}/mem_base/kernel_operator_vec_mulconv_debug.cpp
#     ${CPU_PATH}/mem_base/kernel_operator_vec_brcb_debug.cpp
#     ${CPU_PATH}/mem_base/kernel_operator_proposal_debug.cpp
#     ${CPU_PATH}/mem_base/kernel_operator_vec_createvectorindex_debug.cpp
#     ${CPU_PATH}/mem_base/kernel_operator_vec_vpadding_debug.cpp
#     ${CPU_PATH}/mem_base/kernel_operator_vec_scatter_debug.cpp
# )

# file(GLOB CPU_LIB_REG_BASE_SRC
#     ${CPU_PATH}/mem_base/kernel_operator_vec_transpose_debug.cpp
#     ${CPU_PATH}/mem_base/kernel_operator_proposal_debug.cpp
#     ${CPU_PATH}/reg_base/kernel_operator_fixpipe_debug.cpp
#     ${CPU_PATH}/reg_base/kernel_operator_mm_debug.cpp
#     ${CPU_PATH}/reg_base/kernel_operator_reg_base_vec_binary_debug.cpp
#     ${CPU_PATH}/reg_base/kernel_operator_reg_base_vec_mask_debug.cpp
#     ${CPU_PATH}/reg_base/kernel_operator_reg_base_vec_cast_debug.cpp
#     ${CPU_PATH}/reg_base/kernel_operator_reg_base_vec_load_store.cpp
#     ${CPU_PATH}/reg_base/kernel_operator_reg_base_vec_reduce_debug.cpp
#     ${CPU_PATH}/reg_base/kernel_operator_reg_base_vec_unary_debug.cpp
#     ${CPU_PATH}/reg_base/kernel_operator_reg_base_vec_move_debug.cpp
#     ${CPU_PATH}/reg_base/kernel_operator_reg_base_vec_duplicate_debug.cpp
#     ${CPU_PATH}/reg_base/kernel_operator_reg_base_histograms_debug.cpp
#     ${CPU_PATH}/reg_base/kernel_operator_reg_base_vec_binary_scalar_debug.cpp
#     ${CPU_PATH}/reg_base/kernel_operator_reg_base_vec_cmpsel_debug.cpp
#     ${CPU_PATH}/reg_base/kernel_operator_reg_base_vec_gather_mask_debug.cpp
#     ${CPU_PATH}/reg_base/kernel_operator_reg_base_vec_ternary_scalar_debug.cpp
# )

# file(GLOB NPU_LIB_SRC
#     ${NPU_PATH}/npuchk.cpp
#     ${NPU_PATH}/engine.cpp
#     ${NPU_PATH}/executor.cpp
#     ${NPU_PATH}/mem_check_manager.cpp
#     ${NPU_PATH}/block_mem_check.cpp
#     ${NPU_PATH}/npucheck_common.cpp
#     ${CPULIB_GEN_DIR}/npuchk_stub.cc
# )

# foreach(product_type ${PRODUCT_TYPE_LIST})
#     add_library(cpudbg_${product_type} STATIC
#         ${CCEPRINT_SRC}
#         ${CPULIB_SRC}
#         ${NPU_LIB_SRC}
#         $<$<STREQUAL:${product_type},ascend910>:${CPU_PATH}/model/tik_pv_factory.cpp;${CPU_LIB_MEM_BASE_SRC}>
#         $<$<STREQUAL:${product_type},ascend610>:${CPU_PATH}/model/tik_pv_factory.cpp;${CPU_LIB_MEM_BASE_SRC}>
#         $<$<STREQUAL:${product_type},ascend310p>:${CPU_PATH}/model/tik_pv_factory.cpp;${CPU_LIB_MEM_BASE_SRC}>
#         $<$<STREQUAL:${product_type},ascend910B1>:${CPU_PATH}/model/k3_pv_factory.cpp;${CPU_LIB_MEM_BASE_SRC}>
#         $<$<STREQUAL:${product_type},ascend310B1>:${CPU_PATH}/model/ascend310B1_pv_factory.cpp;${CPU_LIB_REG_BASE_SRC}>
#         $<$<STREQUAL:${product_type},ascend610Lite>:${CPU_PATH}/model/ascend610Lite_pv_factory.cpp;${CPU_LIB_REG_BASE_SRC}>
#         $<$<STREQUAL:${product_type},bs9sx2aa>:${CPU_PATH}/model/ascend610Lite_pv_factory.cpp;${CPU_LIB_REG_BASE_SRC}>
#         $<$<STREQUAL:${product_type},mc61am21aa>:${CPU_PATH}/model/ascend610Lite_pv_factory.cpp;${CPU_LIB_REG_BASE_SRC}>
#         $<$<STREQUAL:${product_type},ascend910_9599>:${CPU_PATH}/model/ascend910_9599_pv_factory.cpp;${CPU_PATH}/kernel_simt_cpu.cpp;${CPU_LIB_REG_BASE_SRC}>
#         $<$<STREQUAL:${product_type},mc62cm12aa>:${CPU_PATH}/model/mc62cm12aa_pv_factory.cpp;${CPU_PATH}/kernel_simt_cpu.cpp;${CPU_LIB_REG_BASE_SRC}>
#     )
    
#     target_compile_definitions(cpudbg_${product_type} PRIVATE
#       $<$<STREQUAL:${product_type},ascend910>:__CCE_AICORE__=100;__DAV_C100__;__NPU_ARCH__=1001>
#       $<$<STREQUAL:${product_type},ascend610>:__CCE_AICORE__=200;__DAV_M200__;__NPU_ARCH__=2002>
#       $<$<STREQUAL:${product_type},ascend310p>:__CCE_AICORE__=200;__DAV_M200__;__NPU_ARCH__=2002>
#       $<$<STREQUAL:${product_type},ascend910B1>:__CCE_AICORE__=220;__DAV_C220__;__NPU_ARCH__=2201>
#       $<$<STREQUAL:${product_type},ascend310B1>:__CCE_AICORE__=300;__DAV_M300__;__NPU_ARCH__=3002>
#       $<$<STREQUAL:${product_type},ascend610Lite>:__CCE_AICORE__=310;__DAV_M310__;__NPU_ARCH__=3102>
#       $<$<STREQUAL:${product_type},bs9sx2aa>:__CCE_AICORE__=310;__DAV_M310__;__NPU_ARCH__=3102>
#       $<$<STREQUAL:${product_type},mc61am21aa>:__CCE_AICORE__=310;__DAV_M310__;__NPU_ARCH__=3102>
#       $<$<STREQUAL:${product_type},ascend910_9599>:__CCE_AICORE__=310;__DAV_C310__;__NPU_ARCH__=3101>
#       $<$<STREQUAL:${product_type},mc62cm12aa>:__NPU_ARCH__=5102>
#       _GLIBCXX_USE_CXX11_ABI=0
#       __CCE_KT_TEST__=1
#       ASCENDC_CPU_DEBUG=1
#       ASCENDC_DEBUG=1
#     )

#     add_dependencies(cpudbg_${product_type} tar_stub tar_cce tar_npuchk_stub)

#     target_include_directories(cpudbg_${product_type} PRIVATE
#         ${CPULIB_GEN_DIR}
#         ${CPULIB_SRC_DIR}
#         ${CPULIB_SRC_DIR}/include
#         ${CPU_PATH}
#         ${CPU_PATH}/model
#         $<$<STREQUAL:${product_type},ascend910>:${PVMODEL_INSTALL_PATH}/include/model_v100/pv_model/inc>
#         $<$<STREQUAL:${product_type},ascend610>:${PVMODEL_INSTALL_PATH}/include/model_v200/pv_model/inc>
#         $<$<STREQUAL:${product_type},ascend310p>:${PVMODEL_INSTALL_PATH}/include/model_v200/pv_model/inc>
#         $<$<STREQUAL:${product_type},ascend910B1>:${PVMODEL_INSTALL_PATH}/include/model_v220/model_wrapper/k3/>
#         $<$<STREQUAL:${product_type},ascend310B1>:${PVMODEL_INSTALL_PATH}/include/model_onetrack/model_wrapper/k3/>
#         $<$<STREQUAL:${product_type},ascend910_9599>:${PVMODEL_INSTALL_PATH}/include/model_v310/model_wrapper/k3/>
#         $<$<STREQUAL:${product_type},mc62cm12aa>:${PVMODEL_INSTALL_PATH}/include/model_mc62cm12aa/model_wrapper/k3/>
#         $<$<STREQUAL:${product_type},mc62cm12aa>:${PVMODEL_INSTALL_PATH}/include/model_mc62cm12aa/common/log/>
#         $<$<STREQUAL:${product_type},mc62cm12aa>:${PVMODEL_INSTALL_PATH}/include/model_mc62cm12aa/common_inc/>
#         $<$<STREQUAL:${product_type},ascend610Lite>:${PVMODEL_INSTALL_PATH}/include/model_ascend_610lite/model_wrapper/k3/>
#         $<$<STREQUAL:${product_type},bs9sx2aa>:${PVMODEL_INSTALL_PATH}/include/model_ascend_610lite/model_wrapper/k3/>
#         $<$<STREQUAL:${product_type},mc61am21aa>:${PVMODEL_INSTALL_PATH}/include/model_ascend_610lite/model_wrapper/k3/>
#         ${ASCEND_CANN_PACKAGE_PATH}/include/base
#         ${ASCEND_CANN_PACKAGE_PATH}/include/experiment
#         ${ASCEND_CANN_PACKAGE_PATH}/include/experiment/metadef
#         ${ASCEND_CANN_PACKAGE_PATH}/compiler/include
#         ${ASCEND_CANN_PACKAGE_PATH}/compiler/ascendc/include/highlevel_api
#     )

#     target_link_libraries(cpudbg_${product_type} PRIVATE
#         # tikicpulib_stubreg
#         $<BUILD_INTERFACE:intf_pub>
#         $<BUILD_INTERFACE:intf_pub_cxx17>
#         $<BUILD_INTERFACE:tikcfw_headers>
#         $<BUILD_INTERFACE:mmpa_headers>
#         -Wl,--no-as-needed
#         mmpa
#         c_sec
#         alog
#         pthread
#         $<$<STREQUAL:${product_type},ascend910>:pvmodel_${product_type}>
#         $<$<STREQUAL:${product_type},ascend310p>:pvmodel_${product_type}>
#         $<$<STREQUAL:${product_type},ascend610>:pvmodel_${product_type}>
#         $<$<STREQUAL:${product_type},ascend910B1>:pem_davinci_${product_type}>
#         $<$<STREQUAL:${product_type},ascend310B1>:pem_davinci_ascend310B>
#         $<$<STREQUAL:${product_type},ascend910_9599>:pem_davinci_ascend910_9599>
#         $<$<STREQUAL:${product_type},mc62cm12aa>:pem_davinci_mc62cm12aa>
#         $<$<STREQUAL:${product_type},ascend610Lite>:pem_davinci_ascend610Lite>
#         $<$<STREQUAL:${product_type},bs9sx2aa>:pem_davinci_ascend610Lite>
#         $<$<STREQUAL:${product_type},mc61am21aa>:pem_davinci_ascend610Lite>
#         $<$<NOT:$<STREQUAL:${TARGET_SYSTEM_NAME},Windows>>:error_manager>
#         -Wl,--as-needed
#     )

#     target_compile_options(cpudbg_${product_type} PRIVATE
#         -Wextra
#         -Wfloat-equal
#         -fPIC
#         -fstack-protector-all
#         -O2
#         -fno-common
#         -Wno-reorder
#         -fstack-protector-strong
#         -D_FORTIFY_SOURCE=2
#     )

#     target_compile_definitions(cpudbg_${product_type} PRIVATE
#         $<$<STREQUAL:${product_type},ascend910B1>:NO_COSIM>
#         $<$<STREQUAL:${product_type},ascend310B1>:NO_COSIM>
#         $<$<STREQUAL:${product_type},ascend910_9599>:NO_COSIM>
#         $<$<STREQUAL:${product_type},mc62cm12aa>:NO_COSIM>
#         $<$<STREQUAL:${product_type},ascend610Lite>:NO_COSIM>
#         $<$<STREQUAL:${product_type},bs9sx2aa>:NO_COSIM>
#         $<$<STREQUAL:${product_type},mc61am21aa>:NO_COSIM>
#     )

#     set_target_properties(cpudbg_${product_type} PROPERTIES
#         OUTPUT_NAME cpudbg_${product_type}
#         ARCHIVE_OUTPUT_DIRECTORY ${CMAKE_CURRENT_BINARY_DIR}/${product_type}
#     )
# endforeach()
