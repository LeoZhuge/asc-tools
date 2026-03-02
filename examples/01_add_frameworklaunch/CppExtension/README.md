# CppExtension 方式调用 AddCustom 算子

## 概述

本样例展示了如何使用 PyTorch 的 `cpp_extension` 机制调用自定义算子，**无需重新编译整个 PTA (pytorch_npu) 源码**。

相比原始的 PytorchInvocation 方式，本方式具有以下优势：
- **编译速度快**：只需几分钟，而非重新编译 PTA 的数小时
- **独立开发**：自定义算子代码独立，不影响主环境
- **灵活性高**：支持 eager 模式和 torch.compile 图模式

## 目录结构

```
CppExtension/
├── CMakeLists.txt          # 编译工程文件
├── add_custom_op.cpp      # C++ 扩展实现，调用 ACLNN 接口
├── test_add_custom.py    # 测试脚本
├── run.sh                # 一键运行脚本
└── README.md             # 本文档
```

## 前置条件

1. **已安装 torch-npu**
   ```bash
   pip install torch-npu
   ```

2. **已完成 AddCustom 算子编译和部署**
   
   参考 [../README.md](../README.md) 完成算子的编译和部署，确保自定义算子库已安装到 `$ASCEND_OPP_PATH/vendors/customize/` 目录。

## 运行步骤

### 方式一：一键运行

```bash
cd /data/zyj/asc-tools/examples/01_add_frameworklaunch/CppExtension
bash run.sh
```

### 方式二：分步运行

1. **编译扩展**
   ```bash
   python3 setup.py build_ext --inplace
   ```

2. **运行测试**
   ```bash
   python3 test_add_custom.py
   ```

## 代码说明

### add_custom_op.cpp

核心实现文件，包含：

1. **ACLNN 接口调用**
   ```cpp
   // 获取 workspace 大小
   aclnnStatus ret = aclnnAddCustomGetWorkspaceSize(acl_x, acl_y, acl_result, 
                                                          &workspaceSize, &executor);
   
   // 分配 workspace
   void* workspace = nullptr;
   if (workspaceSize > 0) {
       workspace_tensor = at::empty({static_cast<int64_t>(workspaceSize)}, 
                                         x.options().dtype(at::kByte));
       workspace = workspace_tensor.data_ptr();
   }
   
   // 执行算子
   ret = aclnnAddCustom(workspace, workspaceSize, executor, stream);
   ```

2. **torch.library 注册**
   ```cpp
   TORCH_LIBRARY(npu_custom, m) {
       m.def("add_custom(Tensor x, Tensor y) -> Tensor");
   }
   
   TORCH_LIBRARY_IMPL(npu_custom, PrivateUse1, m) {
       m.impl("add_custom", npu_add_custom);
   }
   ```

### test_add_custom.py

Eager 模式调用：
```python
import torch
import torch_npu

# 加载自定义算子库
torch.ops.load_library("libnpu_custom_ops.so")

# 创建输入张量
x = torch.rand([8, 2048], device='npu', dtype=torch.float16)
y = torch.rand([8, 2048], device='npu', dtype=torch.float16)

# 调用自定义算子
output = torch.ops.npu_custom.add_custom(x, y).cpu()

# 验证结果
expected = x.cpu() + y.cpu()
assert torch.allclose(output, expected, rtol=1e-3)
```

## 对比原始方式

| 特性 | PTA 源码编译 | CppExtension |
|------|-------------|--------------|
| 编译时间 | 1-2 小时 | 几分钟 |
| 环境影响 | 替换 torch-npu | 独立扩展 |
| ACLNN 接口 | ✅ | ✅ |
| 维护成本 | 高 | 低 |

## 注意事项

1. 确保环境变量 `ASCEND_HOME_DIR` 或 `ASCEND_OPP_PATH` 已正确设置
2. 如果编译失败，检查 CANN 头文件和库文件路径是否正确
3. 自定义算子库必须安装在 `$ASCEND_OPP_PATH/vendors/customize/op_api/lib/` 目录

## 更新说明

| 时间 | 更新事项 |
|------|---------|
| 2025/03/02 | 修复 setup.py 缺少自定义算子库路径 |
| 2025/03/02 | 保留 ACL -NN 接口调用方式 |
