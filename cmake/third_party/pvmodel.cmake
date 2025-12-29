# ----------------------------------------------------------------------------------------------------------
# Copyright (c) 2025 Huawei Technologies Co., Ltd.
# This program is free software, you can redistribute it and/or modify it under the terms and conditions of
# CANN Open Software License Agreement Version 2.0 (the "License").
# Please refer to the License for details. You may not use this file except in compliance with the License.
# THIS SOFTWARE IS PROVIDED ON AN "AS IS" BASIS, WITHOUT WARRANTIES OF ANY KIND, EITHER EXPRESS OR IMPLIED,
# INCLUDING BUT NOT LIMITED TO NON-INFRINGEMENT, MERCHANTABILITY, OR FITNESS FOR A PARTICULAR PURPOSE.
# See LICENSE in the root of the software repository for the full text of the License.
# ----------------------------------------------------------------------------------------------------------

set(KIRIN_DOWNLOAD_SIM_PKG OFF)
if(pvmodel_ascend910_FOUND)
    message(STATUS "pvmodel found in ${PVMODEL_PATH}")
else()
    set(PVMODEL_NAME "pvmodel")
    file(GLOB SIMULATOR_PKG
        LIST_DIRECTORIES True
        ${SIMULATOR_LIB_PATH}/simulator*.tar.gz
    )

    if(NOT EXISTS ${SIMULATOR_PKG})
        set(SIMULATOR_FILE simulator_8.5.0_linux-${CMAKE_SYSTEM_PROCESSOR}.tar.gz)
        set(SIMULATOR_VERSION 8.5.0.alpha001)

        set(SIMULATOR_URL "https://mirrors.huaweicloud.com/artifactory/cann-run/${SIMULATOR_VERSION}/inner/${CMAKE_SYSTEM_PROCESSOR}/${SIMULATOR_FILE}")
        message(STATUS "Pvmodel pkg not found in ${SIMULATOR_PKG}, downloading pvmodel from ${SIMULATOR_URL}")
        set(KIRIN_DOWNLOAD_SIM_PKG ON)
    else()
        set(SIMULATOR_URL ${SIMULATOR_PKG})
        message(STATUS "for kirin simulator, no condition for download,skip")
        set(KIRIN_DOWNLOAD_SIM_PKG OFF)
    endif()

    set(SIMULATOR_DIR ${SIMULATOR_LIB_PATH}/${SIMULATOR_FILE})
    include(FetchContent)
    FetchContent_Declare(
        ${PVMODEL_NAME}
        URL ${SIMULATOR_URL}
        TLS_VERIFY FALSE
        DOWNLOAD_DIR ${SIMULATOR_LIB_PATH}
        SOURCE_DIR ${PVMODEL_PATH}
    )
    FetchContent_MakeAvailable(${PVMODEL_NAME})

    file(GLOB SIMULATOR_PKG_KIRIN
        LIST_DIRECTORIES True
        ${SIMULATOR_LIB_PATH}/kirin_simulator_binary.tar.gz
    )

    if(KIRIN_DOWNLOAD_SIM_PKG OR EXISTS ${SIMULATOR_PKG_KIRIN})
        set(KIRIN_BUILD_CPU_DEBUG ON)
        if(NOT EXISTS ${SIMULATOR_PKG_KIRIN})
            set(SIMULATOR_KIRIN_URL "https://kiri-obs.obs.cn-north-4.myhuaweicloud.com/kirin_simulator_binary.tar.gz")
            message(STATUS "downloading kirin pvmodel from ${SIMULATOR_KIRIN_URL}")
        else()
            set(SIMULATOR_KIRIN_URL ${SIMULATOR_PKG_KIRIN})
        endif()
        set(PVMODEL_PATH_KIRIN ${PVMODEL_PATH}_kirin)
        execute_process(
            COMMAND mkdir -p ${PVMODEL_PATH_KIRIN}
        )
        include(FetchContent)
        set(PVMODEL_KIRIN_NAME "pvmodel-kirin")
        FetchContent_Declare(
            ${PVMODEL_KIRIN_NAME}
            URL ${SIMULATOR_KIRIN_URL}
            TLS_VERIFY FALSE
            DOWNLOAD_DIR ${SIMULATOR_LIB_PATH}
            SOURCE_DIR ${PVMODEL_PATH_KIRIN}
        )
        FetchContent_MakeAvailable(${PVMODEL_KIRIN_NAME})
        execute_process(
            COMMAND mkdir -p ${PVMODEL_PATH}/include/model_kirinx90/model_wrapper/k3
            COMMAND mkdir -p ${PVMODEL_PATH}/lib64/KirinX90/lib
            COMMAND cp ${PVMODEL_PATH_KIRIN}/include/model_kirinx90/model_wrapper/k3/k3_pvwrap.h ${PVMODEL_PATH}/include/model_kirinx90/model_wrapper/k3
            COMMAND cp ${PVMODEL_PATH_KIRIN}/lib64/kirinx90/lib/libmodel_itf.so ${PVMODEL_PATH}/lib64/KirinX90/lib
            COMMAND cp ${PVMODEL_PATH_KIRIN}/lib64/kirinx90/lib/libpem_davinci.so ${PVMODEL_PATH}/lib64/KirinX90/lib
            COMMAND cp ${PVMODEL_PATH_KIRIN}/lib64/kirinx90/lib/libruntime_camodel.so ${PVMODEL_PATH}/lib64/KirinX90/lib

            COMMAND mkdir -p ${PVMODEL_PATH}/include/model_kirin9030/model_wrapper/k3
            COMMAND mkdir -p ${PVMODEL_PATH}/lib64/Kirin9030/lib
            COMMAND cp ${PVMODEL_PATH_KIRIN}/include/model_kirin9030/model_wrapper/k3/k3_pvwrap.h ${PVMODEL_PATH}/include/model_kirin9030/model_wrapper/k3
            COMMAND cp ${PVMODEL_PATH_KIRIN}/lib64/kirin9030/lib/libmodel_itf.so ${PVMODEL_PATH}/lib64/Kirin9030/lib
            COMMAND cp ${PVMODEL_PATH_KIRIN}/lib64/kirin9030/lib/libpem_davinci.so ${PVMODEL_PATH}/lib64/Kirin9030/lib
            COMMAND cp ${PVMODEL_PATH_KIRIN}/lib64/kirin9030/lib/libruntime_camodel.so ${PVMODEL_PATH}/lib64/Kirin9030/lib
            RESULT_VARIABLE kirin_cmd_res
        )
        execute_process(
            COMMAND rm -rf ${PVMODEL_PATH_KIRIN}
        )
        message("kirin simulator copy res ${kirin_cmd_res}")
    endif()

    find_package(pvmodel MODULE REQUIRED)
    if (NOT pvmodel_ascend910_FOUND)
        message(FATAL_ERROR "pvmodel not found, please check if the simulator is complete.")
    endif()
endif()

if (NOT ENABLE_TAR)
    install(DIRECTORY ${PVMODEL_PATH}
        DESTINATION tools
    )
endif()