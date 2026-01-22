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
project(tools_third_party)

set(MSOPGEN_WHEEL_IMAGE msopgen-1.0.0-py3-none-any.whl)
set(MSOPST_WHEEL_IMAGE msopst-1.0.0-py3-none-any.whl)
set(MSOPGEN_LINK_SRC_PATH ${TOP_DIR}/mindstudio/msopgen)
set(MSOPGEN_LINK_DST_PATH ${TOP_DIR}/mindstudio/msot/msopgen)
set(PYTHON python3)
if(BUILD_WITH_INSTALLED_DEPENDENCY_CANN_PKG)
    if(NOT EXISTS msot/cmake/module/msopgen.cmake)
        include(FetchContent)
        FetchContent_Declare(
            third_party_msot
            GIT_REPOSITORY https://gitcode.com/Ascend/msot.git
            GIT_TAG        3bc33761478c28c0cb53303e3ccd9da5b6239975
            GIT_SHALLOW    TRUE
            GIT_SUBMODULES msopgen
            GIT_PROGRESS   TRUE
            SOURCE_DIR ${CMAKE_CURRENT_LIST_DIR}/msot
        )
        FetchContent_GetProperties(third_party_msot)
        if(NOT third_party_msot_POPULATED)
            FetchContent_Populate(third_party_msot)
        endif()
    endif()
    set(MSOPGEN_SRC_DIR ${CMAKE_CURRENT_LIST_DIR})
else()
    execute_process(
        COMMAND bash rm ${MSOPGEN_LINK_DST_PATH}
        COMMAND bash -c ln -sf ${MSOPGEN_LINK_SRC_PATH} ${MSOPGEN_LINK_DST_PATH}
    )
    set(MSOPGEN_SRC_DIR ${TOP_DIR}/mindstudio)
endif()

set(ROOT_DIR ${MSOPGEN_SRC_DIR}/msot)
include(${MSOPGEN_SRC_DIR}/msot/cmake/module/msopgen.cmake)

install(FILES ${CMAKE_INSTALL_PREFIX}/msopgen/${MSOPGEN_WHEEL_IMAGE}
    OPTIONAL DESTINATION tools/
    PERMISSIONS OWNER_READ OWNER_EXECUTE GROUP_READ GROUP_EXECUTE
)
install(FILES ${CMAKE_INSTALL_PREFIX}/msopgen/${MSOPST_WHEEL_IMAGE}
    OPTIONAL DESTINATION tools/
    PERMISSIONS OWNER_READ OWNER_EXECUTE GROUP_READ GROUP_EXECUTE
)