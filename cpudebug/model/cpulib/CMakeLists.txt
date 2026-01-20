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
project(tikcpp)

set(CMAKE_CXX_STANDARD 17)
# current file and its sub-files need to use the intf_pub_cxx17 interface of the project.

file(GLOB COMMOM_LIB_SRC
    kernel_fp16.cpp
    kernel_bf16.cpp
    kernel_fp8_e5m2.cpp
    kernel_fp8_e4m3.cpp
    kernel_fp8_e8m0.cpp
    kernel_fp4_e2m1.cpp
    kernel_fp4_e1m2.cpp
    kernel_hif8.cpp
    kernel_utils.cpp
    kernel_tpipe.cpp
    kernel_process_lock.cpp
    kernel_operator_data_copy_debug.cpp
    kernel_operator_set_atomic_add_debug.cpp
    kernel_operator_set_aipp_debug.cpp
    kernel_operator_atomic_add_debug.cpp
)

file(GLOB MEM_BASE_LIB_SRC
    ${CMAKE_CURRENT_SOURCE_DIR}/mem_base/kernel_operator_fixpipe_debug.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/mem_base/kernel_operator_mm_debug.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/mem_base/kernel_operator_vec_binary_debug.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/mem_base/kernel_operator_vec_binary_scalar_debug.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/mem_base/kernel_operator_vec_cmpsel_debug.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/mem_base/kernel_operator_vec_duplicate_debug.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/mem_base/kernel_operator_vec_reduce_debug.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/mem_base/kernel_operator_vec_gather_mask_debug.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/mem_base/kernel_operator_vec_ternary_scalar_debug.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/mem_base/kernel_operator_vec_transpose_debug.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/mem_base/kernel_operator_vec_unary_debug.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/mem_base/kernel_operator_vec_vconv_debug.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/mem_base/kernel_operator_vec_gather_debug.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/mem_base/kernel_operator_vec_mulconv_debug.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/mem_base/kernel_operator_vec_brcb_debug.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/mem_base/kernel_operator_proposal_debug.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/mem_base/kernel_operator_vec_createvectorindex_debug.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/mem_base/kernel_operator_vec_vpadding_debug.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/mem_base/kernel_operator_vec_scatter_debug.cpp
)

file(GLOB REG_BASE_LIB_SRC
    ${CMAKE_CURRENT_SOURCE_DIR}/mem_base/kernel_operator_vec_transpose_debug.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/mem_base/kernel_operator_proposal_debug.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/reg_base/kernel_operator_fixpipe_debug.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/reg_base/kernel_operator_mm_debug.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/reg_base/kernel_operator_reg_base_vec_binary_debug.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/reg_base/kernel_operator_reg_base_vec_mask_debug.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/reg_base/kernel_operator_reg_base_vec_cast_debug.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/reg_base/kernel_operator_reg_base_vec_load_store.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/reg_base/kernel_operator_reg_base_vec_reduce_debug.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/reg_base/kernel_operator_reg_base_vec_unary_debug.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/reg_base/kernel_operator_reg_base_vec_move_debug.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/reg_base/kernel_operator_reg_base_vec_duplicate_debug.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/reg_base/kernel_operator_reg_base_histograms_debug.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/reg_base/kernel_operator_reg_base_vec_binary_scalar_debug.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/reg_base/kernel_operator_reg_base_vec_cmpsel_debug.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/reg_base/kernel_operator_reg_base_vec_gather_mask_debug.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/reg_base/kernel_operator_reg_base_vec_ternary_scalar_debug.cpp
)

file(GLOB SIMT_API_LIB_SRC
    ${CMAKE_CURRENT_SOURCE_DIR}/simt_api/device_atomic_functions_debug.cpp
)

