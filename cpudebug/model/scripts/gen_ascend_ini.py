#!/usr/bin/python
# -*- coding: utf-8 -*-
# ----------------------------------------------------------------------------------------------------------
# Copyright (c) 2025 Huawei Technologies Co., Ltd.
# This program is free software, you can redistribute it and/or modify it under the terms and conditions of
# CANN Open Software License Agreement Version 2.0 (the "License").
# Please refer to the License for details. You may not use this file except in compliance with the License.
# THIS SOFTWARE IS PROVIDED ON AN "AS IS" BASIS, WITHOUT WARRANTIES OF ANY KIND, EITHER EXPRESS OR IMPLIED,
# INCLUDING BUT NOT LIMITED TO NON-INFRINGEMENT, MERCHANTABILITY, OR FITNESS FOR A PARTICULAR PURPOSE.
# See LICENSE in the root of the software repository for the full text of the License.
# ----------------------------------------------------------------------------------------------------------

import sys
import os
import re

SOC_VERSION = ""

FILE_CONTENT = []
FILE_CONTENT.append("""/*
 * Copyright (c) Huawei Technologies Co., Ltd. 2025. All rights reserved.
 */
"""
)
INTRIS = []

PARAMS_DATA = {
    "CUBE_M_SIZE" : 16,
    "CUBE_N_SIZE" : 16,
    "CUBE_K_SIZE" : 16,
    "L0A_SIZE" : 65536,
    "L0B_SIZE" : 65536,
    "L0C_SIZE" : 262144,
    "L1_SIZE" : 1048576,
    "SMASK_BUFFER" : 0,
    "UB_SIZE" : 262144,
    "BT_SIZE" : 0,
    "FB0_SIZE" : 0,
    "FB1_SIZE" : 0,
    "FB2_SIZE" : 0,
    "FB3_SIZE" : 0,
    "UB_BLOCK_SIZE" : 32,
    "UB_BANK_SIZE" : 4096,
    "UB_BANK_NUM" : 64,
    "ONE_BLK_SIZE" : 32,
    "ONE_REP_BYTE_SIZE" : 256,
    "BLK_NUM_PER_REP" : 8,
    "BLOCK_LEN" : 8,
}

PARAMS_MAP = {
    "cube_m_size":"CUBE_M_SIZE",
    "cube_n_size":"CUBE_N_SIZE",
    "cube_k_size":"CUBE_K_SIZE",
    "l0_a_size":"L0A_SIZE",
    "l0_b_size":"L0B_SIZE",
    "l0_c_size":"L0C_SIZE",
    "l1_size":"L1_SIZE",
    "smask_buffer":"SMASK_BUFFER",
    "ub_size":"UB_SIZE",
    "bt_size":"BT_SIZE",
    "fb0_size":"FB0_SIZE",
    "fb1_size":"FB1_SIZE",
    "fb2_size":"FB2_SIZE",
    "fb3_size":"FB3_SIZE",
    "ubblock_size":"UB_BLOCK_SIZE",
    "ubbank_size":"UB_BANK_SIZE",
    "ubbank_num":"UB_BANK_NUM"
}


def process_version(lines):
    global SOC_VERSION
    global FILE_CONTENT
    end_idx = 0
    for idx, line in enumerate(lines):
        tmp = re.match('^\[', line)
        if tmp is not None:
            end_idx = idx
            break
    if end_idx == 0:
        end_idx = len(lines)
    tmp_lines = lines[0:end_idx]
    for idx, line in enumerate(tmp_lines):
        if re.match("^SoC_version", line) is not None:
            data = line.split('=')
            SOC_VERSION = data[1].strip()
            break
    FILE_CONTENT.append("#ifndef __{}_INI_H__\n".format((data[1].strip()).upper()))
    FILE_CONTENT.append("#define __{}_INI_H__\n".format((data[1].strip()).upper()))
    FILE_CONTENT.append("#include <unordered_set>\n")
    FILE_CONTENT.append("#include <string>\n")
    FILE_CONTENT.append("namespace AscendC {\n")
    FILE_CONTENT.append("namespace check {\n")
    FILE_CONTENT.append("const std::string socVersion = \"{}\";".format(data[1].strip()))
    return end_idx


def process_aicorespec(lines):
    global PARAMS_DATA
    end_idx = 0
    for idx, line in enumerate(lines):
        tmp = re.match('^\[', line)
        if tmp is not None:
            end_idx = idx
            break
    if end_idx == 0:
        end_idx = len(lines)
    tmp_lines = lines[0:end_idx]
    for idx, line in enumerate(tmp_lines):
        data = line.split("=")
        if len(data) == 2:
            if data[0].strip() in PARAMS_MAP.keys():
                PARAMS_DATA[PARAMS_MAP[data[0].strip()]] = int(data[1].strip())
    return end_idx


def process_intris(lines):
    global INTRIS
    end_idx = 0
    for idx, line in enumerate(lines):
        tmp = re.match('^\[', line)
        if tmp is not None:
            end_idx = idx
            break
    if end_idx == 0:
        end_idx = len(lines)
    tmp_lines = lines[0:end_idx]
    for idx, line in enumerate(tmp_lines):
        data = line.split("|")
        data = data[0].split("=")
        if len(data) == 2:
            INTRIS.append(data[1][10:])
    return end_idx


def process_content(lines):
    for idx, line in enumerate(lines):
        if re.match("^\[version\]", line) is not None:
            end_idx = process_version(lines[idx + 1:])
            process_content(lines[idx + 1 + end_idx:])
            return
        elif re.match("^\[AICoreSpec\]", line) is not None:
            end_idx = process_aicorespec(lines[idx + 1:])
            process_content(lines[idx + 1 + end_idx:])
            return
        elif re.match("^\[AICoreintrinsicDtypeMap\]", line) is not None:
            end_idx = process_intris(lines[idx + 1:])
            process_content(lines[idx + 1 + end_idx:])
            return
        elif re.match("^\[VectorCoreintrinsicDtypeMap\]", line) is not None:
            end_idx = process_intris(lines[idx + 1:])
            process_content(lines[idx + 1 + end_idx:])
            return
        elif re.match("^\[CUBECoreintrinsicDtypeMap\]", line) is not None:
            end_idx = process_intris(lines[idx + 1:])
            process_content(lines[idx + 1 + end_idx:])
            return


def process_ini(file_path):
    with open(file_path, "r") as f:
        lines = f.readlines()
        process_content(lines)


def write_file(file_path):
    global FILE_CONTENT
    global PARAMS_DATA
    global INTRIS
    INTRIS = {}.fromkeys(INTRIS).keys()
    with open(file_path, "w") as f:
        for line in FILE_CONTENT:
            f.write(line)
        f.write("\nenum class PlatFormParams {\n")
        for key, value in PARAMS_DATA.items():
            f.write("    {} = {},\n".format(str(key), int(value)))
        f.write("};\n")
        f.write("const std::unordered_set<std::string> supportInstrinsic {\n")
        for intri in INTRIS:
            f.write("    \"{}\",\n".format(str(intri.strip())))
        f.write("};\n")
        f.write("} // namespace check\n")
        f.write("} // namespace AscendC\n")
        f.write("#endif\n")

if __name__ == "__main__":
    inifile_path = sys.argv[1]
    output_path = sys.argv[2]
    process_ini(inifile_path)
    write_file(output_path)
