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
    install(DIRECTORY ${CMAKE_CURRENT_SOURCE_DIR}/op_project_templates
        OPTIONAL DESTINATION tools/
        FILE_PERMISSIONS OWNER_READ OWNER_WRITE GROUP_READ WORLD_READ
        DIRECTORY_PERMISSIONS OWNER_READ OWNER_WRITE OWNER_EXECUTE GROUP_READ GROUP_EXECUTE WORLD_READ WORLD_EXECUTE
    )

endif()
#这边下载源码git submodule下载, 然后在再调源码仓里的build.py，就生成whl包，安装到包里

find_package(Git REQUIRED)
if(NOT GIT_FOUND)
    message(FATAL_ERROR "Git is required to build the project!")
endif()

# 2. 定义子模块参数（按需修改）
set(SUBMODULE_NAME msopgen)# 子模块本地目录名
set(SUBMODULE_REPO git@gitcode.com:Ascend/msopgen.git)# 子模块仓库地址
set(SUBMODULE_PATH ${CMAKE_CURRENT_SOURCE_DIR}/${SUBMODULE_NAME})# 子模块本地路径
set(BUILD_PY_PATH ${SUBMODULE_PATH}/build.py)

if(NOT EXISTS ${SUBMODULE_PATH}/.git)
    # 执行 git submodule add
    execute_process(
        COMMAND ${GIT_EXECUTABLE} submodule add ${SUBMODULE_REPO} ${SUBMODULE_NAME}
        WORKING_DIRECTORY ${CMAKE_SOURCE_DIR}
        RESULT_VARIABLE add_result
        OUTPUT_VARIABLE add_output
    )
    if(NOT add_result EQUAL "0")
        message(FATAL_ERROR "Failed to add submodule ${SUBMODULE_NAME}: ${add_output}")
    endif()

    message(STATUS "Submodule ${SUBMODULE_NAME} added and initialized successfully!")
else()
    message(STATUS "Submodule ${SUBMODULE_NAME} already exists!")
endif()

execute_process(
    COMMAND ${PYTHON_EXECUTABLE} ${BUILD_PY_PATH}  # 执行 build.py
    WORKING_DIRECTORY ${SUBMODULE_PATH}  # 适配脚本内的相对路径
    RESULT_VARIABLE build_py_result
    OUTPUT_VARIABLE build_py_output
    ERROR_VARIABLE build_py_error
)

# 检查 build.py 执行结果
if(NOT build_py_result EQUAL 0)
    message(FATAL_ERROR "Failed to run build.py! \nOutput: ${build_py_output} \nError: ${build_py_error}")
else()
    message(STATUS "build.py executed successfully! Output: ${build_py_output}")
endif()


# 后续使用
# include_directories(${SUBMODULE_PATH}/include)  # 假设头文件输出到 include 目录
# link_directories(${SUBMODULE_PATH}/lib)         # 假设库文件输出到 lib 目录

# add_executable(main src/main.cpp)
# target_link_libraries(main PRIVATE msopgen_lib)  # 链接 build.py 生成的库


