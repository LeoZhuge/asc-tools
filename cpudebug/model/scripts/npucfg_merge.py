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


def load_cfg(jf):
    with open(jf, 'r') as fd:
        return json.load(fd)


def method_key(conf):
    return conf['fun'] + ''.join(conf['argstype'])


def merge_json(inputs, output):
    config = {}
    for jfile in inputs:
        cfg = load_cfg(jfile)
        for conf in cfg:
            key = method_key(conf)
            cc = config.get(key)
            if cc is None:
                config[key] = conf
                continue
            if not cc['auto_gen'] and conf['auto_gen']:
                config[key] = conf
                print('overwrite at:', key)
            else:
                print('duplicate at:', key)
    newcfg = []
    for key in config.keys():
        newcfg.append(config[key])
    with open(output, 'w+') as fd:
        json.dump(newcfg, fd)

if __name__ == "__main__":
    merge_json(sys.argv[1:-1], sys.argv[-1:][0])

