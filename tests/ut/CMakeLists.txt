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
project(ascendc_ut)

set(TIKCPP_PRODUCT_TYPE_LIST ascend910 ascend610 ascend310p ascend910B1_AIC ascend910B1_AIV ascend310B1 ascend610Lite ascend910_9599_AIV_BASIC
ascend910_9599_AIV_FRAMEWORK ascend910_9599_AIV_MICRO ascend910_9599_AIV_SIMT ascend910_9599_AIC
mc62cm12aa_AIC mc62cm12aa_BASIC mc62cm12aa_FRAMEWORK mc62cm12aa_MICRO mc62cm12aa_SIMT
)

set(TIKICPULIB_PRODUCT_TYPE_LIST ascend910 ascend610 ascend310p ascend910B1_AIC ascend910B1_AIV)

if (CMAKE_SYSTEM_PROCESSOR MATCHES "x86_64" AND KIRIN_BUILD_CPU_DEBUG)
  #tmp disabled until devkit-dev OK
  #list(APPEND TIKICPULIB_PRODUCT_TYPE_LIST kirinx90)
  #list(APPEND TIKCPP_PRODUCT_TYPE_LIST kirinx90)
endif()

add_compile_definitions(ASCENDC_CPU_DEBUG=1 ASCENDC_DUMP=0)

message(STATUS "tikcpp_ut_test compile start")
set(CMAKE_CXX_STANDARD 17)

set(LOCAL_DIR ${CMAKE_CURRENT_SOURCE_DIR})
set(ASCENDC_SYS_DIR ${ASCEND_CANN_PACKAGE_PATH}/${CMAKE_SYSTEM_PROCESSOR}-linux)

# include(${ASCENDC_TOOLS_ROOT_DIR}/cmake/dependencies.cmake)

####################################################################
####################################################################
set(ASCENDC_TEST_HEADER_FILES
    ${LOCAL_DIR}/common/
    ${LOCAL_DIR}/testcase/
    ${ASCENDC_SYS_DIR}/tikcpp/tikcfw
    ${ASCENDC_SYS_DIR}/tikcpp/tikcfw/interface
    ${ASCENDC_SYS_DIR}/tikcpp/tikcfw/impl
    ${ASCENDC_TOOLS_ROOT_DIR}/cpudebug/include/
    ${ASCENDC_TOOLS_ROOT_DIR}/cpudebug/model/cpulib/
    ${ASCENDC_TOOLS_ROOT_DIR}/cpudebug/src/
    ${ASCENDC_TOOLS_ROOT_DIR}/cpudebug/src/api_check
    ${ASCENDC_TOOLS_ROOT_DIR}/cpudebug/src/api_check/inc
    ${CMAKE_CURRENT_BINARY_DIR}/stub
)

# common ut src files
file(GLOB ASCENDC_TEST_COMMON_SRC_FILES
    ${LOCAL_DIR}/common/common.cpp
    ${ASCENDC_TOOLS_ROOT_DIR}/cpudebug/src/regfwk/stub_base.cpp
)

