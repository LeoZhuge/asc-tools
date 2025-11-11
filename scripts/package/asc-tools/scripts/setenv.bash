#!/bin/bash
# This program is free software, you can redistribute it and/or modify it.
# Copyright (c) 2025 Huawei Technologies Co., Ltd.
# This file is a part of the CANN Open Software.
# Licensed under CANN Open Software License Agreement Version 2.0 (the "License").
# Please refer to the License for details. You may not use this file except in compliance with the License.
# THIS SOFTWARE IS PROVIDED ON AN "AS IS" BASIS, WITHOUT WARRANTIES OF ANY KIND, EITHER EXPRESS OR IMPLIED,
# INCLUDING BUT NOT LIMITED TO NON-INFRINGEMENT, MERCHANTABILITY, OR FITNESS FOR A PARTICULAR PURPOSE.
# See LICENSE in the root of the software repository for the full text of the License.
PACKAGE=asc-tools
CUR_DIR=`dirname ${BASH_SOURCE[0]}`

# shell_include("build/release/scripts/package/setenv_common.bash")

version_dir=`cat "$CUR_DIR/../version.info" | grep "version_dir" | cut -d"=" -f2`
if [ -z "$version_dir" ]; then
    INSTALL_DIR=`realpath ${CUR_DIR}/../..`
else
    INSTALL_DIR=`realpath ${CUR_DIR}/../../../latest`
fi

toolchain_path="${INSTALL_DIR}/${PACKAGE}"
if [ -d ${toolchain_path} ]; then
    prepend_env TOOLCHAIN_HOME "$toolchain_path"
fi

lib_path="${INSTALL_DIR}/${PACKAGE}/python/site-packages/"
if [ -d ${lib_path} ]; then
    prepend_env PYTHONPATH "$lib_path"
fi

op_tools_path="${INSTALL_DIR}/${PACKAGE}/python/site-packages/bin/"
if [ -d ${op_tools_path} ]; then
    prepend_env PATH "$op_tools_path"
fi

msprof_path="${INSTALL_DIR}/${PACKAGE}/tools/profiler/bin/"
if [ -d ${msprof_path} ]; then
    prepend_env PATH "$msprof_path"
fi

ascend_ml_library_path="${INSTALL_DIR}/${PACKAGE}/tools/aml/lib64"
if [ -d ${ascend_ml_library_path} ]; then
    prepend_env LD_LIBRARY_PATH "${ascend_ml_library_path}:${ascend_ml_library_path}/plugin"
fi

asys_path="${INSTALL_DIR}/${PACKAGE}/tools/ascend_system_advisor/asys"
if [ -d ${asys_path} ]; then
    prepend_env PATH "$asys_path"
fi

ccec_compiler_path="${INSTALL_DIR}/${PACKAGE}/tools/ccec_compiler/bin"
if [ -d ${ccec_compiler_path} ]; then
    prepend_env PATH "$ccec_compiler_path"
fi

ascc_path="${INSTALL_DIR}/${PACKAGE}/tools/ascc"
if [ -d ${ascc_path} ]; then
    prepend_env PATH "$ascc_path"
fi

profiler_lib_path="${INSTALL_DIR}/${PACKAGE}/tools/profiler/lib64"
if [ -d ${profiler_lib_path} ]; then
    prepend_env LD_LIBRARY_PATH "${profiler_lib_path}:${profiler_lib_path}/plugin"
fi

msobjdump_path="${INSTALL_DIR}/${PACKAGE}/tools/msobjdump/"
if [ -d ${msobjdump_path} ]; then
    prepend_env PATH "$msobjdump_path"
fi

show_kernel_debug_data_tool_path="${INSTALL_DIR}/${PACKAGE}/tools/show_kernel_debug_data/"
if [ -d ${show_kernel_debug_data_tool_path} ]; then
    prepend_env PATH "$show_kernel_debug_data_tool_path"
fi

asc-tools_lib_path="${INSTALL_DIR}/${PACKAGE}/tools/adump/lib64/"
if [ -d ${asc-tools_lib_path} ]; then
    prepend_env LD_LIBRARY_PATH "$asc-tools_lib_path"
fi