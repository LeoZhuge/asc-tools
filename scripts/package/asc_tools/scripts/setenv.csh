#!/usr/bin/env csh
# This program is free software, you can redistribute it and/or modify it.
# Copyright (c) 2025 Huawei Technologies Co., Ltd.
# This file is a part of the CANN Open Software.
# Licensed under CANN Open Software License Agreement Version 2.0 (the "License").
# Please refer to the License for details. You may not use this file except in compliance with the License.
# THIS SOFTWARE IS PROVIDED ON AN "AS IS" BASIS, WITHOUT WARRANTIES OF ANY KIND, EITHER EXPRESS OR IMPLIED,
# INCLUDING BUT NOT LIMITED TO NON-INFRINGEMENT, MERCHANTABILITY, OR FITNESS FOR A PARTICULAR PURPOSE.
# See LICENSE in the root of the software repository for the full text of the License.

set PACKAGE=asc_tools

if ( "-${argv}" != "-" ) then
    set CUR_FILE=${argv}
else
    set CUR_FILE=`readlink -f $0`
endif
set CUR_DIR=`dirname ${CUR_FILE}`
set version_dir=`cat "$CUR_DIR/../version.info" | grep "version_dir" | cut -d"=" -f2`
if ( "-$version_dir" == "-" ) then
    set INSTALL_DIR=`realpath ${CUR_DIR}/../..`
else
    set INSTALL_DIR=`realpath ${CUR_DIR}/../../../latest`
endif

set toolchain_path="${INSTALL_DIR}/${PACKAGE}"
if ( -d ${toolchain_path} ) then
    csh_prepend_env(TOOLCHAIN_HOME, ${toolchain_path})
endif

set lib_path="${INSTALL_DIR}/${PACKAGE}/python/site-packages/"
if (-d ${lib_path}) then
    csh_prepend_env(PYTHONPATH, ${lib_path})
endif

set op_tools_path="${INSTALL_DIR}/${PACKAGE}/python/site-packages/bin/"
if (-d ${op_tools_path}) then
    csh_prepend_env(PATH, ${op_tools_path})
endif

set msprof_path="${INSTALL_DIR}/${PACKAGE}/tools/profiler/bin/"
if (-d ${msprof_path}) then
    csh_prepend_env(PATH, ${msprof_path})
endif

set ascend_ml_path="${INSTALL_DIR}/${PACKAGE}/tools/aml/lib64"
if (-d ${ascend_ml_path}) then
    csh_prepend_env(LD_LIBRARY_PATH, ${ascend_ml_path}:${ascend_ml_path}/plugin)
endif

set asys_path="${INSTALL_DIR}/${PACKAGE}/tools/ascend_system_advisor/asys"
if (-d ${asys_path}) then
    csh_prepend_env(PATH, ${asys_path})
endif

set ccec_compiler_path="${INSTALL_DIR}/${PACKAGE}/tools/ccec_compiler/bin"
if (-d ${ccec_compiler_path}) then
    csh_prepend_env(PATH, ${ccec_compiler_path})
endif

set msobjdump_path="${INSTALL_DIR}/${PACKAGE}/tools/msobjdump/"
if (-d ${msobjdump_path}) then
    csh_prepend_env(PATH, ${msobjdump_path})
endif

set show_kernel_debug_data_tool_path="${INSTALL_DIR}/${PACKAGE}/tools/show_kernel_debug_data/"
if (-d ${show_kernel_debug_data_tool_path}) then
    csh_prepend_env(PATH, ${show_kernel_debug_data_tool_path})
endif