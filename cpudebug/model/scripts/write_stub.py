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

import json
import sys
import copy


def load_cfg(jf):
    with open(jf, 'r') as fd:
        return json.load(fd)


def build_args(ats, ans):
    args = []
    for i, at in enumerate(ats):
        args.append('{} {}'.format(at, ans[i]))
    return ', '.join(args)


def write_enum(econf):
    elines = []
    elines.append('typedef enum {')
    for val in econf.get('values'):
        ename = val.get('name')
        evar = val.get('value')
        if ename == 'macro':
            elines.append(evar)
        else:
            if len(evar) > 0:
                elines.append('    {} = {},'.format(ename, evar))
            else:
                elines.append('    {},'.format(ename))
    elines.append('}} {};'.format(econf.get('name')))
    return elines


def write_func(fconf, enum_arch_ns_map, ns_list=None):
    ret = fconf.get('ret')
    fn = fconf.get('fn')
    ats = fconf.get('argtypes')
    ans = fconf.get('argnames')
    if ns_list is not None:
        ats_copy = copy.deepcopy(ats)
        for idx, at in enumerate(ats_copy):
            if at in enum_arch_ns_map:
                ats_copy[idx] = f'{at}'
        result = '{} {}({});'.format(ret, fn, build_args(ats_copy, ans))
    else:
        result = '{} {}({});'.format(ret, fn, build_args(ats, ans))
    if ns_list is not None:
        for ns in ns_list:
            result = f'{result} //namespace {ns} '
    return [result]


def write_stub_h(cfgf, stub, ns):
    conf = load_cfg(cfgf)
    ns_started = False
    ns_ended = False
    lines = []
    fn_name = ["AscendCKernelBegin", "AscendCKernelEnd",
               "AscendCBlockBegin", "AscendCBlockEnd"]
    lines.append('#ifndef __CCE_AICORE_INTRINSICS_STUBS__')
    lines.append('#define __CCE_AICORE_INTRINSICS_STUBS__')
    lines.append('#include <cstdint>')
    lines.append('#include "kernel_bf16.h"')
    lines.append('#include "kernel_fp16.h"')
    lines.append('#include "kernel_vectorized.h"')
    lines.append('#include "kernel_fp8_e5m2.h"')
    lines.append('#include "kernel_fp8_e4m3.h"')
    lines.append('#include "kernel_fp8_e8m0.h"')
    lines.append('#include "kernel_fp4_e2m1.h"')
    lines.append('#include "kernel_fp4_e1m2.h"')
    lines.append('#include "kernel_hif8.h"')
    lines.append('#include "stub_def.h"')
    enum_arch_ns_map = {}
    for it in conf:
        ctype = it.get('type')
        cfn = it.get('fn')
        if ctype == 'enum':
            one_enum = write_enum(it)
            lines.extend(one_enum)
            lines.append('')
            ns_arch_list = it.get('ns')
            if ns_arch_list is not None:
                if ns is not None:
                    lines.append('namespace {} {{'.format(ns))
                for ns_arch in ns_arch_list:
                    one_enum_ns_arch = []
                    for ns_arch_sp in ns_arch_list[ns_arch]:
                        one_enum_ns_arch.append(f'namespace {ns_arch_sp} {{')
                    enum_arch_ns_map[it.get('name')] = '::'.join(ns_arch_list[ns_arch])
                    one_enum_ns_arch += one_enum
                    for ns_arch_sp in ns_arch_list[ns_arch]:
                        one_enum_ns_arch.append(f'}} // namespace {ns_arch_sp}')
                    lines.extend(one_enum_ns_arch)
                    if ns is not None:
                        lines.append('}} // namespace {}'.format(ns))
                    lines.append('')
        elif ctype == 'func':
            fns0 = it.get('fns0')
            fns1 = it.get('fns1')
            ns_need = (ns is not None) and (fns0 is None)
            if ns_need and (not ns_started):
                lines.append('namespace {} {{'.format(ns))
                ns_started = True
            if ns_need and (cfn in fn_name) and (not ns_ended):
                lines.append('}} // namespace {}'.format(ns))
                ns_ended = True
            if ns is not None and ((fns0 is not None) or (fns1 is not None)):
                lines.append('namespace {} {{'.format(ns))
            if (fns0 is not None):
                lines.append('namespace {} {{'.format(fns0))
            if (fns1 is not None):
                lines.append('namespace {} {{'.format(fns1))
            lines.extend(write_func(it, enum_arch_ns_map))
            if (fns0 is not None):
                lines.append('}} // namespace {}'.format(fns1))
            if (fns1 is not None):
                lines.append('}} // namespace {}'.format(fns0))
            if ns is not None and ((fns0 is not None) or (fns1 is not None)):
                lines.append('}} // namespace {}'.format(ns))
            ns_arch_list = it.get('ns')
            if ns_arch_list is not None:
                for ns_arch in ns_arch_list:
                    for ns_arch_sp in ns_arch_list[ns_arch]:
                        lines.append('namespace {} {{'.format(ns_arch_sp))
                    lines.extend(write_func(it, enum_arch_ns_map, ns_arch_list[ns_arch]))
                    for ns_arch_sp in ns_arch_list[ns_arch]:
                        lines.append('}} // namespace {}'.format(ns_arch_sp))
        else:
            print('Error config type: {}'.format(it))
    lines.append('#endif')
    with open(stub, 'w+') as fd:
        fd.write('\n'.join(lines))


if __name__ == "__main__":
    if len(sys.argv) > 3:
        NAMESAPCE = sys.argv[3]
    else:
        NAMESAPCE = None
    write_stub_h(sys.argv[1], sys.argv[2], NAMESAPCE)