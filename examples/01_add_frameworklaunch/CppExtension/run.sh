#!/bin/bash

set -e

export LD_LIBRARY_PATH=/usr/local/Ascend/driver/lib64:/usr/local/Ascend/driver/lib64/common:/usr/local/Ascend/driver/lib64/driver:$LD_LIBRARY_PATH

CURRENT_DIR=$(
    cd $(dirname ${BASH_SOURCE:-$0})
    pwd
)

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

export LD_LIBRARY_PATH=$ASCEND_OPP_PATH/vendors/customize/op_api/lib/:$LD_LIBRARY_PATH

echo "[INFO] Building custom operator extension..."
cd ${CURRENT_DIR}
mkdir -p build && cd build
cmake .. && make -j$(nproc)

echo "[INFO] Running test..."
cd ${CURRENT_DIR}
export LD_LIBRARY_PATH=${CURRENT_DIR}/build:$LD_LIBRARY_PATH
python3 test_add_custom.py

echo "[SUCCESS] All tests passed!"
