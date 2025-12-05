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
import re

ARG_EXP = True
f_tp = ['void', 'int64_t', 'uint64_t', 'half', 'void*', 'vector_bool', 'vector_address', 'uint32_t']
fmap = {}
UB_BASE = 'g_ubBase'
BLOCK_IDX = 'block_idx'
BLOCK_NUM = 'block_num'
GET_PNAME_API = '''
const char *get_pipe_name(pipe_t p) {
    static const char* g_pipeName[] = {"PIPE_S", "PIPE_V", "PIPE_M", "PIPE_MTE1", "PIPE_MTE2", "PIPE_MTE3", "PIPE_ALL",
        "PIPE_MTE4", "PIPE_MTE5", "PIPE_V2", "PIPE_FIX", "PIPE_UNKNOW"};
    return g_pipeName[(int)p];
}
'''

filter_func_list = ["get_workspace", "set_core_type", "get_process_num", "set_block_dim"]


def extract_namespaces(line):
    matches = re.findall(r'//namespace\s+(\w+)', line)
    return matches[:3]


def read_head(head):
    new_data = ''
    header = ''
    code = ''
    fun = ''
    clo = 0
    with open(head, 'r') as fd:
        lines = fd.readlines()
        for line in lines:
            n = line.strip()
            if n.startswith('} // namespace') or n.startswith('namespace '):
                continue
            p = n.find('//')
            ns_list = extract_namespaces(line)
            if p >= 0:
                n = n[0:p].strip()
            n = re.sub(' +', ' ', n)
            if len(n) == 0:
                continue
            fx = 0
            if n.find('(') > 0:
                v = n.split(' ')
                if v[0] in f_tp:
                    fx = fx + 1
            if n.find(');') > 0:
                fx = fx + 10
            if fx == 1:
                clo = 1
                fun = n
            elif fx == 10:
                fun = n
                clo = 0
                fdef, nf = gen_fun(fun, ns_list)
                code += '\n' + nf
                header += '\n' + fdef
            elif fx == 11:
                clo = 0
                fun = n
                fdef, nf = gen_fun(fun, ns_list)
                code += '\n' + nf
                header += '\n' + fdef
            else:
                if clo > 0:
                    fun = fun + ' ' + n
                else:
                    header += '\n' + n
    return code, header


def get_force_and_val(val, tp, argx):
    force = ''
    if tp == 'uint8_t' or tp == 'int8_t' or argx.startswith('vector_bool'):
        force = '(int)'
    elif tp == 'uint8_t*' or tp == 'int8_t*' or tp == "vector_u8*" or tp == "vector_s8*":
        force = '(void*)'
    elif tp == 'uint64_t':
        force = '(void*)'
    elif tp == 'half':
        force = '(float)'
    elif tp == 'pipe_t':
        val = 'get_pipe_name(' + val + ')'
        force = ''
    elif argx.startswith("vector_"):  # std::array
        force = '(void*)'
        val = f"(&({val}))"
    return force, val


def get_allargs_exps(args, argtail):
    allargs = ''
    exps = ''
    argcnt = 0
    argn = []
    datatype = ''
    for arg in args:
        if len(arg) == 0:
            continue
        argx = arg.strip()
        v = argx.split(' ')
        atp = '(' + ' '.join(v[0: -1]) + ')'
        val = v.pop()
        tp = v.pop()
        if len(datatype) == 0 and len(tp) > 0:
            datatype = tp[0:-1]
        if len(v) > 0:
            attr = v.pop()
        else:
            attr = ''
        force, val = get_force_and_val(val, tp, argx)
        if ARG_EXP and attr == '__gm__':
            exps = exps + '    std::string ' + val + \
                'Real = AscendC::BuildExp((uint64_t)' + val + ');\n'
            val = val + 'Real'
            force = ''
        allargs = allargs + ' << \"' + atp + '\" << ' + force + val + argtail
        argcnt = argcnt + 1
        argn.append(val)
    if argcnt > 0:
        allargs = allargs[0:0-len(argtail)]
    return allargs, exps


def get_fbody_fret(fun, args, fbody, fn):
    ftp = fun.split(' ')[0]
    fret = ''
    print_fun = True
    if ftp != 'void':
        print_fun = False
        if fun.find('get_imm') > 0:
            fbody = ''
            val = args[0].split(' ').pop()
            fret = '    return ' + val + ';\n'
        elif fun.find('get_status') > 0:
            fbody = ''
            fret = '    return 0;\n'
        elif fun.find('get_data_ub_base') > 0:
            fbody = ''
            fret = '    return ' + UB_BASE + ';\n'
        elif fun.find('get_block_idx') > 0:
            fbody = ''
            fret = '    return ' + BLOCK_IDX + ';\n'
        elif fun.find('get_block_num') > 0:
            fbody = ''
            fret = '    return ' + BLOCK_NUM + ';\n'
        elif ftp.find('vector_address') >= 0:
            fret = '    return ' + ftp + "(0);\n"
        elif ftp.find('vector_bool') >= 0:
            fret = '    return ' + ftp + "(0);\n"
        elif fun.find('set_ub_addr_upper_bound') > 0:
            fret = '    return ' + ftp + "(0);\n"
        else:
            fbody = ''
            fret = '    GetCceStream() << \"#error \\\"' + fn
            fret += ' NO PROCESS RETURN VALUE\\\"\" << std::endl;\n    return '
            fret += ftp + '(0);\n'
    return fbody, fret


def gen_fun(fun, ns_list):
    tmp = f"{fun}_{'_'.join(ns_list)}"
    if fmap.get(tmp):
        return '', ''
    fmap[tmp] = True
    if fun.startswith('void dcci'):
        return '', ''
    fbody = '    GetCceStream() << \"'
    argtail = ' << \", \"'
    fdef = fun[0: -1] + ' {\n'
    fend = '}\n'
    fsp = fun.find(' ')
    astart = fun.find('(')
    aend = fun.find(');')
    fn = fun[fsp + 1: astart]
    if fn.startswith('AscendC') or fn in filter_func_list:
        return '', ''
    argstr = fun[astart + 1: aend]
    args = argstr.split(',')
    fbody = fbody + fn + '(\"'

    allargs, exps = get_allargs_exps(args, argtail)

    fbody = fbody + allargs + ' << \");\" << std::endl;\n'

    fbody, fret = get_fbody_fret(fun, args, fbody, fn)
    fdef = fdef.replace(fn + '(', fn + '(')
    head = fdef[:-3]
    body = fdef + exps + fbody + fret + fend
    body = f'namespace cceprint {{\n{body}}}\n'
    for ns in reversed(ns_list):
        head = f'namespace {ns} {{\n{head}}}\n'
        body = f'namespace {ns} {{\n{body}}}\n'
    return head, body


if __name__ == "__main__":
    code_content, header_content = read_head(sys.argv[1])
    with open(sys.argv[2], 'w+') as f:
        f.write('#include "stub_def.h"\n')
        f.write('#include "stub_fun.h"\n')
        f.write('#include <fstream>\n')
        f.write('namespace cceprint {\n')
        f.write('extern std::ofstream &GetCceStream(void);\n')
        f.write('}\n')
        f.write('using cceprint::GetCceStream; \n')
        f.write(GET_PNAME_API)
        f.write(code_content)