# common test cases
file(GLOB ASCENDC_TEST_COMMON_CASE_SRC_FILES
    ${LOCAL_DIR}/testcase/common/*.cpp
    ${LOCAL_DIR}/testcase/tikcpp_case_common/*.cpp
)

file(GLOB ASCENDC_SRC_FILES
    ${ASCENDC_TOOLS_ROOT_DIR}/cpudebug/model/cpulib/*.cpp
    ${ASCENDC_TOOLS_ROOT_DIR}/cpudebug/model/cpulib/encoding/*.cpp
    ${ASCENDC_TOOLS_ROOT_DIR}/cpudebug/src/api_check/*.cpp
    ${ASCENDC_TOOLS_ROOT_DIR}/cpudebug/model/cpulib/simt_api/*.cpp
)

file(GLOB ASCENDC_SRC_REG_BASE_FILES
    ${ASCENDC_TOOLS_ROOT_DIR}/cpudebug/model/cpulib/reg_base/*.cpp
)

file(GLOB ASCENDC_SRC_REUSE_MEM_BASE_FILES
    ${ASCENDC_TOOLS_ROOT_DIR}/cpudebug/model/cpulib/mem_base/kernel_operator_vec_transpose_debug.cpp
    ${ASCENDC_TOOLS_ROOT_DIR}/cpudebug/model/cpulib/mem_base/kernel_operator_proposal_debug.cpp
)


file(GLOB ASCENDC_SRC_MEM_BASE_FILES
    ${ASCENDC_TOOLS_ROOT_DIR}/cpudebug/model/cpulib/mem_base/*.cpp
)

file(GLOB ASCENDC_API_CHECK_CASE_SRC_FILES
    ${LOCAL_DIR}/testcase/tikcpp_api_check/*.cpp
)

file(GLOB TEST_SIMT_CASE_FILES
    ${LOCAL_DIR}/testcase/simt/test_simt_atomic.cpp
)

foreach(product_type ${TIKCPP_PRODUCT_TYPE_LIST})
    add_executable(asctools_datafunc_utest_${product_type}
        ${ASCENDC_SRC_FILES}
        ${LOCAL_DIR}/main_global.cpp
        ${CMAKE_CURRENT_BINARY_DIR}/stub/intri_fun.cpp
        ${ASCENDC_TEST_COMMON_SRC_FILES}
        $<$<STREQUAL:${product_type},ascend910>:${ASCENDC_TEST_COMMON_CASE_SRC_FILES};${ASCENDC_API_CHECK_CASE_SRC_FILES};${ASCENDC_SRC_MEM_BASE_FILES}>
        $<$<STREQUAL:${product_type},ascend610>:${ASCENDC_TEST_COMMON_CASE_SRC_FILES};${ASCENDC_API_CHECK_CASE_SRC_FILES};${ASCENDC_SRC_MEM_BASE_FILES}>
        $<$<STREQUAL:${product_type},ascend310p>:${ASCENDC_TEST_COMMON_CASE_SRC_FILES};${ASCENDC_API_CHECK_CASE_SRC_FILES};${ASCENDC_SRC_MEM_BASE_FILES}>
        $<$<STREQUAL:${product_type},ascend910B1_AIC>:${ASCENDC_API_CHECK_CASE_SRC_FILES};${ASCENDC_SRC_MEM_BASE_FILES}>
        $<$<STREQUAL:${product_type},ascend910B1_AIV>:${ASCENDC_API_CHECK_CASE_SRC_FILES};${ASCENDC_SRC_MEM_BASE_FILES}>
        $<$<STREQUAL:${product_type},ascend310B1>:${ASCENDC_SRC_REG_BASE_FILES};${ASCENDC_SRC_REUSE_MEM_BASE_FILES}>
        $<$<STREQUAL:${product_type},ascend610Lite>:${ASCENDC_SRC_REG_BASE_FILES};${ASCENDC_SRC_REUSE_MEM_BASE_FILES}>
        $<$<STREQUAL:${product_type},kirinx90>:${ASCENDC_TEST_COMMON_CASE_SRC_FILES};${ASCENDC_SRC_REG_BASE_FILES};${ASCENDC_SRC_REUSE_MEM_BASE_FILES};${LOCAL_DIR}/testcase/tikcpp_case_kirin/test_copy_kirin.cpp>
        ${ASCENDC_TOOLS_ROOT_DIR}/cpudebug/model/cpulib/model/pv_factory_base.cpp
        ${ASCENDC_TOOLS_ROOT_DIR}/cpudebug/model/cpulib/model/model_factory_mask.cpp
        ${LOCAL_DIR}/common/dlog_stub.cpp
        $<$<STREQUAL:${product_type},ascend910>:${ASCENDC_TOOLS_ROOT_DIR}/cpudebug/model/cpulib/model/tik_pv_factory.cpp;${LOCAL_DIR}/common/tik_pv_wrapper.cpp;${LOCAL_DIR}/common/alog_stub.cpp>
        $<$<STREQUAL:${product_type},ascend610>:${ASCENDC_TOOLS_ROOT_DIR}/cpudebug/model/cpulib/model/tik_pv_factory.cpp;${LOCAL_DIR}/common/tik_pv_wrapper.cpp;${LOCAL_DIR}/common/alog_stub.cpp>
        $<$<STREQUAL:${product_type},ascend310p>:${ASCENDC_TOOLS_ROOT_DIR}/cpudebug/model/cpulib/model/tik_pv_factory.cpp;${LOCAL_DIR}/common/tik_pv_wrapper.cpp;${LOCAL_DIR}/common/alog_stub.cpp>
        $<$<STREQUAL:${product_type},ascend910B1_AIC>:${ASCENDC_TOOLS_ROOT_DIR}/cpudebug/model/cpulib/model/k3_pv_factory.cpp;${LOCAL_DIR}/common/k3_pvwrap.cpp>
        $<$<STREQUAL:${product_type},ascend910B1_AIV>:${ASCENDC_TOOLS_ROOT_DIR}/cpudebug/model/cpulib/model/k3_pv_factory.cpp;${LOCAL_DIR}/common/k3_pvwrap.cpp>
        $<$<STREQUAL:${product_type},ascend310B1>:${ASCENDC_TOOLS_ROOT_DIR}/cpudebug/model/cpulib/model/ascend310B1_pv_factory.cpp;${LOCAL_DIR}/common/k3_pvwrap.cpp>
        $<$<STREQUAL:${product_type},ascend610Lite>:${ASCENDC_TOOLS_ROOT_DIR}/cpudebug/model/cpulib/model/ascend610Lite_pv_factory.cpp;${LOCAL_DIR}/common/k3_pvwrap.cpp>
        $<$<STREQUAL:${product_type},ascend910_9599_AIV_BASIC>:${ASCENDC_API_CHECK_CASE_SRC_FILES};${ASCENDC_SRC_REG_BASE_FILES};${ASCENDC_SRC_REUSE_MEM_BASE_FILES}>
        $<$<STREQUAL:${product_type},ascend910_9599_AIV_FRAMEWORK>:${ASCENDC_API_CHECK_CASE_SRC_FILES};${ASCENDC_SRC_REG_BASE_FILES};${ASCENDC_SRC_REUSE_MEM_BASE_FILES}>
        $<$<STREQUAL:${product_type},ascend910_9599_AIV_HIGH_LEVEL>:${ASCENDC_API_CHECK_CASE_SRC_FILES};${ASCENDC_SRC_REG_BASE_FILES};${ASCENDC_SRC_REUSE_MEM_BASE_FILES}>
        $<$<STREQUAL:${product_type},ascend910_9599_AIV_MICRO>:${ASCENDC_API_CHECK_CASE_SRC_FILES};${ASCENDC_SRC_REG_BASE_FILES};${ASCENDC_SRC_REUSE_MEM_BASE_FILES}>
        $<$<STREQUAL:${product_type},ascend910_9599_AIV_SIMT>:${ASCENDC_API_CHECK_CASE_SRC_FILES};${ASCENDC_SRC_REG_BASE_FILES};${ASCENDC_SRC_REUSE_MEM_BASE_FILES}>
        $<$<STREQUAL:${product_type},ascend910_9599_AIC>:${ASCENDC_SRC_REG_BASE_FILES};${ASCENDC_TEST_COMMON_CASE_SRC_FILES}>
        $<$<STREQUAL:${product_type},ascend910_9599_AIV_BASIC>:${ASCENDC_TOOLS_ROOT_DIR}/cpudebug/model/cpulib/model/ascend910_9599_pv_factory.cpp;${LOCAL_DIR}/common/k3_pvwrap.cpp>
        $<$<STREQUAL:${product_type},ascend910_9599_AIV_FRAMEWORK>:${ASCENDC_TOOLS_ROOT_DIR}/cpudebug/model/cpulib/model/ascend910_9599_pv_factory.cpp;${LOCAL_DIR}/common/k3_pvwrap.cpp>
        $<$<STREQUAL:${product_type},ascend910_9599_AIV_HIGH_LEVEL>:${ASCENDC_TOOLS_ROOT_DIR}/cpudebug/model/cpulib/model/ascend910_9599_pv_factory.cpp;${LOCAL_DIR}/common/k3_pvwrap.cpp>
        $<$<STREQUAL:${product_type},ascend910_9599_AIV_MICRO>:${ASCENDC_TOOLS_ROOT_DIR}/cpudebug/model/cpulib/model/ascend910_9599_pv_factory.cpp;${LOCAL_DIR}/common/k3_pvwrap.cpp>
        $<$<STREQUAL:${product_type},ascend910_9599_AIV_SIMT>:${ASCENDC_TOOLS_ROOT_DIR}/cpudebug/model/cpulib/model/ascend910_9599_pv_factory.cpp;${LOCAL_DIR}/common/k3_pvwrap.cpp>
        $<$<STREQUAL:${product_type},ascend910_9599_AIC>:${ASCENDC_TOOLS_ROOT_DIR}/cpudebug/model/cpulib/model/ascend910_9599_pv_factory.cpp;${LOCAL_DIR}/common/k3_pvwrap.cpp>
        $<$<STREQUAL:${product_type},mc62cm12aa_FRAMEWORK>:${ASCENDC_API_CHECK_CASE_SRC_FILES};${ASCENDC_SRC_REG_BASE_FILES};${ASCENDC_SRC_REUSE_MEM_BASE_FILES}>
        $<$<STREQUAL:${product_type},mc62cm12aa_FRAMEWORK>:${ASCENDC_TOOLS_ROOT_DIR}/cpudebug/model/cpulib/model/mc62cm12aa_pv_factory.cpp;${LOCAL_DIR}/common/k3_pvwrap.cpp>
        $<$<STREQUAL:${product_type},mc62cm12aa_BASIC>:${ASCENDC_API_CHECK_CASE_SRC_FILES};${ASCENDC_SRC_REG_BASE_FILES};${ASCENDC_SRC_REUSE_MEM_BASE_FILES}>
        $<$<STREQUAL:${product_type},mc62cm12aa_BASIC>:${ASCENDC_TOOLS_ROOT_DIR}/cpudebug/model/cpulib/model/mc62cm12aa_pv_factory.cpp;${LOCAL_DIR}/common/k3_pvwrap.cpp>
        $<$<STREQUAL:${product_type},mc62cm12aa_MICRO>:${ASCENDC_API_CHECK_CASE_SRC_FILES};${ASCENDC_SRC_REG_BASE_FILES};${ASCENDC_SRC_REUSE_MEM_BASE_FILES}>
        $<$<STREQUAL:${product_type},mc62cm12aa_SIMT>:${ASCENDC_API_CHECK_CASE_SRC_FILES};${ASCENDC_SRC_REG_BASE_FILES};${ASCENDC_SRC_REUSE_MEM_BASE_FILES}>
        $<$<STREQUAL:${product_type},mc62cm12aa_AIC>:${ASCENDC_SRC_REG_BASE_FILES}>
        $<$<STREQUAL:${product_type},mc62cm12aa_MICRO>:${ASCENDC_TOOLS_ROOT_DIR}/cpudebug/model/cpulib/model/mc62cm12aa_pv_factory.cpp;${LOCAL_DIR}/common/k3_pvwrap.cpp>
        $<$<STREQUAL:${product_type},mc62cm12aa_SIMT>:${ASCENDC_TOOLS_ROOT_DIR}/cpudebug/model/cpulib/model/mc62cm12aa_pv_factory.cpp;${LOCAL_DIR}/common/k3_pvwrap.cpp>
        $<$<STREQUAL:${product_type},mc62cm12aa_AIC>:${ASCENDC_TOOLS_ROOT_DIR}/cpudebug/model/cpulib/model/mc62cm12aa_pv_factory.cpp;${LOCAL_DIR}/common/k3_pvwrap.cpp>
        $<$<STREQUAL:${product_type},kirinx90>:${ASCENDC_TOOLS_ROOT_DIR}/cpudebug/model/cpulib/model/kirin_pv_factory.cpp;${LOCAL_DIR}/common/k3_pvwrap.cpp>
        ${ASCENDC_TEST_${product_type}_CASE_SRC_FILES}
        $<$<STREQUAL:${product_type},ascend910_9599_AIV_SIMT>:${TEST_SIMT_CASE_FILES}>
        $<$<STREQUAL:${product_type},mc62cm12aa_SIMT>:${TEST_SIMT_CASE_FILES}>
    )

    add_dependencies(asctools_datafunc_utest_${product_type} prepare_target_ut mockcpp_static)
    # add soc version flags
    if(${product_type} STREQUAL "ascend910")
        target_compile_definitions(asctools_datafunc_utest_${product_type} PRIVATE
            UT_TEST
            __CCE_AICORE__=100
            __NPU_ARCH__=1001
            __DAV_C100__
            __UT_CHIP_VER__=910
    )
    elseif(${product_type} STREQUAL "ascend610")
        target_compile_definitions(asctools_datafunc_utest_${product_type} PRIVATE
            UT_TEST
            __CCE_AICORE__=200
            __NPU_ARCH__=2002
            __DAV_M200__
            __UT_CHIP_VER__=610
        )
    elseif(${product_type} STREQUAL "ascend310p")
        target_compile_definitions(asctools_datafunc_utest_${product_type} PRIVATE
            UT_TEST
            __CCE_AICORE__=200
            __NPU_ARCH__=2002
            __DAV_M200__
            __UT_CHIP_VER__=710
        )
    elseif(${product_type} STREQUAL "ascend910B1_AIC")
        target_compile_definitions(asctools_datafunc_utest_${product_type} PRIVATE
            UT_TEST
            __CCE_AICORE__=220
            __NPU_ARCH__=2201
            __DAV_C220__
            __DAV_C220_CUBE__
            __DAV_CUBE__
        )
    elseif(${product_type} STREQUAL "ascend910B1_AIV")
        target_compile_definitions(asctools_datafunc_utest_${product_type} PRIVATE
            UT_TEST
            __CCE_AICORE__=220
            __NPU_ARCH__=2201
            __DAV_C220__
            __DAV_C220_VEC__
            __DAV_VEC__
        )
    elseif(${product_type} STREQUAL "ascend310B1")
        target_compile_definitions(asctools_datafunc_utest_${product_type} PRIVATE
            UT_TEST
            __CCE_AICORE__=300
            __NPU_ARCH__=3002
            __DAV_M300__
            __UT_CHIP_VER__=300
        )
    elseif(${product_type} STREQUAL "kirinx90")
        target_compile_definitions(asctools_datafunc_utest_${product_type} PRIVATE
            UT_TEST
            __CCE_KT_TEST__=1
            __CCE_AICORE__=300
            __NPU_ARCH__=3003
            __DAV_L300__
            __UT_CHIP_VER__=300
        )
    elseif(${product_type} STREQUAL "ascend610Lite")
        target_compile_definitions(asctools_datafunc_utest_${product_type} PRIVATE
            UT_TEST
            __CCE_AICORE__=310
            __DAV_M310__
            __NPU_ARCH__=3102
            __UT_CHIP_VER__=310
        )
    elseif(${product_type} STREQUAL "ascend910_9599_AIC")
        target_compile_definitions(asctools_datafunc_utest_${product_type} PRIVATE
            UT_TEST
            __CCE_AICORE__=310
            __DAV_C310__
            __NPU_ARCH__=3101
            __UT_CHIP_VER__=310
            __DAV_C310_CUBE__
        )
    elseif(${product_type} STREQUAL "ascend910_9599_AIV_BASIC")
        target_compile_definitions(asctools_datafunc_utest_${product_type} PRIVATE
            ST_TEST
            __CCE_AICORE__=310
            __DAV_C310__
            __NPU_ARCH__=3101
            __ST_CHIP_VER__=310
            __DAV_C310_VEC__
        )
    elseif(${product_type} STREQUAL "ascend910_9599_AIV_FRAMEWORK")
        target_compile_definitions(asctools_datafunc_utest_${product_type} PRIVATE
            ST_TEST
            __CCE_AICORE__=310
            __DAV_C310__
            __NPU_ARCH__=3101
            __ST_CHIP_VER__=310
            __DAV_C310_VEC__
        )
    elseif(${product_type} STREQUAL "ascend910_9599_AIV_HIGH_LEVEL")
        target_compile_definitions(asctools_datafunc_utest_${product_type} PRIVATE
            ST_TEST
            __CCE_AICORE__=310
            __DAV_C310__
            __NPU_ARCH__=3101
            __ST_CHIP_VER__=310
            __DAV_C310_VEC__
        )
    elseif(${product_type} STREQUAL "ascend910_9599_AIV_MICRO")
        target_compile_definitions(asctools_datafunc_utest_${product_type} PRIVATE
            ST_TEST
            __CCE_AICORE__=310
            __DAV_C310__
            __NPU_ARCH__=3101
            __ST_CHIP_VER__=310
            __DAV_C310_VEC__
        )
    elseif(${product_type} STREQUAL "ascend910_9599_AIV_SIMT")
        target_compile_definitions(asctools_datafunc_utest_${product_type} PRIVATE
            ST_TEST
            __CCE_AICORE__=310
            __DAV_C310__
            __NPU_ARCH__=3101
            __ST_CHIP_VER__=310
            __DAV_C310_VEC__
        )
    elseif(${product_type} STREQUAL "mc62cm12aa_FRAMEWORK")
        target_compile_definitions(asctools_datafunc_utest_${product_type} PRIVATE
            UT_TEST
            __NPU_ARCH__=5102
        )
    elseif(${product_type} STREQUAL "mc62cm12aa_BASIC")
        target_compile_definitions(asctools_datafunc_utest_${product_type} PRIVATE
            UT_TEST
            __NPU_ARCH__=5102
        )
    elseif(${product_type} STREQUAL "mc62cm12aa_MICRO")
        target_compile_definitions(asctools_datafunc_utest_${product_type} PRIVATE
            UT_TEST
            __NPU_ARCH__=5102
        )
    elseif(${product_type} STREQUAL "mc62cm12aa_SIMT")
        target_compile_definitions(asctools_datafunc_utest_${product_type} PRIVATE
            UT_TEST
            __NPU_ARCH__=5102
        )
    elseif(${product_type} STREQUAL "mc62cm12aa_AIC")
        target_compile_definitions(asctools_datafunc_utest_${product_type} PRIVATE
            UT_TEST
            __NPU_ARCH__=5102
        )
    endif()

    target_compile_definitions(asctools_datafunc_utest_${product_type} PRIVATE ASCENDC_CPU_DEBUG=1
                                                                    ASCENDC_OOM=1)


    target_include_directories(asctools_datafunc_utest_${product_type} PRIVATE
        ${ASCENDC_TEST_HEADER_FILES}
        ${ASCENDC_SYS_DIR}/pkg_inc/base/
        ${ASCENDC_SYS_DIR}/include/base/
        mmpa_headers
        slog_headers
    )

    target_compile_options(asctools_datafunc_utest_${product_type} PRIVATE
        -g
        -fno-access-control
        -Werror
        -Wno-unused-function
    )

    target_link_libraries(asctools_datafunc_utest_${product_type} PRIVATE
        $<BUILD_INTERFACE:intf_llt_pub>
        $<BUILD_INTERFACE:mmpa_headers>
        -Wl,--no-as-needed
        c_sec
        mmpa
        error_manager
        -Wl,--as-needed
    )

    run_llt_test(
        TARGET asctools_datafunc_utest_${product_type}
        TASK_NUM 1
    )
endforeach()

set(tikcpulib_path ${ASCENDC_TOOLS_ROOT_DIR}/cpudebug/model/scripts)
set(gen_stub_path ${CMAKE_CURRENT_BINARY_DIR}/stub)

add_custom_command(
    OUTPUT ${CMAKE_CURRENT_BINARY_DIR}/stub/intri_fun.cpp
           ${CMAKE_CURRENT_BINARY_DIR}/stub/intri_fmt.cpp
    COMMAND ${LOCAL_DIR}/../cmake/tools/prepare.sh ${gen_stub_path} ${tikcpulib_path}
    WORKING_DIRECTORY ${CMAKE_CURRENT_BINARY_DIR}
)

add_custom_target(prepare_target_ut ALL
    DEPENDS ${CMAKE_CURRENT_BINARY_DIR}/stub/intri_fun.cpp
            ${CMAKE_CURRENT_BINARY_DIR}/stub/intri_fmt.cpp
)

####################################################################
####################################################################
set(TIKICPULIB_TEST_HEADER_FILES
    ${LOCAL_DIR}/common/
    ${LOCAL_DIR}/testcase/
    ${ASCENDC_SYS_DIR}/tikcpp/tikcfw
    ${ASCENDC_SYS_DIR}/tikcpp/tikcfw/interface
    ${ASCENDC_SYS_DIR}/tikcpp/tikcfw/impl
    ${ASCENDC_TOOLS_ROOT_DIR}/cpudebug/include/
    ${ASCENDC_TOOLS_ROOT_DIR}/cpudebug/model/npuchklib/
    ${ASCENDC_TOOLS_ROOT_DIR}/cpudebug/model/cpulib/
    ${ASCENDC_TOOLS_ROOT_DIR}/cpudebug/src/
    ${ASCENDC_TOOLS_ROOT_DIR}/cpudebug/src/api_check/
    ${ASCENDC_TOOLS_ROOT_DIR}/cpudebug/src/api_check/inc
    ${CMAKE_CURRENT_BINARY_DIR}/stub
)

file(GLOB TIKICPULIB_SRC_FILES
    ${ASCENDC_TOOLS_ROOT_DIR}/cpudebug/model/cpulib/*.cpp
    ${ASCENDC_TOOLS_ROOT_DIR}/cpudebug/src/api_check/*.cpp
    ${ASCENDC_TOOLS_ROOT_DIR}/cpudebug/model/ccelib/*.cpp
    ${ASCENDC_TOOLS_ROOT_DIR}/cpudebug/model/npuchklib/*.cpp
    ${ASCENDC_TOOLS_ROOT_DIR}/cpudebug/src/regfwk/*.cpp
    ${ASCENDC_TOOLS_ROOT_DIR}/cpudebug/src/acl_stub/*.cpp
)

file(GLOB TEST_TIKICPULIB_CASE_FILES
    ${LOCAL_DIR}/testcase/ccelib/test_ccelib.cpp
    ${LOCAL_DIR}/testcase/tikicpulib/test_tikicpulib_fullprocess.cpp
    ${LOCAL_DIR}/testcase/tikicpulib/test_stubbacktrace.cpp
    ${LOCAL_DIR}/testcase/npuchklib/test_engine.cpp
    ${LOCAL_DIR}/testcase/npuchklib/test_executor.cpp
    ${LOCAL_DIR}/testcase/npuchklib/test_npuchklib.cpp
    ${LOCAL_DIR}/testcase/regfwk/test_stub_base.cpp
    ${LOCAL_DIR}/testcase/regfwk/test_stub_reg.cpp
    ${LOCAL_DIR}/testcase/regfwk/test_kernel_print_lock.cpp
    ${LOCAL_DIR}/testcase/acl_stub/test_acl_stub.cpp
)

file(GLOB TEST_CUBE_GROUP_CASE_FILES
    ${LOCAL_DIR}/testcase/tikicpulib/test_cube_group.cpp
)

# tikicpulib_utest
foreach(product_type ${TIKICPULIB_PRODUCT_TYPE_LIST})
    add_executable(tikicpulib_utest_${product_type}
        ${TIKICPULIB_SRC_FILES}
        ${LOCAL_DIR}/main_global.cpp
        ${CMAKE_CURRENT_BINARY_DIR}/stub/intri_fun.cpp
        ${CMAKE_CURRENT_BINARY_DIR}/stub/intri_fmt.cpp
        ${TEST_TIKICPULIB_CASE_FILES}
        ${ASCENDC_TEST_COMMON_SRC_FILES}
        $<$<STREQUAL:${product_type},ascend910>:${ASCENDC_TEST_COMMON_CASE_SRC_FILES};${ASCENDC_SRC_MEM_BASE_FILES}>
        $<$<STREQUAL:${product_type},ascend610>:${ASCENDC_TEST_COMMON_CASE_SRC_FILES};${ASCENDC_SRC_MEM_BASE_FILES}>
        $<$<STREQUAL:${product_type},ascend310p>:${ASCENDC_TEST_COMMON_CASE_SRC_FILES};${ASCENDC_SRC_MEM_BASE_FILES}>
        $<$<STREQUAL:${product_type},ascend910B1_AIC>:${ASCENDC_SRC_MEM_BASE_FILES};${TEST_CUBE_GROUP_CASE_FILES}>
        $<$<STREQUAL:${product_type},ascend910B1_AIV>:${ASCENDC_SRC_MEM_BASE_FILES}>
        $<$<STREQUAL:${product_type},ascend310B1>:${ASCENDC_SRC_REG_BASE_FILES};${ASCENDC_SRC_REUSE_MEM_BASE_FILES}>
        $<$<STREQUAL:${product_type},kirinx90>:${ASCENDC_SRC_REG_BASE_FILES};${ASCENDC_SRC_REUSE_MEM_BASE_FILES}>
        $<$<STREQUAL:${product_type},ascend610Lite>:${ASCENDC_SRC_REG_BASE_FILES};${ASCENDC_SRC_REUSE_MEM_BASE_FILES}>
        ${ASCENDC_TOOLS_ROOT_DIR}/cpudebug/model/cpulib/model/pv_factory_base.cpp
        ${ASCENDC_TOOLS_ROOT_DIR}/cpudebug/model/cpulib/model/model_factory_mask.cpp
        ${LOCAL_DIR}/common/dlog_stub.cpp
        $<$<STREQUAL:${product_type},ascend910>:${ASCENDC_TOOLS_ROOT_DIR}/cpudebug/model/cpulib/model/tik_pv_factory.cpp;${LOCAL_DIR}/common/tik_pv_wrapper.cpp;${LOCAL_DIR}/common/alog_stub.cpp>
        $<$<STREQUAL:${product_type},ascend610>:${ASCENDC_TOOLS_ROOT_DIR}/cpudebug/model/cpulib/model/tik_pv_factory.cpp;${LOCAL_DIR}/common/tik_pv_wrapper.cpp;${LOCAL_DIR}/common/alog_stub.cpp>
        $<$<STREQUAL:${product_type},ascend310p>:${ASCENDC_TOOLS_ROOT_DIR}/cpudebug/model/cpulib/model/tik_pv_factory.cpp;${LOCAL_DIR}/common/tik_pv_wrapper.cpp;${LOCAL_DIR}/common/alog_stub.cpp>
        $<$<STREQUAL:${product_type},ascend910B1_AIC>:${ASCENDC_TOOLS_ROOT_DIR}/cpudebug/model/cpulib/model/k3_pv_factory.cpp;${LOCAL_DIR}/common/k3_pvwrap.cpp>
        $<$<STREQUAL:${product_type},ascend910B1_AIV>:${ASCENDC_TOOLS_ROOT_DIR}/cpudebug/model/cpulib/model/k3_pv_factory.cpp;${LOCAL_DIR}/common/k3_pvwrap.cpp>
        $<$<STREQUAL:${product_type},ascend310B1>:${ASCENDC_TOOLS_ROOT_DIR}/cpudebug/model/cpulib/model/ascend310B1_pv_factory.cpp;${LOCAL_DIR}/common/k3_pvwrap.cpp>
        $<$<STREQUAL:${product_type},ascend610Lite>:${ASCENDC_TOOLS_ROOT_DIR}/cpudebug/model/cpulib/model/ascend610Lite_pv_factory.cpp;${LOCAL_DIR}/common/k3_pvwrap.cpp>
        $<$<STREQUAL:${product_type},kirinx90>:${ASCENDC_TOOLS_ROOT_DIR}/cpudebug/model/cpulib/model/kirin_pv_factory.cpp;${LOCAL_DIR}/common/k3_pvwrap.cpp>
    )

    add_dependencies(tikicpulib_utest_${product_type} prepare_target_ut mockcpp_static)

    # add soc version flags
    if(${product_type} STREQUAL "ascend910")
        target_compile_definitions(tikicpulib_utest_${product_type} PRIVATE
        UT_TEST
        __CCE_AICORE__=100
        __NPU_ARCH__=1001
        __DAV_C100__
        __UT_CHIP_VER__=910
    )
    elseif(${product_type} STREQUAL "ascend610")
        target_compile_definitions(tikicpulib_utest_${product_type} PRIVATE
            UT_TEST
            __CCE_AICORE__=200
            __NPU_ARCH__=2002
            __DAV_M200__
            __UT_CHIP_VER__=610
        )
    elseif(${product_type} STREQUAL "ascend310p")
        target_compile_definitions(tikicpulib_utest_${product_type} PRIVATE
            UT_TEST
            __CCE_AICORE__=200
            __NPU_ARCH__=2002
            __DAV_M200__
            __UT_CHIP_VER__=710
        )
    elseif(${product_type} STREQUAL "ascend910B1_AIC")
        target_compile_definitions(tikicpulib_utest_${product_type} PRIVATE
            UT_TEST
            __CCE_AICORE__=220
            __NPU_ARCH__=2201
            __DAV_C220__
            __DAV_C220_CUBE__
            __DAV_CUBE__
        )
    elseif(${product_type} STREQUAL "ascend910B1_AIV")
        target_compile_definitions(tikicpulib_utest_${product_type} PRIVATE
            UT_TEST
            __CCE_AICORE__=220
            __NPU_ARCH__=2201
            __DAV_C220__
            __DAV_C220_VEC__
            __DAV_VEC__
        )
    elseif(${product_type} STREQUAL "ascend310B1")
        target_compile_definitions(tikicpulib_utest_${product_type} PRIVATE
            UT_TEST
            __CCE_AICORE__=300
            __NPU_ARCH__=3002
            __DAV_M300__
            __UT_CHIP_VER__=300
        )
    elseif(${product_type} STREQUAL "ascend610Lite")
        target_compile_definitions(tikicpulib_utest_${product_type} PRIVATE
            UT_TEST
            __CCE_AICORE__=310
            __DAV_M310__
            __NPU_ARCH__=3102
            __UT_CHIP_VER__=310
        )
    elseif(${product_type} STREQUAL "kirinx90")
        target_compile_definitions(tikicpulib_utest_${product_type} PRIVATE
            UT_TEST
            __NPU_ARCH__=3003
            __CCE_AICORE__=300
            __DAV_L300__
            __UT_CHIP_VER__=300
        )
    endif()

    target_compile_definitions(tikicpulib_utest_${product_type} PRIVATE ASCENDC_CPU_DEBUG=1)

    target_include_directories(tikicpulib_utest_${product_type} PRIVATE
        ${TIKICPULIB_TEST_HEADER_FILES}
        ${ASCENDC_SYS_DIR}/pkg_inc/base/
        ${ASCENDC_SYS_DIR}/include/base/
        mmpa_headers
        slog_headers
    )

    target_compile_options(tikicpulib_utest_${product_type} PRIVATE
        -g
        -fno-access-control
        -Werror
        -Wno-unused-function
    )

    target_link_libraries(tikicpulib_utest_${product_type} PRIVATE
        $<BUILD_INTERFACE:intf_llt_pub>
        $<BUILD_INTERFACE:mmpa_headers>
        -Wl,--no-as-needed
        c_sec
        mmpa
        error_manager
        dl
        -Wl,--as-needed
    )

    run_llt_test(
        TARGET tikicpulib_utest_${product_type}
        TASK_NUM 1
    )
endforeach()

# ###################################opbuild ut#################################
add_library(ops_utest SHARED ${LOCAL_DIR}/testcase/opbuild/test_ops.cpp)

target_include_directories(ops_utest PRIVATE
    ${ASCENDC_SYS_DIR}/include
    ${ASCENDC_TEST_HEADER_FILES}
    ${ASCENDC_SYS_DIR}/pkg_inc/base/
    ${ASCENDC_SYS_DIR}/include/base/
    ${ASCENDC_TOOLS_ROOT_DIR}/utils/opbuild/common/
    ${ASCEND_HOME_PATH}/tools/msopgen/template/custom_operator_sample/DSL/Onnx/metadef/inc
    mmpa_headers
    slog_headers
)

target_link_directories(ops_utest PRIVATE
    ${ASCEND_DEP_LIB_DIR}
)

target_link_libraries(ops_utest PRIVATE
    -Wl,--no-as-needed
    c_sec graph graph_base register
    -Wl,--as-needed
)

add_custom_target(utest_env
    COMMAND echo "export OPS_DSO_FILE_PATH=$<TARGET_FILE:ops_utest>" > ${CMAKE_CURRENT_BINARY_DIR}/opbuild_env.sh
    COMMAND echo "export OPS_SRC_FILE_PATH=${LOCAL_DIR}/testcase/opbuild" >> ${CMAKE_CURRENT_BINARY_DIR}/opbuild_env.sh
)

add_executable(asctools_utest_opbuild
    ${LOCAL_DIR}/main.cpp
    ${LOCAL_DIR}/testcase/opbuild/test_opbuild.cpp
    ${ASCENDC_TOOLS_ROOT_DIR}/utils/opbuild/op_build.cpp
    ${ASCENDC_TOOLS_ROOT_DIR}/utils/opbuild/op_build_params.cpp
    ${ASCENDC_TOOLS_ROOT_DIR}/utils/opbuild/op_generator.cpp
    ${ASCENDC_TOOLS_ROOT_DIR}/utils/opbuild/op_generator_factory.cpp
    ${ASCENDC_TOOLS_ROOT_DIR}/utils/opbuild/op_cfg_generator.cpp
    ${ASCENDC_TOOLS_ROOT_DIR}/utils/opbuild/op_proto_generator.cpp
    ${ASCENDC_TOOLS_ROOT_DIR}/utils/opbuild/op_custom_registry_generator.cpp
    ${ASCENDC_TOOLS_ROOT_DIR}/utils/opbuild/op_aclnn_generator.cpp
    ${ASCENDC_TOOLS_ROOT_DIR}/utils/opbuild/op_aclnn_fallback_generator.cpp
)

add_dependencies(asctools_utest_opbuild ops_utest utest_env)

target_compile_definitions(asctools_utest_opbuild PRIVATE
    UT_TEST
)

target_compile_options(asctools_utest_opbuild PRIVATE
    -g
    -Werror
    -Wno-unused-function
)

target_include_directories(asctools_utest_opbuild PRIVATE
    ${ASCENDC_TOOLS_ROOT_DIR}/utils/opbuild
    ${ASCENDC_TOOLS_ROOT_DIR}/utils/opbuild/common/
    ${ASCENDC_TEST_HEADER_FILES}
    ${ASCENDC_SYS_DIR}/pkg_inc/base/
    ${ASCENDC_SYS_DIR}/include/base/
    $<$<BOOL:${ENABLE_TEST}>:${ASCENDC_SYS_DIR}/include/experiment/>
    ${ASCENDC_SYS_DIR}/include
    mmpa_headers
    slog_headers
    ${ASCEND_HOME_PATH}/tools/msopgen/template/custom_operator_sample/DSL/Onnx/metadef/inc
)

target_link_directories(asctools_utest_opbuild PRIVATE
    ${ASCEND_DEP_LIB_DIR}
)

target_link_libraries(asctools_utest_opbuild PRIVATE
    $<BUILD_INTERFACE:intf_llt_pub>
    -Wl,--no-as-needed
    c_sec graph graph_base register dl
    -Wl,--as-needed
)

run_llt_test(
    TARGET asctools_utest_opbuild
    ENV_FILE ${CMAKE_CURRENT_BINARY_DIR}/opbuild_env.sh
    TASK_NUM 1
)
