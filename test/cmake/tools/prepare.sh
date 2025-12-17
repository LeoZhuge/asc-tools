#!/bin/bash
# ----------------------------------------------------------------------------------------------------------
# Copyright (c) 2025 Huawei Technologies Co., Ltd.
# This program is free software, you can redistribute it and/or modify it under the terms and conditions of
# CANN Open Software License Agreement Version 2.0 (the "License").
# Please refer to the License for details. You may not use this file except in compliance with the License.
# THIS SOFTWARE IS PROVIDED ON AN "AS IS" BASIS, WITHOUT WARRANTIES OF ANY KIND, EITHER EXPRESS OR IMPLIED,
# INCLUDING BUT NOT LIMITED TO NON-INFRINGEMENT, MERCHANTABILITY, OR FITNESS FOR A PARTICULAR PURPOSE.
# See LICENSE in the root of the software repository for the full text of the License.
# ----------------------------------------------------------------------------------------------------------

# set -e
gen_stub_path=$1
tikcpulib_path=$2

echo "[AscendC] Generate stub_fun.h start"
echo ${tikcpulib_path}
echo ${gen_stub_path}
mkdir -p ${gen_stub_path}

rm -f ${gen_stub_path}/stub_fun.h
rm -f ${gen_stub_path}/intri_fun.cpp
rm -f ${gen_stub_path}/intri_fmt.cpp

touch ${gen_stub_path}/stub_fun.h
touch ${gen_stub_path}/intri_fun.cpp
touch ${gen_stub_path}/intri_fmt.cpp

python3 ${tikcpulib_path}/write_stub.py ${tikcpulib_path}/cce_intri.json ${gen_stub_path}/stub_fun.h "AscendC"
python3 ${tikcpulib_path}/reg_funs_gen.py ${gen_stub_path}/stub_fun.h ${gen_stub_path}/intri_fun.cpp ${gen_stub_path}/intri_fmt.cpp

echo "[AscendC] stub_fun.h / intri_fun.cpp / intri_fmt.cpp generated ."