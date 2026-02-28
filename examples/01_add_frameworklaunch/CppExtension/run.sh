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

set -e

# 设置 NPU driver 库路径
export LD_LIBRARY_PATH=/usr/local/Ascend/driver/lib64:/usr/local/Ascend/driver/lib64/common:/usr/local/Ascend/driver/lib64/driver:$LD_LIBRARY_PATH

CURRENT_DIR=$(
    cd $(dirname ${BASH_SOURCE:-$0})
    pwd
)

# 设置 CANN 环境变量
if [ ! $ASCEND_HOME_DIR ]; then
    if [ -d "$HOME/Ascend/ascend-toolkit/latest" ]; then
        export ASCEND_HOME_DIR=$HOME/Ascend/ascend-toolkit/latest
    else
        export ASCEND_HOME_DIR=/usr/local/Ascend/ascend-toolkit/latest
    fi
fi

set +e
source $ASCEND_HOME_DIR/bin/setenv.bash
set -e

# 设置自定义算子库路径
export LD_LIBRARY_PATH=$ASCEND_OPP_PATH/vendors/customize/op_api/lib/:$LD_LIBRARY_PATH

echo "============================================"
echo "[INFO] CppExtension 方式运行 AddCustom 算子"
echo "============================================"
echo ""

# 1. 编译自定义算子扩展
echo "[STEP 1] 编译 cpp_extension 扩展..."
cd ${CURRENT_DIR}
python3 setup.py build_ext --inplace
if [ $? -ne 0 ]; then
    echo "[ERROR] 编译 cpp_extension 失败!"
    exit 1
fi
echo "[INFO] 编译成功!"
echo ""

# 2. 运行 eager 模式测试
echo "[STEP 2] 运行 eager 模式测试..."
python3 test_eager.py
if [ $? -ne 0 ]; then
    echo "[ERROR] Eager 模式测试失败!"
    exit 1
fi
echo ""

# 3. 运行图模式测试
echo "[STEP 3] 运行 torch.compile 图模式测试..."
python3 test_graph.py
if [ $? -ne 0 ]; then
    echo "[ERROR] Graph 模式测试失败!"
    exit 1
fi

echo ""
echo "============================================"
echo "[SUCCESS] 所有测试通过!"
echo "============================================"
