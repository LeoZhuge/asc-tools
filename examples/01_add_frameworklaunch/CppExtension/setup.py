#!/usr/bin/python3
# coding=utf-8
# ----------------------------------------------------------------------------------------------------------
# Copyright (c) 2025 Huawei Technologies Co., Ltd.
# This program is free software, you can redistribute it and/or modify it under the terms and conditions of
# CANN Open Software License Agreement Version 2.0 (the "License").
# Please refer to the License for details. You may not use this file except in compliance with the License.
# THIS SOFTWARE IS PROVIDED ON AN "AS IS" BASIS, WITHOUT WARRANTIES OF ANY KIND, EITHER EXPRESS OR IMPLIED,
# INCLUDING BUT NOT LIMITED TO NON-INFRINGEMENT, MERCHANTABILITY, OR FITNESS FOR A PARTICULAR PURPOSE.
# See LICENSE in the root of the software repository for the full text of the License.
# ----------------------------------------------------------------------------------------------------------

import os
import subprocess
from setuptools import setup, find_packages
from torch.utils.cpp_extension import BuildExtension, CppExtension

# 获取 CANN 安装路径
def get_ascend_path():
    ascend_path = os.environ.get('ASCEND_HOME_DIR') or \
                  os.environ.get('ASCEND_TOOLKIT_HOME') or \
                  os.environ.get('ASCEND_INSTALL_PATH')
    
    if ascend_path:
        return ascend_path
    
    # 默认路径
    home_path = os.path.expanduser("~/Ascend/ascend-toolkit/latest")
    if os.path.exists(home_path):
        return home_path
    
    default_path = "/usr/local/Ascend/ascend-toolkit/latest"
    if os.path.exists(default_path):
        return default_path
    
    raise RuntimeError("Cannot find ASCEND installation path. "
                       "Please set ASCEND_HOME_DIR environment variable.")

ASCEND_PATH = get_ascend_path()
print(f"[INFO] Using CANN path: {ASCEND_PATH}")

# 获取 ASCEND_OPP_PATH
def get_opp_path():
    opp_path = os.environ.get('ASCEND_OPP_PATH')
    if opp_path:
        return opp_path
    
    # 默认使用 CANN 路径下的 opp
    default_opp = os.path.join(ASCEND_PATH, 'opp')
    if os.path.exists(default_opp):
        return default_opp
    
    raise RuntimeError("Cannot find ASCEND_OPP_PATH. "
                       "Please set ASCEND_OPP_PATH environment variable.")

ASCEND_OPP_PATH = get_opp_path()
print(f"[INFO] Using OPP path: {ASCEND_OPP_PATH}")

# CANN 相关路径
include_dirs = [
    f"{ASCEND_PATH}/include",
    f"{ASCEND_PATH}/include/aclnn",
    f"{ASCEND_PATH}/opp/built-in/op/op_impl/ai_core/tbe/op_api",
]

library_dirs = [
    f"{ASCEND_PATH}/lib64",
    f"{ASCEND_OPP_PATH}/vendors/customize/op_api/lib",  # 🔧 修复：添加自定义算子库路径
]

libraries = [
    'ascendcl',
    'acl_op',
    'nnopbase',
]

# 额外编译参数
extra_compile_args = [
    '-std=c++17',
    '-D_GLIBCXXXX_USE_CXX11_ABI=0',
    '-fPIC',
]

# 宏定义
define_macros = [
    ('NDEBUG', '1'),
]

setup(
    name='npu_custom_ops',
    version='1.0.0',
    description='Custom NPU operators using cpp_extension',
    ext_modules=[
        CppExtension(
            name='npu_custom_ops',
            sources=['add_custom_op.cpp'],
            include_dirs=include_dirs,
            library_dirs=library_dirs,
            libraries=libraries,
            extra_compile_args=extra_compile_args,
            define_macros=define_macros,
        )
    ],
    cmdclass={
        'build_ext': BuildExtension.with_options(use_ninja=False)
    },
    zip_safe=False,
)
