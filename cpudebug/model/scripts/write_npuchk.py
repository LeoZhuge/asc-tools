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

DMA_CFG = {
    'L0C32_UB': [1024, 1024, 32, 'PIPE_V'],
    'L0C16_UB': [512, 512, 32, 'PIPE_V'],
    'L0C32V_UB': [64, 1024, 32, 'PIPE_V'],
    'L0C16V_UB': [32, 512, 32, 'PIPE_V'],
    'L0CSC32_UB': [256, 256, 32, 'PIPE_V'],
    'L0CDPF16_UB': [256, 256, 32, 'PIPE_V'],
    'L0CDPF32_UB': [512, 512, 32, 'PIPE_V'],
    'L0CDPS32_UB': [1024, 1024, 32, 'PIPE_V'],
    'UB_L0C32': [1024, 32, 1024, 'PIPE_V'],
    'UB_L0C16': [512, 32, 512, 'PIPE_V'],
    'UB_L0C32V': [64, 32, 1024, 'PIPE_V'],
    'UB_L0C16V': [32, 32, 512, 'PIPE_V'],
    'UB_L0CSC32': [256, 32, 256, 'PIPE_V'],
    'UB_UB': [32, 32, 32, 'PIPE_V'],
    'UB_L1': [32, 32, 32, 'PIPE_MTE3'],
    'L1_UB': [32, 32, 32, 'PIPE_MTE1'],
    'L1_OUT': [32, 32, 32, 'PIPE_MTE3'],
    'L1_BT': [64, 32, 32, 'PIPE_MTE1'],
    'L1_FB': [128, 32, 32, 'PIPE_FIX'],
    'OUT_UB': [32, 32, 32, 'PIPE_MTE2'],
    'UB_OUT': [32, 32, 32, 'PIPE_MTE3'],
    'OUT_L1': [32, 32, 32, 'PIPE_MTE2'],
    'L1_L0A': [512, 512, 512, 'PIPE_MTE1'],
    'L1_L0B': [512, 512, 512, 'PIPE_MTE1'],
    'L1_L0C16': [512, 32, 512, 'PIPE_MTE1'],
    'L1_L0C32': [1024, 32, 1024, 'PIPE_MTE1'],
    'OUT_L0A': [512, 512, 512, 'PIPE_MTE2'],
    'OUT_L0B': [512, 512, 512, 'PIPE_MTE2'],
    'OUT_SMASK': [2, 2, 2, 'PIPE_MTE2'],
    'UB_SMASK': [2, 2, 2, 'PIPE_MTE3'],
}

TYPE_SIZE_MAP = {
    'void' : 1,
    'int8_t' : 1,
    'uint8_t': 1,
    'int16_t' : 2,
    'uint16_t' : 2,
    'half' : 2,
    'bfloat16_t' : 2,
    'float' : 4,
    'uint32_t': 4,
    'int32_t' : 4,
    'int64_t' : 8,
    'uint64_t' : 8,
}

MAD_TYPE = {
    'b8u2': ['1', '1', '1'],
    'f162f16': ['2', '2', '2'],
    'f162f32': ['2', '2', '4'],
    'f16u2': ['2', '1', '2'],
    's4': ['1', '1', '4'],
    's8': ['1', '1', '4'],
    'u8': ['1', '1', '4'],
    'u8s8': ['1', '1', '4'],
    'f322f32': ['4', '4', '4'],
    'tf322f32': ['4', '4', '4']
}

GET_PNAME_API = '''
const char *get_pipe_name(pipe_t p) {
    static const char* g_pipeName[] = {"PIPE_S", "PIPE_V", "PIPE_M", "PIPE_MTE1", "PIPE_MTE2", "PIPE_MTE3", "PIPE_ALL",
        "PIPE_MTE4", "PIPE_MTE5", "PIPE_V2", "PIPE_FIX", "PIPE_UNKNOW"};
    return g_pipeName[(int)p];
}
'''

GET_SCALAR_BIT_API = '''
template <typename T, typename U> constexpr __aicore__ inline U GetScalarBitcodeValue(T scalarValue)
{
    union ScalarBitcode {
        __aicore__ ScalarBitcode() { }
        T input;
        U output;
    } data;

    data.input = scalarValue;
    return static_cast<U>(data.output);
}
'''


def load_cfg(jf):
    with open(jf, 'r') as fd:
        return json.load(fd)


