# Ascify
## 概述
Ascify 工具致力于解决跨平台开发中的核心挑战：让基于 GPU平台（CUDA）开发的代码，能够以尽可能小的修改成本，高效迁移到 NPU 平台上运行，真正实现“一次编写，多处运行”的开发愿景
## 使用流程以及约束说明
### 使用流程
1. 使用Ascify工具将CUDA的.cu文件转换为对应的.asc文件
2. 按照Host转换指南修改对应的.asc文件
3. 参考Roll算子样例工程，配置Pytorch框架，注册对应Ascend C的算子，并调用对应算子函数
### 约束说明
1. NPU环境(David)
2. hipify版本：7.1.1（Release版本）
3. llvm版本：18.1.8
4. CUDA版本：12.1.0
5. cmake>=3.24.2
6. 当前Ascify工具不支持识别`#if defined(xxx) #else`，用户在使用工具前只能保留`#if`或者`#else`中的代码，否则会重复定义  
## Kernel侧转换指南
要构建并使用 Ascify 工具，请运行以下命令：
```bash
cd ascify
mkdir build
cd build

# 可选依赖：cmake>=3.24.2；llvm=18.1.8；cuda=12.1.0
export PATH=/<cmake install>/bin:$PATH
export PATH=/<llvm install>/bin:$PATH
export PATH=/<cuda install>/bin:$PATH

# 编译并将工具安装到您希望执行的目录
cmake -DCMAKE_INSTALL_PREFIX=../output -DCMAKE_BUILD_TYPE=Release ../
make -j install

# 快速开始
./ascify -o <file>.asc --o-stats=<file>.csv <file>.cu

# 查看 ascify 支持的功能选项，包括由 Clang 创建的默认选项
./ascify --help
```

## Host侧转换指南
在执行完Kernel侧代码转换后，会得到NPU平台下的.asc文件，用户需要按照如下步骤修改对应.asc文件的代码，确保代码可以在NPU侧正常运行：
### 注释项
+ 涉及到CUDA的头文件：
  ```cpp
  // #include <ATen/cuda/detail/IndexUtils.cuh>
  // #include <ATen/cuda/CUDAApplyUtils.cuh>
  // #include <ATen/cuda/CUDAContext.h>
  ```
+ 包含使用cuda且与要修改算子无关的核函数
  ```cpp
  // C10_LAUNCH_BOUNDS_1(cuda::getApplyBlockSize())
  // C10_LAUNCH_BOUNDS_2(cuda::getApplyBlockSize(), cuda::getApplyBlocksPerSM())
  // TORCH_CHECK(cuda::getApplyGrid(N, dim_grid, in_tensor.get_device()), "unable to get dim grid");
  
  /*
  ...
  global void kernel_pointwise_flip_apply2
  ...
  */
  ```
+ `AT_DISPATCH_ALL_TYPES_AND`中的`C10_CUDA_KERNEL_LAUNCH_CHECK();`
+ 注释掉dim3相关（暂时保留）
### 新增项
+ SIMT启动核函数（暂时保留）
  ```cpp
    template
    global aicore void roll_asc_kernel_func(const gm scalar_t* in_tensor, gm scalar_t* out_tensor,
                                            int64_t N, int64_t roll_dim, int64_t start, int64_t size,
                                            int64_t stride, int64_t total_dims)
    {
        asc_vf_call<roll_asc_kernel<scalar_t>>(dim3{128}, in_tensor, out_tensor, N, roll_dim, start, size, stride, total_dims);
    }
  
  ```
+ 控制启动核数的vector，获取的NPU流，置于调用核函数之前
  ```cpp
    const std::vector<uint32_t> BLOCK_DIM_LIST = {8};
    auto acl_stream = c10_npu::getCurrentNPUStream().stream(false);
    ...
    AT_DEIPATCH_ALL_TYPES_AND
    ...
  ```
+ 为避免命名冲突，应在对应的算子头文件中引入命名空间。推荐的做法是：创建一个新的头文件来定义命名空间，然后在算子文件中通过`#include`包含它
    ```cpp
    TensorTransformations.h
    roll(...) ->at::native::roll(...)
    ```
### 变更项
+ 替换`blockIdx`为`asc_get_block_idx()`，示例如下：
  ```cpp
  // int64_t linear_index = ((int64_t) blockIdx.x) * blockDim.x + threadIdx.x;
  int64_t linear_index = asc_get_block_idx() * blockDim.x + threadIdx.x;
  ```
+ 替换核函数名称为对应asc的核函数名称（暂时保留）
  ```cpp
  // __global__ void roll_cuda_kernel(
  __simt_vf__ void roll_asc_kernel(
  ```
+ 替换Pytorch调用函数名称
  ```cpp
  // Tensor roll_cuda(const Tensor& self, IntArrayRef shifts, IntArrayRef dims) {
  Tensor roll_asc(const Tensor& self, IntArrayRef shifts, IntArrayRef dims) {
  ```
+ 替换`AT_DISPATCH_ALL_TYPES_AND`相关内容：
  + 替换`AT_DISPATCH_ALL_TYPES_AND_XXX` 为 `AT_DISPATCH_ALL_TYPES_AND`
  + 替换`at::ScalarType::Half, at::ScalarType::Bool, at::ScalarType::BFloat16, at::ScalarType::ComplexHalf`为`at::ScalarType::Bool`
  + 替换`AT_DISPATCH_ALL_TYPES_AND`中调用的CUDA核函数名称为ASC对应函数名，以及修改流为NPU的流
    ```cpp
      AT_DISPATCH_ALL_TYPES_AND(
      // at::ScalarType::Half, at::ScalarType::Bool, at::ScalarType::BFloat16,
      // at::ScalarType::ComplexHalf,
      at::ScalarType::Bool,
      in_tensor.scalar_type(), "roll_cuda",
      [&] {
      roll_asc_kernel_func<scalar_t><<<BLOCK_DIM_LIST[0], nullptr, acl_stream>>>(
      // roll_cuda_kernel<<<dim_grid, dim_block, 0, at::cuda::getCurrentCUDAStream()>>>(
      in_tensor.const_data_ptr<scalar_t>(), out_tensor.mutable_data_ptr<scalar_t>(), N,
      ...
      });
    ```

