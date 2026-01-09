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

import subprocess
import sys
import os
import re


def extract_namespace(line):
    matches = re.findall(r'//namespace\s+(\w+)', line)
    return matches[:3]


def parse_fun(fun):
    toks = fun.split()
    if len(toks) == 0:
        return None, None, None, None
    rett = toks[0]
    fsp = fun.find(' ')
    if fsp < 0:
        return None, None, None, None
    astart = fun.find('(')
    if astart < 0:
        return None, None, None, None
    aend = fun.find(');')
    if aend < 0:
        return None, None, None, None
    fn = fun[fsp + 1: astart]
    ns_list = extract_namespace(fun)
    argstr = fun[astart + 1: aend]
    args = argstr.split(',')
    atps = []
    for arg in args:
        if len(arg) == 0:
            continue
        ax = arg.strip().split(' ')
        at = ax[:-1]
        atps.append(' '.join(at))
    return rett, fn, atps, ns_list


def build_args(ats):
    args = []
    for i, at in enumerate(ats):
        args.append(at + ' arg' + str(i))
    return ', '.join(args)


def build_call_args(ats):
    args = []
    for i in range(len(ats)):
        args.append('arg' + str(i))
    return ', '.join(args)


def gen_reg_fun(stubh, file, start=0):
    stubs = '#include <stdint.h>\n#include "stub_def.h"\n#include "stub_fun.h"\n'
    fid = 0
    fws = {}
    stubs += 'namespace test {'
    with open(stubh, 'r') as fd:
        lines = fd.readlines()
        for line in lines:
            if line.strip().startswith('//'):
                continue
            rt, fn, ats, ns_list = parse_fun(line)
            if rt is None:
                continue
            if rt != 'void':
                ret = '  return ({})0;  '.format(rt)
            else:
                ret = ''
            stubs += '{} _{:04d}_{} ({}) {{{}}}\n'.format(rt,
                                                          fid, fn, build_args(ats), ret)
            fws[fid] = [rt, fn, ats, ns_list]
            fid += 1
    stubs += '}'
    with open(file, 'w+') as fd:
        fd.write(stubs)
    print('write temp source file {}'.format(file))
    return fws


def get_new_funs(stub, outlib, stubh):
    dir_path = os.path.dirname(os.path.realpath(__file__))
    inc_path = os.path.dirname(dir_path)
    inc_path = os.path.dirname(inc_path)
    src_path = os.path.dirname(stubh)
    cpulib_path = '{}/{}'.format(inc_path, '/model/cpulib')
    cpuinc_path = '{}/{}'.format(inc_path, '/include')
    cmd = 'g++ -g -I{} -I{} -I{} -fPIC -shared {} -o {}'.format(
        src_path, cpulib_path, cpuinc_path, stub, outlib)
    print(cmd)
    p = subprocess.Popen(cmd.split(), stdout=subprocess.PIPE,
                         stderr=subprocess.PIPE, encoding='utf-8')
    out, err = p.communicate()
    if not os.path.exists(outlib):
        print('{} not exist!'.format(outlib))
        print('Error of compile: {}'.format(err))
    cmd = 'readelf --dyn-syms -W {} | grep GLOBAL | grep -v UND | awk \'{{print $8}}\''.format(
        outlib)
    print(cmd)
    p = subprocess.Popen(cmd, shell=True, stdout=subprocess.PIPE,
                         stderr=subprocess.PIPE, encoding='utf-8')
    out, err = p.communicate()
    if err is not None and len(err) > 0:
        print('Error of readelf: {}'.format(err))
    funs = []
    for sym in out.split():
        if not sym.startswith('_ZN4test'):
            continue
        funs.append(sym.split('_'))
    print('read symbols count {}'.format(len(funs)))
    funs.sort(key=lambda e: e[2])
    nfs = []
    for f in funs:
        l = int(f[1][7:])
        f.pop(1)
        fun = '_'.join(f)
        fn = fun[6:l]
        farg = fun[l:]
        l -= 6
        fid = int(fun[1:5])
        newfun = '_ZN%d%s{}{}{}'.format(l, fn, farg)
        nfs.append([fid, newfun])
    return nfs


