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
├── add_custom_op.cpp     # C++ 扩展实现，调用 ACLNN 接口
├── setup.py              # 编译脚本
├── test_eager.py         # Eager 模式测试
├── test_graph.py         # Graph 模式测试（torch.compile）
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
   # Eager 模式
   python3 test_eager.py
   
   # Graph 模式
   python3 test_graph.py
   ```

## 代码说明

### add_custom_op.cpp

核心实现文件，包含：

1. **ACLNN 接口调用**
   ```cpp
   aclnnAddCustomGetWorkspaceSize(acl_x, acl_y, acl_result, &workspaceSize, &executor);
   aclnnAddCustom(workspace, workspaceSize, executor, stream);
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

### test_eager.py

Eager 模式调用：
```python
output = torch.ops.npu_custom.add_custom(x.npu(), y.npu())
```

### test_graph.py

图模式需要额外注册：

1. **Meta 函数** - 用于 shape 推导
   ```python
   @torch.library.impl(m.m, "npu_custom.add_custom")
   def npu_add_custom_meta(x, y):
       return torch.empty_like(x)
   ```

2. **GE Converter** - 用于转换为 GE 计算图
   ```python
   @register_fx_node_ge_converter(torch.ops.npu_custom.add_custom.default)
   def convert_npu_add_custom(x, y, z=None, meta_outputs=None):
       return torchair.ge.custom_op("AddCustom", inputs={"x": x, "y": y}, outputs=['z'])
   ```

## 对比原始方式

| 特性 | PTA 源码编译 | CppExtension |
|------|-------------|--------------|
| 编译时间 | 1-2 小时 | 几分钟 |
| 环境影响 | 替换 torch-npu | 独立扩展 |
| 图模式支持 | 自动 | 需注册 converter |
| 维护成本 | 高 | 低 |

## 注意事项

1. 确保环境变量 `ASCEND_HOME_DIR` 或 `ASCEND_OPP_PATH` 已正确设置
2. 图模式需要安装 `torchair` 库
3. 如果编译失败，检查 CANN 头文件和库文件路径是否正确

## 更新说明

| 时间 | 更新事项 |
|------|---------|
| 2025/02/27 | 新增 CppExtension 方式样例 |
