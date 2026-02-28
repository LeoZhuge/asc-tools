/**
 * Copyright (c) 2025 Huawei Technologies Co., Ltd.
 * This program is free software, you can redistribute it and/or modify it under the terms and conditions of
 * CANN Open Software License Agreement Version 2.0 (the "License").
 * Please refer to the License for details. You may not use this file except in compliance with the License.
 * THIS SOFTWARE IS PROVIDED ON AN "AS IS" BASIS, WITHOUT WARRANTIES OF ANY KIND, EITHER EXPRESS OR IMPLIED,
 * INCLUDING BUT NOT LIMITED TO NON-INFRINGEMENT, MERCHANTABILITY, OR FITNESS FOR A PARTICULAR PURPOSE.
 * See LICENSE in the root of the software repository for the full text of the License.
 */

#include <torch/extension.h>
#include <torch_npu/csrc/core/npu/NPUStream.h>
#include <torch_npu/csrc/core/npu/NPUVariables.h>
#include <aclnn_op.h>

// 获取 ACL tensor
static aclTensor* GetAclTensor(const at::Tensor& tensor, aclTensorDesc* desc = nullptr) {
    return torch_npu::NPUBridge::GetNpuStorageImpl(tensor)->GetNpuTensor();
}

at::Tensor npu_add_custom(const at::Tensor& x, const at::Tensor& y) {
    // 创建输出 tensor
    at::Tensor result = at::empty_like(x);
    
    // 获取 ACL tensor
    aclTensor* acl_x = GetAclTensor(x);
    aclTensor* acl_y = GetAclTensor(y);
    aclTensor* acl_result = GetAclTensor(result);
    
    // 获取 workspace 大小
    uint64_t workspaceSize = 0;
    aclOpExecutor* executor = nullptr;
    aclnnStatus ret = aclnnAddCustomGetWorkspaceSize(acl_x, acl_y, acl_result, 
                                                       &workspaceSize, &executor);
    if (ret != ACL_SUCCESS) {
        AT_ERROR("aclnnAddCustomGetWorkspaceSize failed, ret: ", ret);
    }
    
    // 分配 workspace
    void* workspace = nullptr;
    at::Tensor workspace_tensor;
    if (workspaceSize > 0) {
        workspace_tensor = at::empty({static_cast<int64_t>(workspaceSize)}, 
                                      x.options().dtype(at::kByte));
        workspace = workspace_tensor.data_ptr();
    }
    
    // 获取当前 stream
    auto stream = c10_npu::getCurrentNPUStream();
    
    // 执行算子
    ret = aclnnAddCustom(workspace, workspaceSize, executor, stream);
    if (ret != ACL_SUCCESS) {
        AT_ERROR("aclnnAddCustom failed, ret: ", ret);
    }
    
    return result;
}

// 使用 torch.library 注册自定义算子
TORCH_LIBRARY(npu_custom, m) {
    m.def("add_custom(Tensor x, Tensor y) -> Tensor");
}

TORCH_LIBRARY_IMPL(npu_custom, PrivateUse1, m) {
    m.impl("add_custom", npu_add_custom);
}

// Python 绑定
PYBIND11_MODULE(TORCH_EXTENSION_NAME, m) {
    m.def("npu_add_custom", &npu_add_custom, "Add custom operator on NPU");
}