def gen_stub(fw, fid):
    ret, fn, args, ns_list = fw
    fstr = [""]
    for ns in ns_list:
        fstr.append(f"namespace {ns} {{")
    fstr += [f"{ret} {fn}({build_args(args)}) {{",
            f"    typedef {ret} (*pf_{fn})({build_args(args)});",
            f"    {ret} ret {{}};" if ret != 'void' else "",
            f"    for (int i = INTRI_TYPE_MAX - 1; i >= 0; i--) {{",
            f"        pf_{fn} pfun = (pf_{fn})g_intri_funs[{fid}][i];",
            f"        if (nullptr != pfun) {{",
            f"            {'ret =' if ret != 'void' else ''} pfun({build_call_args(args)});",
            f"        }}",
            f"    }}",
            f"    {'return ret;' if ret != 'void' else ''}",
            f"}}"]
    for _ in ns_list:
        fstr.append(f"}} ")
    fstr += [""]
    return '\n'.join(fstr)


def gen_fun_add(dup_fn_num=0):
    fun = []
    fun.append(f'#define DUP_FUN_BY_NAMESPACE_NUM {dup_fn_num}')
    fun.append(
        'static PfIntriFun g_intri_funs[INTRI_FUN_NUM + DUP_FUN_BY_NAMESPACE_NUM][INTRI_TYPE_MAX];')
    fun.append(
        'void IntriFunAdd(int fid, IntriTypeT type, PfIntriFun fun) {')
    fun.append('    g_intri_funs[fid][type] = fun;')
    fun.append('}')
    fun.append('')
    return '\n'.join(fun)


def gen_num_check(var, val):
    nls = []
    nls.append('#if {} != {}'.format(var, val))
    nls.append('    #error \"auto generated {} != {}\"'.format(var, val))
    nls.append('#endif')
    nls.append('')
    return '\n'.join(nls)



def gen_stubs_cc(name, fws):
    cc_name = name
    basename = os.path.basename(name)
    with open(cc_name, 'w+') as fd:
        fd.write('#include "{}"\n\n'.format(basename.split('.')[0] + '.h'))
        fd.write(gen_num_check('INTRI_FUN_NUM', len(fws)))
        fd.write(gen_fun_add())
        keys = fws.keys()
        for fid in keys:
            fd.write(gen_stub(fws[fid], fid))
    print('gen file {}'.format(cc_name))


def gen_fmt_get():
    fun = ['IntriFmtT *IntriFmtGet(int32_t fid) {']
    fun.append('    return &g_intriFmts[fid];')
    fun.append('}')
    fun.append('')
    return '\n'.join(fun)


def gen_fmt_cc(name, nfs):
    cc_name = name
    basename = os.path.basename(name)
    with open(cc_name, 'w+') as fd:
        fd.write('#include "{}"\n\n'.format(basename.split('.')[0] + '.h'))
        fd.write(gen_num_check('INTRI_FMT_NUM', len(nfs)))
        fd.write('static IntriFmtT g_intriFmts[] = {\n')
        vals = []
        for nf in nfs:
            vals.append('    {{{}, "{}"}}'.format(nf[0], nf[1]))
        fd.write(',\n'.join(vals))
        fd.write('\n};\n')
        fd.write(gen_fmt_get())
    print('gen file {}'.format(cc_name))


def gen_code(fun, fmt, fws, nfs):
    gen_stubs_cc(fun, fws)
    gen_fmt_cc(fmt, nfs)


if __name__ == "__main__":
    STUBCC = 'reg_stub.cc'
    STUBLIB = 'reg_stub.so'
    stub_hpp = sys.argv[1]
    reg_fun = gen_reg_fun(sys.argv[1], STUBCC)
    new_funs = get_new_funs(STUBCC, STUBLIB, stub_hpp)
    gen_code(sys.argv[2], sys.argv[3], reg_fun, new_funs)
