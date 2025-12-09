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
project(msopgen)

if(BUILD_OPEN_PROJECT)
    set(MSOPGEN_BUILD_PATH ${CMAKE_CURRENT_SOURCE_DIR}/util)
    set(MSOPGEN_WHEEL_OUT ${MSOPGEN_BUILD_PATH}/build)
    set(MSOPGEN_WHEEL_IMAGE op_gen-0.1-py3-none-any.whl)
    set(MAKESELF_PATH ${CMAKE_CURRENT_SOURCE_DIR}/op_project_templates/ascendc/customize/cmake/util/makeself)

    add_custom_target(${MSOPGEN_WHEEL_IMAGE} ALL
        COMMAND mkdir -p ${MAKESELF_PATH}
        COMMAND rm -rf ${MSOPGEN_WHEEL_OUT}
        COMMAND cd ${MSOPGEN_BUILD_PATH} && ./build_whl.sh ${HI_PYTHON}
        COMMAND ${CMAKE_COMMAND} -E copy ${MSOPGEN_WHEEL_OUT}/${MSOPGEN_WHEEL_IMAGE} ${CMAKE_CURRENT_BINARY_DIR}
        COMMAND ${CMAKE_COMMAND} -E copy ${CANN_3RD_LIB_PATH}/makeself/COPYING ${MAKESELF_PATH}
        COMMAND ${CMAKE_COMMAND} -E copy ${CANN_3RD_LIB_PATH}/makeself/Makefile ${MAKESELF_PATH}
        COMMAND ${CMAKE_COMMAND} -E copy ${CANN_3RD_LIB_PATH}/makeself/makeself.1 ${MAKESELF_PATH}
        COMMAND ${CMAKE_COMMAND} -E copy ${CANN_3RD_LIB_PATH}/makeself/*.sh ${MAKESELF_PATH}
        COMMAND ${CMAKE_COMMAND} -E copy ${CANN_3RD_LIB_PATH}/makeself/README.md ${MAKESELF_PATH}
        COMMAND ${CMAKE_COMMAND} -E copy ${CANN_3RD_LIB_PATH}/makeself/VERSION ${MAKESELF_PATH}
        COMMAND rm -rf ${MSOPGEN_WHEEL_OUT}
        COMMAND echo "${MSOPGEN_WHEEL_IMAGE} is ok!"
    )

    install(DIRECTORY ${CMAKE_CURRENT_SOURCE_DIR}/op_project_templates
        OPTIONAL DESTINATION tools/
        FILE_PERMISSIONS OWNER_READ OWNER_WRITE GROUP_READ WORLD_READ
        DIRECTORY_PERMISSIONS OWNER_READ OWNER_WRITE OWNER_EXECUTE GROUP_READ GROUP_EXECUTE WORLD_READ WORLD_EXECUTE
    )

    install(FILES ${CMAKE_CURRENT_BINARY_DIR}/${MSOPGEN_WHEEL_IMAGE}
        OPTIONAL DESTINATION tools/
        PERMISSIONS OWNER_READ OWNER_EXECUTE GROUP_READ GROUP_EXECUTE
    )

    set(GEN_IR_XLSX_PATH ${CMAKE_CURRENT_SOURCE_DIR}/msopgen/template)
    add_custom_target(operator_gen_ir_xlsx ALL
        COMMAND mkdir -p ${GEN_IR_XLSX_PATH}
        COMMAND ${CMAKE_COMMAND} -E copy ${CMAKE_CURRENT_SOURCE_DIR}/op_gen/xlsx_template/Ascend_IR_Template.xlsx ${GEN_IR_XLSX_PATH}
    )
    install(DIRECTORY ${CMAKE_CURRENT_SOURCE_DIR}/msopgen
        OPTIONAL DESTINATION tools/
        FILE_PERMISSIONS OWNER_READ OWNER_WRITE GROUP_READ WORLD_READ
        DIRECTORY_PERMISSIONS OWNER_READ OWNER_WRITE OWNER_EXECUTE GROUP_READ GROUP_EXECUTE WORLD_READ WORLD_EXECUTE
    )

endif()