def write_front():
    ln = ['// start auto generated code :)']
    ln.append('#include \"npuchk.h\"')
    ln.append('#include \"executor.h\"')
    ln.append('#include <string.h>')
    ln.append('#define ENCODE_0(x) (x)')
    ln.append('#define ENCODE_1(x) ((((uint64_t)(x)) > 0xf) || (((uint64_t)(x)) < 7) ?'
              ' ((((uint64_t)(x)) & 7) << 1) : (((((uint64_t)(x)) & 7) << 1) | 1))')
    ln.append('#define ENCODE_2(x) (((uint64_t)(x)) > 0xfff ?'
              ' (x) : (((uint64_t)(x)) & 0xff) | ((((uint64_t)(x)) & 0xf00) << 12))')
    ln.append('#define ENCODE_3(x) ((((uint64_t)(x)) <= 7 && ((uint64_t)(x)) >=4) ?'
              ' (0x40000 | (((uint64_t)(x)) - 4)) : (uint64_t)(x))')
    ln.append('namespace npuchk {')
    ln.append(GET_PNAME_API)
    ln.append('\n')
    ln.append(GET_SCALAR_BIT_API)
    ln.append('\n')
    return '\n'.join(ln)


def write_end():
    return '}\n'


def get_max_arr_sz(argpos):
    sz = 0
    for argcfg in argpos:
        if argcfg is not None:
            if sz < argcfg['conf'][0]:
                sz = argcfg['conf'][0]
    return sz + 1


def get_gm_flag(ats, argpos):
    gm = {}
    for i, at in enumerate(ats):
        if at.find('__gm__') >= 0:
            if argpos[i] is not None:
                gm[argpos[i]['conf'][0]] = True
    return gm


def get_op_type(conf):
    if conf.get('dma') is not None or conf.get('load') is not None:
        return 'OP_DMA'
    elif conf.get('fun').startswith('v'):
        return 'OP_VEC'
    elif conf.get('fun').startswith('mad'):
        return 'OP_CUBE'
    elif conf.get('fun').startswith('set_flag'):
        return 'OP_SETFLAG'
    elif conf.get('fun').startswith('wait_flag'):
        return 'OP_WAITFLAG'
    elif conf.get('fun').startswith('pipe_barrier'):
        return 'OP_BAR'
    else:
        return 'OP_MAX'


def get_flags(conf):
    if conf.get('fun').startswith('set_flag_dev'):
        return None
    elif conf.get('fun').startswith('wait_flag_dev'):
        return None
    if conf.get('fun').startswith('set_flag'):
        return '{(pipe_t)arg0, (pipe_t)arg1, (event_t)arg2}'
    elif conf.get('fun').startswith('wait_flag'):
        return '{(pipe_t)arg0, (pipe_t)arg1, (event_t)arg2}'
    elif conf.get('fun').startswith('pipe_barrier'):
        return '{(pipe_t)arg0, (pipe_t)arg0, (event_t)0}'
    else:
        return None


def get_dma_info(conf):
    dma = conf.get('dma')
    if dma is not None:
        src = dma['src'].upper()
        if src.startswith('L0C'):
            src = 'L0C'
        dst = dma['dst'].upper()
        if dst.startswith('L0C'):
            dst = 'L0C'
        return '{{{}, {}, {}}}'.format('DMA_MT_' + src,
                'DMA_MT_' + dst, 'DMA_DT_MAX')
    ld = conf.get('load')
    if ld is not None:
        if len(ld['type']) == 0:
            type = 'DMA_DT_MAX'
        else:
            type = 'DMA_DT_' + ld['type'].upper()
        src = ld['src'].upper()
        if src.startswith('L0C'):
            src = 'L0C'
        dst = ld['dst'].upper()
        if dst.startswith('L0C'):
            dst = 'L0C'
        return '{{{}, {}, {}}}'.format('DMA_MT_' + ld['src'].upper(),
                'DMA_MT_' + ld['dst'].upper(), type)
    return '{DMA_MT_MAX, DMA_MT_MAX, DMA_DT_MAX}'


def get_dma_cfg(conf):
    dma = conf.get('dma')
    fun_name = conf.get('fun')
    if dma is not None:
        key = dma['src'].upper() + '_' + dma['dst'].upper()
        if key == 'UB_OUT' and fun_name.startswith('copy_ubuf_to_gm_align'):
            return '{{{}, {}, {}, {}}}'.format(1, 32, 1, 'PIPE_MTE3')
        return '{{{}, {}, {}, {}}}'.format(DMA_CFG[key][0], DMA_CFG[key][1],
                DMA_CFG[key][2], DMA_CFG[key][3])
    ld = conf.get('load')
    if ld is not None:
        key = ld['src'].upper() + '_' + ld['dst'].upper()
        return '{{{}, {}, {}, {}}}'.format(DMA_CFG[key][0], DMA_CFG[key][1],
                DMA_CFG[key][2], DMA_CFG[key][3])
    else:
        return '{0, 0, 0, PIPE_ALL}'