file(GLOB ASCENDC_CHECK_SRC
    ${CMAKE_CURRENT_SOURCE_DIR}/../../src/api_check/kernel_base_check.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/../../src/api_check/kernel_vec_binary_check.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/../../src/api_check/kernel_vec_binary_scalar_check.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/../../src/api_check/kernel_vec_dup_check.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/../../src/api_check/kernel_mmad_check.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/../../src/api_check/kernel_vec_broadcast_check.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/../../src/api_check/kernel_vec_transpose_check.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/../../src/api_check/kernel_vec_gather_check.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/../../src/api_check/kernel_vec_gatherb_check.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/../../src/api_check/kernel_vec_proposal_check.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/../../src/api_check/kernel_vec_reduce_check.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/../../src/api_check/kernel_vec_reduce_other_check.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/../../src/api_check/kernel_vec_reduce_other_whl_check.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/../../src/api_check/kernel_vec_broadcast_to_mm_check.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/../../src/api_check/kernel_copy_check.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/../../src/api_check/kernel_vec_compare_scalar_check.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/../../src/api_check/kernel_vec_compare_register_check.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/../../src/api_check/kernel_loaddata_check.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/../../src/api_check/kernel_vec_gather_mask_check.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/../../src/api_check/kernel_check_util.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/../../src/api_check/kernel_data_copy_check.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/../../src/api_check/kernel_data_copy_slice_check.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/../../src/api_check/kernel_data_copy_pad_check.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/../../src/api_check/kernel_cube_initconstvalue_check.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/../../src/api_check/kernel_vec_createvecindex_check.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/../../src/api_check/kernel_vec_bilinearinterpolation_check.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/../../src/api_check/kernel_vector_padding_check.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/../../src/api_check/kernel_vec_scatter_check.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/../../src/api_check/kernel_vec_select_check.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/../../src/api_check/kernel_vec_sort_check.cpp
)

if (ENABLE_TAR)
  set(LIB_TYPE STATIC)
else()
  set(LIB_TYPE SHARED)
endif()

