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
# THIS SOFTWARE IS PROVIDED ON AN "AS IS" BASIS, WITHOUT WARRANTIES OF ANY KIND, EITHER EXPRESS OR IMPLIED,
# INCLUDING BUT NOT LIMITED TO NON-INFRINGEMENT, MERCHANTABILITY, OR FITNESS FOR A PARTICULAR PURPOSE.
# See LICENSE in the root of the software repository for the full text of the License.
# ----------------------------------------------------------------------------------------------------------

from typing import Any
import torch
import torch_npu
import torchair
from torch_npu.testing.testcase import TestCase, run_tests
from torchair import register_fx_node_ge_converter
from torchair.ge import Tensor

try:
    from torch_npu.meta._meta_registrations import m
except ModuleNotFoundError:
    try:
        from torch_npu.op_plugin.meta import _meta_registrations as m
    except ModuleNotFoundError:
        raise ModuleNotFoundError(
            "Failed to import '_meta_registrations' module. "
            "Neither 'torch_npu.meta._meta_registrations' "
            "nor 'torch_npu.op_plugin.meta._meta_registrations' could be found."
        )

# 注册 meta 函数
@torch.library.impl(m.m, "npu_custom.add_custom")
def npu_add_custom_meta(x, y):
    return torch.empty_like(x)

# 注册 GE converter，支持图模式
@register_fx_node_ge_converter(torch.ops.npu_custom.add_custom.default)
def convert_npu_add_custom(x: Tensor, y: Tensor, z: Tensor = None, meta_outputs: Any = None):
    return torchair.ge.custom_op(
        "AddCustom",
        inputs={
            "x": x,
            "y": y,
        },
        outputs=['z']
    )


class TestCustomAddGraph(TestCase):

    def test_add_custom_graph(self):
        """测试 torch.compile 图模式下的自定义算子"""
        from torchair.configs.compiler_config import CompilerConfig
        config = CompilerConfig()
        npu_backend = torchair.get_npu_backend(compiler_config=config)

        length = [8, 2048]
        x = torch.rand(length, device='npu', dtype=torch.float16)
        y = torch.rand(length, device='npu', dtype=torch.float16)
        print(f"Input x:\n{x.cpu()}")
        print(f"Input y:\n{y.cpu()}")

        class CustomAddModule(torch.nn.Module):
            def __init__(self):
                super().__init__()

            def forward(self, x, y):
                return torch.ops.npu_custom.add_custom(x, y)

        mod = torch.compile(CustomAddModule().npu(), backend=npu_backend, fullgraph=True)
        output = mod(x, y)

        print(f"Output:\n{output.cpu()}")

        expected = x + y
        self.assertRtolEqual(output, expected)
        print("[SUCCESS] Graph mode test passed!")


if __name__ == "__main__":
    run_tests()