def get_mad_datatype(conf):
    fun = conf.get('fun')
    if fun is None:
        return '{0}'
    if not fun.startswith('mad'):
        return '{0}'
    dt_str = conf.get('datatype')
    if dt_str is None:
        return '{0}'
    dt_arr = MAD_TYPE.get(dt_str)
    if dt_arr is None:
        return '{0}'
    return '{{{}}}'.format(', '.join(dt_arr))


def get_func_info(conf):
    ats = conf['argstype']
    fun = conf.get('fun')
    info = 'std::endl << "### ' + fun + '("'
    ind = 0
    for at in ats:
        if at.find('*') > 0:
            arg = '(void *)arg' + str(ind)
        elif at.find('half') >= 0:
            arg = '(float)arg' + str(ind)
        elif at.find('int8_t') >= 0:
            arg = '(uint32_t)arg' + str(ind)
        elif at.find('pipe_t') >= 0:
            arg = 'get_pipe_name(arg' + str(ind) + ')'
        else:
            arg = 'arg' + str(ind)
        info += ' << "(' + at + ')" << ' + arg
        ind += 1
        if ind < len(ats):
            info += ' << ", "'
    info += ' << ");" << std::endl << std::endl'
    return info


def get_dtype(type_str):
    tmp = type_str.split()
    if len(tmp) == 1:
        tmp = tmp[0]
    else:
        tmp = tmp[1]
    if tmp.endswith('*'):
        tmp = tmp[0:-1]
    return tmp


def build_arg_value_map(conf, argpos, ats, attr):
    argval = {}
    atval = {}
    ind = 0
    for argcfg in argpos:
        arg = 'arg' + str(ind)
        if argcfg is None:
            continue
        if len(attr) <= argcfg['conf'][0] or attr[argcfg['conf'][0]].startswith('imm'):
            vkey = 'imm'
        elif attr[argcfg['conf'][0]].startswith('reg'):
            vkey = argcfg['conf'][0]
        else:
            continue
        oldval = argval.get(vkey)
        sh = argcfg['conf'][1]
        if ats[ind] == 'float':
            addval = '((uint64_t)ENCODE_{}((GetScalarBitcodeValue<float, uint32_t>({}))))'.format(
                argcfg['encode'], arg)
        elif ats[ind] == 'half':
            addval = '((uint64_t)ENCODE_{}((GetScalarBitcodeValue<half, uint16_t>({}))))'.format(
                argcfg['encode'], arg)
        else:
            addval = '((uint64_t)ENCODE_{}({}))'.format(argcfg['encode'], arg)
        if sh != 0:
            addval = '({} << {})'.format(addval, sh)
        if oldval is None:
            newval = addval
        else:
            newval = '{} | {}'.format(oldval, addval)
        if ats[ind].find('*') > 0:
            atval[vkey] = '*'
        else:
            atval[vkey] = '-'
        argval[vkey] = newval
        ind += 1
    
    return argval, atval


def append_opvars(max_r, arr, oppos, argval, attr):
    for ind in range(0, max_r):
        if ind < len(oppos) and oppos[ind] is not None:
            if attr[ind] == 'regm':
                rtype = 'OP_VAR_REGM'
            else:
                rtype = 'OP_VAR_REG'
            arr.append('    OpVarT var{} = {{{}, {}}};'.format(
                ind, rtype, argval[ind]))
            arr.append('    inst.opvars.emplace_back(var{});'.format(ind))