foreach(product_type ${PRODUCT_TYPE_LIST})
    add_library(cpudebug_${product_type} ${LIB_TYPE}
        ${COMMOM_LIB_SRC}
        $<$<NOT:$<BOOL:${ENABLE_TAR}>>:${ASCENDC_CHECK_SRC}>
        model/pv_factory_base.cpp
        model/model_factory_mask.cpp
        $<$<STREQUAL:${product_type},ascend910>:model/tik_pv_factory.cpp;${MEM_BASE_LIB_SRC}>
        $<$<STREQUAL:${product_type},ascend610>:model/tik_pv_factory.cpp;${MEM_BASE_LIB_SRC}>
        $<$<STREQUAL:${product_type},ascend310p>:model/tik_pv_factory.cpp;${MEM_BASE_LIB_SRC}>
        $<$<STREQUAL:${product_type},ascend910B1>:model/k3_pv_factory.cpp;${MEM_BASE_LIB_SRC}>
        $<$<STREQUAL:${product_type},ascend310B1>:model/ascend310B1_pv_factory.cpp;${REG_BASE_LIB_SRC}>
        $<$<STREQUAL:${product_type},ascend610Lite>:model/ascend610Lite_pv_factory.cpp;${REG_BASE_LIB_SRC}>
        $<$<STREQUAL:${product_type},bs9sx2aa>:model/ascend610Lite_pv_factory.cpp;${REG_BASE_LIB_SRC}>
        $<$<STREQUAL:${product_type},mc61am21aa>:model/ascend610Lite_pv_factory.cpp;${REG_BASE_LIB_SRC}>
        $<$<STREQUAL:${product_type},ascend910_9599>:model/ascend910_9599_pv_factory.cpp;
            kernel_simt_cpu.cpp;
            ${REG_BASE_LIB_SRC}>
        $<$<STREQUAL:${product_type},mc62cm12aa>:model/mc62cm12aa_pv_factory.cpp;
            kernel_simt_cpu.cpp;
            ${REG_BASE_LIB_SRC}
        >
        $<$<STREQUAL:${product_type},kirinx90>:model/kirin_pv_factory.cpp;
            ${REG_BASE_LIB_SRC}>
        $<$<STREQUAL:${product_type},kirin9030>:model/kirin_pv_factory.cpp;
            ${REG_BASE_LIB_SRC}>
        ${SIMT_API_LIB_SRC}
    )
    target_compile_definitions(cpudebug_${product_type} PRIVATE
        __CCE_KT_TEST__=1
        ASCENDC_CPU_DEBUG=1
        ASCENDC_DEBUG=1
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
    )

    if(BUILD_OPEN_PROJECT)
        target_include_directories(cpudebug_${product_type} PRIVATE
            ${CPULIB_GEN_DIR}
            ${CMAKE_CURRENT_SOURCE_DIR}
            $<$<NOT:$<BOOL:${ENABLE_TAR}>>:${CMAKE_CURRENT_SOURCE_DIR}/../../src/api_check>
            $<$<NOT:$<BOOL:${ENABLE_TAR}>>:${CMAKE_CURRENT_SOURCE_DIR}/../../src/api_check/inc>
            ${CMAKE_CURRENT_SOURCE_DIR}/../../include
            $<$<STREQUAL:${product_type},ascend910>:${CMAKE_CURRENT_SOURCE_DIR}/../../../libraries/simulator/include/model_v100/pv_model/inc>
            $<$<STREQUAL:${product_type},ascend610>:${CMAKE_CURRENT_SOURCE_DIR}/../../../libraries/simulator/include/model_v200/pv_model/inc>
            $<$<STREQUAL:${product_type},ascend310p>:${CMAKE_CURRENT_SOURCE_DIR}/../../../libraries/simulator/include/model_v200/pv_model/inc>
            $<$<STREQUAL:${product_type},ascend910B1>:${CMAKE_CURRENT_SOURCE_DIR}/../../../libraries/simulator/include/model_v220/model_wrapper/k3/>
            $<$<STREQUAL:${product_type},ascend310B1>:${CMAKE_CURRENT_SOURCE_DIR}/../../../libraries/simulator/include/model_onetrack/model_wrapper/k3/>
            $<$<STREQUAL:${product_type},ascend910_9599>:${CMAKE_CURRENT_SOURCE_DIR}/../../../libraries/simulator/include/model_v310/model_wrapper/k3/>
            $<$<STREQUAL:${product_type},mc62cm12aa>:${CMAKE_CURRENT_SOURCE_DIR}/../../../libraries/simulator/include/model_mc62cm12aa/model_wrapper/k3/>
            $<$<STREQUAL:${product_type},mc62cm12aa>:${CMAKE_CURRENT_SOURCE_DIR}/../../../libraries/simulator/include/model_mc62cm12aa/common/log/>
            $<$<STREQUAL:${product_type},mc62cm12aa>:${CMAKE_CURRENT_SOURCE_DIR}/../../../libraries/simulator/include/model_mc62cm12aa/common_inc/>
            $<$<STREQUAL:${product_type},ascend610Lite>:${CMAKE_CURRENT_SOURCE_DIR}/../../../libraries/simulator/include/model_ascend_610lite/model_wrapper/k3/>
            $<$<STREQUAL:${product_type},bs9sx2aa>:${CMAKE_CURRENT_SOURCE_DIR}/../../../libraries/simulator/include/model_ascend_610lite/model_wrapper/k3/>
            $<$<STREQUAL:${product_type},mc61am21aa>:${CMAKE_CURRENT_SOURCE_DIR}/../../../libraries/simulator/include/model_ascend_610lite/model_wrapper/k3/>
            $<$<STREQUAL:${product_type},kirinx90>:${CMAKE_CURRENT_SOURCE_DIR}/../../../libraries/simulator/include/model_kirinx90/model_wrapper/k3/>
            $<$<STREQUAL:${product_type},kirin9030>:${CMAKE_CURRENT_SOURCE_DIR}/../../../libraries/simulator/include/model_kirin9030/model_wrapper/k3/>
            ${ASCEND_CANN_PACKAGE_PATH}/${CMAKE_SYSTEM_PROCESSOR}-linux/pkg_inc/base
            ${ASCEND_CANN_PACKAGE_PATH}/include
            ${ASCEND_CANN_PACKAGE_PATH}/include/base
            ${ASCEND_CANN_PACKAGE_PATH}/include/ascendc/highlevel_api
        )
    else()
        target_include_directories(cpudebug_${product_type} PRIVATE
            ${CPULIB_GEN_DIR}
            ${CMAKE_CURRENT_SOURCE_DIR}
            $<$<NOT:$<BOOL:${ENABLE_TAR}>>:${CMAKE_CURRENT_SOURCE_DIR}/../../src/api_check>
            $<$<NOT:$<BOOL:${ENABLE_TAR}>>:${CMAKE_CURRENT_SOURCE_DIR}/../../src/api_check/inc>
            ${CMAKE_CURRENT_SOURCE_DIR}/../../include
            $<$<STREQUAL:${product_type},ascend910>:${TOP_DIR}/ace/csruntime/model/model_v100/pv_model/inc>
            $<$<STREQUAL:${product_type},ascend610>:${TOP_DIR}/ace/csruntime/model/model_v200/pv_model/inc>
            $<$<STREQUAL:${product_type},ascend310p>:${TOP_DIR}/ace/csruntime/model/model_v200/pv_model/inc>
            $<$<STREQUAL:${product_type},ascend910B1>:${TOP_DIR}/ace/csruntime/model/model_v220/model_wrapper/k3/>
            $<$<STREQUAL:${product_type},ascend310B1>:${TOP_DIR}/ace/csruntime/model/model_onetrack/model_wrapper/k3/>
            $<$<STREQUAL:${product_type},ascend910_9599>:${TOP_DIR}/ace/csruntime/model/model_v310/model_wrapper/k3/>
            $<$<STREQUAL:${product_type},mc62cm12aa>:${TOP_DIR}/ace/csruntime/model/model_mc62cm12aa/model_wrapper/k3/>
            $<$<STREQUAL:${product_type},mc62cm12aa>:${TOP_DIR}/ace/csruntime/model/model_mc62cm12aa/common/log/>
            $<$<STREQUAL:${product_type},mc62cm12aa>:${TOP_DIR}/ace/csruntime/model/model_mc62cm12aa/common_inc/>
            $<$<STREQUAL:${product_type},ascend610Lite>:${TOP_DIR}/ace/csruntime/model/model_ascend_610lite/model_wrapper/k3/>
            $<$<STREQUAL:${product_type},bs9sx2aa>:${TOP_DIR}/ace/csruntime/model/model_ascend_610lite/model_wrapper/k3/>
            $<$<STREQUAL:${product_type},mc61am21aa>:${TOP_DIR}/ace/csruntime/model/model_ascend_610lite/model_wrapper/k3/>
            $<$<STREQUAL:${product_type},kirinx90>:${TOP_DIR}/ace/csruntime/model/model_kirinx90/model_wrapper/k3/>
            $<$<STREQUAL:${product_type},kirin9030>:${TOP_DIR}/ace/csruntime/model/model_kirin9030/model_wrapper/k3/>
            ${TOP_DIR}/abl/slog/inc/toolchain
            ${TOP_DIR}/abl/libc_sec/include
            ${TOP_DIR}/metadef/inc
            ${TOP_DIR}/atc/opcompiler/ascendc_compiler/api/
            ${TOP_DIR}/atc/opcompiler/ascendc_compiler/api/include
            ${TOP_DIR}/asc/asc-devkit/
            ${TOP_DIR}/asc/asc-devkit/include
        )
    endif()


    target_compile_options(cpudebug_${product_type} PRIVATE
        -Wextra
        -Werror
        -Wfloat-equal
        -fPIC
        -fstack-protector-all
        -O2
        -fno-common
        -Wno-reorder
        -fstack-protector-strong
        -D_FORTIFY_SOURCE=2
        -Wno-format-extra-args
        -Wno-unused-function
    )

    target_compile_definitions(cpudebug_${product_type} PRIVATE
        $<$<STREQUAL:${product_type},ascend910B1>:NO_COSIM>
        $<$<STREQUAL:${product_type},ascend310B1>:NO_COSIM>
        $<$<STREQUAL:${product_type},ascend910_9599>:NO_COSIM>
        $<$<STREQUAL:${product_type},mc62cm12aa>:NO_COSIM>
        $<$<STREQUAL:${product_type},ascend610Lite>:NO_COSIM>
        $<$<STREQUAL:${product_type},bs9sx2aa>:NO_COSIM>
        $<$<STREQUAL:${product_type},mc61am21aa>:NO_COSIM>
        $<$<STREQUAL:${product_type},kirinx90>:NO_COSIM>
        $<$<STREQUAL:${product_type},kirin9030>:NO_COSIM>
    )

    target_link_libraries(cpudebug_${product_type} PRIVATE
        $<BUILD_INTERFACE:intf_pub_cxx17>
        $<BUILD_INTERFACE:tikcfw_headers>
        $<BUILD_INTERFACE:mmpa_headers>
        -Wl,--no-as-needed
        mmpa
        c_sec
        unified_dlog
        pthread
        $<$<STREQUAL:${product_type},ascend910>:pvmodel_${product_type}>
        $<$<STREQUAL:${product_type},ascend310p>:pvmodel_${product_type}>
        $<$<STREQUAL:${product_type},ascend610>:pvmodel_${product_type}>
        $<$<STREQUAL:${product_type},ascend910B1>:pem_davinci_${product_type}>
        $<$<STREQUAL:${product_type},ascend310B1>:pem_davinci_ascend310B>
        $<$<STREQUAL:${product_type},ascend910_9599>:pem_davinci_ascend910_9599>
        $<$<STREQUAL:${product_type},mc62cm12aa>:pem_davinci_mc62cm12aa>
        $<$<STREQUAL:${product_type},ascend610Lite>:pem_davinci_ascend610Lite>
        $<$<STREQUAL:${product_type},bs9sx2aa>:pem_davinci_ascend610Lite>
        $<$<STREQUAL:${product_type},mc61am21aa>:pem_davinci_ascend610Lite>
        $<$<STREQUAL:${product_type},kirinx90>:pem_davinci_kirinx90>
        $<$<STREQUAL:${product_type},kirin9030>:pem_davinci_kirin9030>
        -Wl,--as-needed
    )

    add_dependencies(cpudebug_${product_type} tar_stub)

    target_link_options(cpudebug_${product_type} PRIVATE
        $<$<CONFIG:Release>:-s>
    )

    if (ENABLE_TAR)
        set_target_properties(cpudebug_${product_type} PROPERTIES
            OUTPUT_NAME cpudebug_model
            ARCHIVE_OUTPUT_DIRECTORY ${CMAKE_CURRENT_BINARY_DIR}/${product_type})
        install(TARGETS cpudebug_${product_type}
            ARCHIVE DESTINATION lib/${product_type} OPTIONAL)
        install(FILES
            ${CMAKE_CURRENT_SOURCE_DIR}/model/model_factory_mask.h
            DESTINATION lib/include/model OPTIONAL)
    else()
        set_target_properties(cpudebug_${product_type} PROPERTIES
            OUTPUT_NAME cpudebug
            LIBRARY_OUTPUT_DIRECTORY ${CMAKE_CURRENT_BINARY_DIR}/${product_type})

        if(BUILD_OPEN_PROJECT)
            product_dir(${product_type} Product_cap)
            install(TARGETS cpudebug_${product_type}
                LIBRARY DESTINATION lib/${Product_cap} OPTIONAL)
        else()
            install(TARGETS cpudebug_${product_type}
                LIBRARY DESTINATION ${INSTALL_LIBRARY_DIR}/${product_type} OPTIONAL)
        endif()
    endif()
endforeach()
