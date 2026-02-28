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
# ----------------------------------------------------------------------------------------------------------

import torch
import torch_npu
from torch_npu.testing.testcase import TestCase, run_tests

torch.npu.config.allow_internal_format = False


class TestCustomAdd(TestCase):

    def test_add_custom_eager(self):
        """测试 eager 模式下的自定义算子"""
        length = [8, 2048]
        x = torch.rand(length, device='cpu', dtype=torch.float16)
        y = torch.rand(length, device='cpu', dtype=torch.float16)
        print(f"Input x:\n{x}")
        print(f"Input y:\n{y}")

        # 使用 torch.ops 调用自定义算子
        torch.npu.synchronize()
        x_npu = x.npu()
        y_npu = y.npu()
        output = torch.ops.npu_custom.add_custom(x_npu, y_npu).cpu()
        torch.npu.synchronize()

        print(f"Output:\n{output}")
        
        expected = x + y
        self.assertRtolEqual(output, expected)
        print("[SUCCESS] Eager mode test passed!")


if __name__ == "__main__":
    run_tests()