def write_fun(conf):
    arr = []
    args = []
    arch = conf.get('arch')
    fpceil = conf.get('fp-ceiling')
    argpos = conf['argpos']
    attr = conf['attr']
    ats = conf['argstype']
    gm = get_gm_flag(ats, argpos)
    max_r = get_max_arr_sz(argpos)
    ind = 0
    for at in ats:
        args.append(at + ' arg' + str(ind))
        ind += 1
    arr.append('void {}({})'.format(conf['fun'], ', '.join(args)))
    arr.append('{')
    arr.append('    OpInstT inst;')
    arr.append('    inst.opname = "{}";'.format(conf['fun']))
    arr.append('    inst.opcode = static_cast<uint32_t>({});'.format(conf['opcode']))
    arr.append('    inst.optype = {};'.format(get_op_type(conf)))
    arr.append('    inst.dmainfo = {};'.format(get_dma_info(conf)))
    arr.append('    inst.dmacfg = {};'.format(get_dma_cfg(conf)))
    argval, atval = build_arg_value_map(conf, argpos, ats, attr)
    oppos = conf['oppos']
    append_opvars(max_r, arr, oppos, argval, attr)
    immval = argval.get('imm')
    if immval is not None:
        arr.append('    OpVarT vimm = {{OP_VAR_IMM, {}}};'.format(immval))
        arr.append('    inst.opvars.emplace_back(vimm);'.format(ind))
    dt_val = get_mad_datatype(conf)
    arr.append('    uint32_t dtSize[DT_SIZE_MAX] = {};'.format(dt_val))
    arr.append('    (void)memcpy_s(inst.dtSize, sizeof(dtSize), dtSize, sizeof(dtSize));'.format(dt_val))

    if len(ats) >= 2 and conf['fun'].startswith('v'):
        arr.append('    inst.dstTypeSize = {};'.format(TYPE_SIZE_MAP[get_dtype(ats[0])]))
        arr.append('    inst.srcTypeSize = {};'.format(TYPE_SIZE_MAP[get_dtype(ats[1])]))

    flags = get_flags(conf)
    if flags is not None:
        arr.append('    inst.flags = {};'.format(flags))
    info = get_func_info(conf)
    arr.append('    GetNpuchkStream() << {};'.format(info))
    arr.append('    NpuchkExecutor().ExecuteCode(inst);')
    arr.append('}')
    arr.append('')
    return '\n'.join(arr)


def write_vector_mask(conf):
    arr = []
    args = []
    ats = conf['argstype']
    ind = 0
    for at in ats:
        args.append(at + ' arg' + str(ind))
        ind += 1
    arr.append('void set_vector_mask({})'.format(', '.join(args)))
    arr.append('{')
    arr.append('    OpInstT inst;')
    arr.append('    inst.opname = "set_vector_mask";')
    arr.append('    inst.opcode = {};'.format(conf['opcode']))
    arr.append('    inst.optype = OP_MASK;')
    arr.append('    OpVarT var0 = {OP_VAR_REG, (uint64_t)arg0};')
    arr.append('    inst.opvars.emplace_back(var0);')
    arr.append('    OpVarT var1 = {OP_VAR_REG, (uint64_t)arg1};')
    arr.append('    inst.opvars.emplace_back(var1);')
    info = get_func_info(conf)
    arr.append('    GetNpuchkStream() << {};'.format(info))
    arr.append('    NpuchkExecutor().ExecuteCode(inst);')
    arr.append('}')
    arr.append('')
    return '\n'.join(arr)


def write_stub(conf):
    if conf['fun'] == 'set_vector_mask':
        return write_vector_mask(conf)
    arr = []
    args = []
    ats = conf['argstype']
    ind = 0
    for at in ats:
        args.append(at + ' arg' + str(ind))
        ind += 1
    arr.append('void {}({})'.format(conf['fun'], ', '.join(args)))
    arr.append('{')
    arr.append('    OpInstT inst;')
    arr.append('    inst.opname = "{}";'.format(conf['fun']))
    arr.append('    inst.opcode = {};'.format(conf['opcode']))
    arr.append('    inst.optype = OP_MAX;')
    info = get_func_info(conf)
    arr.append('    GetNpuchkStream() << {};'.format(info))
    arr.append('    NpuchkExecutor().ExecuteCode(inst);')
    arr.append('}')
    arr.append('')
    return '\n'.join(arr)


def write_code(config, codecc):
    cnt = 0
    total = 0
    with open(codecc, 'w+') as fd:
        fd.write(write_front())
        for conf in config:
            total += 1
            if conf['auto_gen']:
                print('write {}({})'.format(
                    conf['fun'], ', '.join(conf['argstype'])))
                fun = write_fun(conf)
                fd.write(fun)
                cnt += 1
            else:
                fun = write_stub(conf)
                fd.write(fun)
        fd.write(write_end())
        fd.write('// end of auto generated code function count {} of {}, {:2.2f} %'.format(cnt,
                                                                                           total, cnt * 100 / total))


write_code(load_cfg(sys.argv[1]), sys.argv[2])
