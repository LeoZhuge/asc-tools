# ----------------------------------------------------------------------------------------------------------
# Copyright (c) 2025 Huawei Technologies Co., Ltd.
# This program is free software, you can redistribute it and/or modify it under the terms and conditions of
# CANN Open Software License Agreement Version 2.0 (the "License").
# Please refer to the License for details. You may not use this file except in compliance with the License.
# THIS SOFTWARE IS PROVIDED ON AN "AS IS" BASIS, WITHOUT WARRANTIES OF ANY KIND, EITHER EXPRESS OR IMPLIED,
# INCLUDING BUT NOT LIMITED TO NON-INFRINGEMENT, MERCHANTABILITY, OR FITNESS FOR A PARTICULAR PURPOSE.
# See LICENSE in the root of the software repository for the full text of the License.
# ----------------------------------------------------------------------------------------------------------

if(pvmodel_FOUND AND NOT FORCE_REBUILD_CANN_3RD)
    message(STATUS "pvmodel found in ${PVMODEL_PATH}")
else()
    file(GLOB SIMULATOR_PKG
        LIST_DIRECTORIES True
        ${SIMULATOR_LIB_PATH}/simulator*.tar.gz
    )

    if(NOT EXISTS ${SIMULATOR_PKG})
        set(SIMULATOR_FILE simulator_8.5.0.alpha001_linux-${CMAKE_SYSTEM_PROCESSOR}.tar.gz)
        set(SIMULATOR_DIR ${SIMULATOR_LIB_PATH}/${SIMULATOR_FILE})
        set(SIMULATOR_VERSION 8.5.0.alpha001)
        execute_process(COMMAND rm -rf ${SIMULATOR_DIR})

        set(SIMULATOR_URL "https://mirrors.huaweicloud.com/artifactory/cann-run/${SIMULATOR_VERSION}/inner/${CMAKE_SYSTEM_PROCESSOR}/${SIMULATOR_FILE}")
        message(STATUS "Pvmodel pkg not found in ${SIMULATOR_PKG}, downloading pvmodel from ${SIMULATOR_URL}")
        file(DOWNLOAD
            ${SIMULATOR_URL}
            ${SIMULATOR_DIR}
            SHOW_PROGRESS
        )
        set(SIMULATOR_PKG ${SIMULATOR_DIR})
    endif()

    execute_process(
        COMMAND mkdir -p ${PVMODEL_PATH}
    )
    execute_process(
        COMMAND chmod 755 -R ${PVMODEL_PATH}
        COMMAND tar -xf ${SIMULATOR_PKG} --overwrite --strip-components=1 -C ${PVMODEL_PATH}
    )
    find_package(pvmodel MODULE)
endif()

install(DIRECTORY ${PVMODEL_PATH}
    DESTINATION tools
)
