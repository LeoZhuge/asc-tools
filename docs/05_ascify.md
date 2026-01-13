# ascify
## 概述
ascify工具致力于解决跨平台开发中的核心挑战：让基于GPU平台（CUDA）开发的代码，能够以尽可能小的修改成本，高效迁移到NPU平台上运行，真正实现“一次编写，多处运行”的开发愿景。

本工具使用流程如下：
1. 按照[Kernel侧代码转换](#kernel侧代码转换)，使用ascify工具将CUDA的.cu文件转换为对应的.asc文件。
2. 按照[Host侧代码转换](#host侧代码转换)修改对应的.asc文件。
3. 按照[直调方式验证指导](#直调方式验证指导)验证对应的.asc文件中转换后的核函数功能是否正确。
4. 按照[PyTorch验证指导](#pytorch验证指导可选)（可选），注册自定义Ascend C的算子，接入PyTorch框架。

## 安装依赖
以下所列仅为本开源仓源码编译用到的依赖。
### 支持的产品型号
+ Ascend 950PR/Ascend 950DT
### 外部依赖
+ LLVM版本：18.1.8
+ CUDA版本：12.1.0
+ cmake版本：>=3.24.2
#### LLVM安装说明
下载[LLVM](https://github.com/llvm/llvm-project/releases)源码，编译和安装。参考步骤如下:

```bash
#解压并进入llvm-18.1.8目录
cd llvm-18.1.8
mkdir build
cd build
cmake -DCMAKE_INTSALL_PREFIX=/usr/lib/llvm-18 -DLLVM_TARGETS_TO_BUILD="x86" -DLLVM_ENABLE_PROJECTS="clang" -DLLVM_INCLUDE_TESTS=OFF -DCMAKE_BUILD_TYPE=Release ../llvm
make -j8 install
```

#### CUDA安装说明
请按[CUDA](https://developer.nvidia.com/cuda-toolkit-archive)官网步骤安装。
## 环境准备
本工具依赖CANN Toolkit开发套件包
### CANN Toolkit包安装说明
请根据操作系统架构，参考[环境准备](./00_quick_start##环境准备)，完成下载安装对应CANN Toolkit包，配置环境变量，下载源码。
## Kernel侧代码转换
### 工具使用
#### 约束说明
当前ascify工具不支持`#if`宏定义语法，比如`#if defined(xxx) #else #endif`等，用户在使用工具前需要将相关代码进行改造，否则工具会出现转换报错。

例如，原始的.cu文件中的代码为：
```cpp
#if defined(USE_ROCM)
template <typename scalar_t>
C10_LAUNCH_BOUNDS_1(cuda::getApplyBlockSize())
__global__ void roll_cuda_kernel(...)
{
...
}
}#else*/
template <typename scalar_t>
C10_LAUNCH_BOUNDS_1(cuda::getApplyBlockSize())
__global__ void roll_cuda_kernel(...)
...
#endif
```

修改后的代码为：
```cpp
/*
#if defined(USE_ROCM)
template <typename scalar_t>
C10_LAUNCH_BOUNDS_1(cuda::getApplyBlockSize())
__global__ void roll_cuda_kernel(...)
{
...
}
}#else*/
template <typename scalar_t>
C10_LAUNCH_BOUNDS_1(cuda::getApplyBlockSize())
__global__ void roll_cuda_kernel(...)
...
// #endif
```
#### 依赖软件的Linux环境变量配置
```bash
export PATH=${cmake install}/bin:$PATH
export PATH=${llvm install}/bin:$PATH
export PATH=${cuda install}/bin:$PATH
```
+ ${cmake install}：cmake安装路径，例：/usr/opt/cmake-3.24.2
+ ${llvm install}：llvm安装路径，例：/usr/lib/llvm-18
+ ${cuda install}：cuda安装路径，例：/usr/local/cuda-12.1
####  ascify工具编译和安装
在本项目根目录下执行如下命令，进行工具的编译和安装，${output}目录下成功生成二进制文件ascify代表安装成功。
```bash
cd ascify
mkdir build
cd build
mkdir ${output}
# 编译并将ascify工具安装到${output}目录
cmake -DCMAKE_INSTALL_PREFIX=${output} -DCMAKE_BUILD_TYPE=Release ../
# 安装ascify工具
make -j install
```
+ ${output}目录：ascify转换工具的安装目录


####  ascify使用
切换到${output}目录，执行以下命令，将`${src}.cu`算子文件转换为`${dst}.asc`算子文件。其中，`-o`选项是必选的；如果需要生成报告，需要增加`--o-stats`选项，报告的默认存放路径是工具安装目录，即上述的`${output}`目录。此外，用户也可以通过修改`${sta}`指定报告文件生成路径，输入输出文件路径同理。

```bash
# 指定生成${sta}.csv报告
./ascify -o ${dst}.asc --o-stats=${sta}.csv ${src}.cu
```
+ ${dst}：表示输出的asc算子文件名
+ ${sta}：表示输出的csv报告文件名
+ ${src}：表示输入的cu算子文件名
  
ascify选项说明：

| 选项 | 取值 | 说明 | 可选/必选 |
|:-----|:-----|:-----|:------|
| -o | ${dst}.asc | 表示转换后输出的asc算子文件 | 必选    |
| --o-stats | ${sta}.csv | 表示转换后输出的csv报告文件 | 可选    |

此外，用户可以使用`--help`，打印当前工具支持的option选项信息。

#### ascify报告说明
使用ascify生成的报告说明文件为`${sta}.csv`，用户可以自行查看相关转换报告，重点关注CONVERTED CUDA ref name:count:line下显示的已转换API信息，和UNCONVERTED CUDA ref name:count:line下显示的未转换API信息。

完整的报告字段说明如下：
```bash
# 已转换次数
CONVERTED refs count
# 未转换次数
UNCONVERTED refs count
# 转换次数占比
CONVERSION %
# 转换大小
REPLACED byte
# 总扫描大小
TOTAL bytes
# 已转换行数
CHANGED lines of code
# 总扫描行数
TOTAL lines of code
# 转换大小比例
CODE CHANGED (in bytes) %
# 转换行数比例
CODE CHANGED (in lines) %
# 转换耗时
TIME ELAPSED
# 已转换的API类型
CONVERTED CUDA ref type
# 已转换的API所属
CONVERTED CUDA API
# 已转换的API名字：次数：位置
CONVERTED CUDA ref name:count:line
# 未转换的API类型
UNCONVERTED CUDA ref type
# 未转换的API所属
UNCONVERTED CUDA API
# 未转换的API名字：次数：位置
UNCONVERTED CUDA ref name:count:line
```
## Host侧代码转换

在执行完Kernel侧代码转换后，会得到NPU平台下的`${dst}.asc`文件，用户需要按照如下步骤修改对应`${dst}.asc`文件的代码，确保代码可以在NPU侧正常运行。

以PyTorch中roll算子代码修改为例。PyTorch中roll算子代码可以参考[TensorTransformations.h](https://github.com/pytorch/pytorch/blob/main/aten/src/ATen/native/TensorTransformations.h)，以及[TensorTransformations.cu](https://github.com/pytorch/pytorch/blob/main/aten/src/ATen/native/cuda/TensorTransformations.cu)。


开发者需要手动注释`${dst}.asc`文件中的如下Host代码，否则会引入编译问题。
+ 注释原本和调用核函数无关的CUDA头文件。
  ```cpp
  // #include <ATen/cuda/detail/IndexUtils.cuh>
  // #include <ATen/cuda/CUDAApplyUtils.cuh>
  // #include <ATen/cuda/CUDAContext.h>
  ```
+ 注释包含使用`cuda::xxx`的函数，以及与要修改算子无关的其它核函数，比如roll算子中调用的核函数为`roll_cuda_kernel`，其所在的文件为`TensorTransformations.asc`。那么该文件中其它的无关核函数需要注释掉，如`flip_cuda_kernel`和`kernel_pointwise_flip_apply2`等。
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
+ 注释掉CUDA相关的宏，比如`C10_CUDA_KERNEL_LAUNCH_CHECK()`。


## 直调方式验证指导
在[使用ascify工具](#ascify使用)完成文件转换后，会得到NPU平台下的`${dst}.asc`文件，用户需要按照如下步骤，使用`<<<>>>>`直调核函数的方式验证转换后的核函数代码在NPU侧是否正常运行。
### 步骤1：创建文件，引入头文件
创建进行调用核函数的`${launch}.asc`文件，和`${dst}.asc`同一目录下，`${launch}`是用户自定义的文件名。在自定义的`${launch}.asc`文件引入如下头文件：
```cpp
#include "acl/acl.h"
#include "${dst}.asc"
```

### 步骤2：调整头文件以及代码
注释掉`${dst}.asc`和核函数无关的头文件以及宏，注释掉`${dst}.asc`调用的核函数之外的代码。

以roll算子为例：
1. 注释掉和核函数无关的头文件以及宏
    ```cpp
    // #include <Aten/native/TensorTransformations.h>
    // ...
    // include <vector>
    ```
2. 调用的核函数名为`roll_cuda_kernel`，除此之外的代码都要注释，包括核函数上的宏比如`C10_LAUNCH_BOUNDS_1`
    ```cpp
    template<typename scalar_t>
    // C10_LAUNCH_BOUNDS_1(xxx)
    __global__ void roll_cuda_kernel(
        const int* in_tensor,
        int* out_tensor,
        int64_t N,
        int64_t roll_dim,
        int64_t start,
        int64_t size,
        int64_t stride,
        int64_t total_dims) {
        int64_t linear_index = blockIdx.x * blockDim.x + threadIdx.x;
        if (linear_index >= N) {
            return;
        }
        ...
    }
    ```
### 步骤3：编写Host侧代码调用核函数
Host侧代码主要流程有：Host侧数据准备，调用核函数，精度验证。

调用核函数的必选参数包括：
+ `gridDim`用来配置当前启动的网络在各个维度上有多少个线程块构成
+ `blockDim`用来配置线程块中在各个维度上有多少个线程
+ `sharedMem`为预留参数，只占位
+ `stream`为NPU流

参数约束说明：
+ `gridDim.x,gridDim.y,gridDim.z`的范围为[1,65535]，默认为1。
+ `blockDim.x,blockDim.y,blockDim.z`的范围为[1,2048]，并且需要满足`blockDim.x * blockDim.y * blockDim.z <= LAUNCH_BOUND`。如果需要设置`LAUNCH_BOUND`，可以使用`__launch_bounds__(N)`设置最大线程数，`N`的范围为[1,2048]，最大线程数默认为1024。

更多核函数调用相关信息，可参考[附录](#附录)中roll算子代码示例。
```cpp
at::native::roll_cuda_kernel<<<gridDim, blockDim, 255, stream>>>(...)
```
### 步骤4：编译运行
命令会生成可以运行的文件，命令如下：


```bash
CANN_PATH="${cann install path}/cann/"
/${cann install path}/cann/bin/bisheng \
  -x dpp --cce-aicore-arch=dav-c310-vec \
  -std=c++17 \
   ${dst}.asc \
  -I${CANN_PATH}/include \
  -I${CANN_PATH}/include/ascendc/host_api \
  -I${CANN_PATH}/compiler/ascendc/include/highlevel_api \
  -I${CANN_PATH}/compiler/tikcpp/tikcfw \
  -I${CANN_PATH}/compiler/tikcpp/tikcfw/lib \
  -I${CANN_PATH}/compiler/tikcpp/tikcfw/lib/matmul \
  -I${CANN_PATH}/compiler/tikcpp/tikcfw/impl \
  -I${CANN_PATH}/compiler/tikcpp/tikcfw/interface \
  -L${CANN_PATH}/lib64 \
  -lascendc_runtime \
  -lascendcl \
  -lruntime \
  -lregister \
  -lerror_manager \
  -lprofapi \
  -lascendalog \
  -lmmpa \
  -lascend_dump \
  -lc_sec \
  -lstdc++ \
  -o ${execute}.out
```
其中，用户需要自定义修改的参数如下：
+ ${cann install path}：用户安装CANN Tookit软件包的路径
+ ${dst}.asc：用户使用工具转换后的.asc文件
+ ${execute}.out：用户自定义可执行文件的文件名

运行命令如下：
```bash
./${execute}.out
```
用户可以通过精度验证结果，判断算子功能是否正常。




## PyTorch验证指导（可选）
针对PyTorch的自定义算子编译运行包含如下步骤：
+ 完成PyTorch入口和自定义算子文件的实现
+ 编译算子的二进制文件
+ 调用执行自定义算子

本章节以roll算子为例，介绍详细的验证操作步骤：

### 步骤1. 搭建工程文件
用户需要额外创建自定义PyTorch算子工程，以roll算子为例，工程组织结构如下，其中`TensorTransformation.asc`是使用工具得到的`${dst}.asc`。
```
├── TensorTransformation.asc            # 用户使用工具转换roll算子的.cu文件后得到的文件，即${dst}.asc
├── pytorch_simt_extension.asc          # 自定义PyTorch算子实现，并注册到PyTorch库中
├── CMakeLists.txt                      # CMake构建脚本
├── run_op.py                           # 程序入口，启动PyTorch，调用自定义roll算子
```
### 步骤2：重写Host侧调用接口
开发者需要按照如下的步骤修改`${dst}.asc`文件：
1.  删除或者注释Host侧原本算子相关函数，用户自行编码调用算子核函数。  
    比如仿照[TensorTransformations.cu](https://github.com/pytorch/pytorch/blob/main/aten/src/ATen/native/cuda/TensorTransformations.cu)
    中`roll_cuda`函数，实现自己的算子调用函数，将函数中和算子逻辑不相关的CUDA的代码可以删除或者改写。
    ```cpp
    Tensor roll_asc(const Tensor& self, IntArrayRef shifts, IntArrayRef dims) {
        //    if (dims.size() != 1 || shifts.size() != 1) {
        //    return roll_common(self, shifts, dims); 
        //    } 
        ...
        if( start < 0 ) start = start + size;
        //    dim3 dim_block = cuda::getApplyBlock();
        //    #if defined(USE_ROCM)
        //    const int num_mp = at::cuda::getCurrentDeviceProperties()->multiProcessorCount;
        //    // Given a thread block size of 512, we launch with 4 blocks per SM/CU
        //    dim3 dim_grid(num_mp * 4);
        //    #else
        //    dim3 dim_grid;
        //    TORCH_CHECK(cuda::getApplyGrid(N, dim_grid, in_tensor.get_device()), "unable to get dim grid");
        //    #endif
        
        auto total_dims = in_tensor.dim();
        
        AT_DISPATCH_ALL_TYPES_AND_COMPLEX_AND4(...)
        return out_tensor;
    }
    ```

2.  修改函数中`dim3`的定义  
    Host侧调用`<<<>>>`编写代码时遵循Ascend C中`dim3`的定义
    ```cpp
    dim3 gridDim(1, 1, 1);
    dim3 blockDim(32 * 4, 1, 1);
    ```
    参数约束说明：
    +  `gridDim.x,gridDim.y,gridDim.z`的范围为[1,65535]，默认为1。
    + `blockDim.x,blockDim.y,blockDim.z`的范围为[1,2048]，并且需要满足`blockDim.x * blockDim.y * blockDim.z <= LAUNCH_BOUND`。如果需要设置`LAUNCH_BOUND`，可以使用`__launch_bounds__(N)`设置最大线程数，`N`的范围为[1,2048]，最大线程数默认为1024。

3.  修改函数中`stream`的定义  
    Host侧调用`<<<>>>`编写代码时遵循Ascend C中`stream`的定义
    ```cpp
    auto acl_stream = c10_npu::getCurrentNPUStream().stream(false);
    ```
4. 修改`AT_DISPATCH_ALL_TYPES_AND`相关内容：
    + 修改`AT_DISPATCH_ALL_TYPES_AND_XXX`为`AT_DISPATCH_ALL_TYPES_AND`
    + 注释或者删除不支持的数据类型，比如roll算子中需要做如下修改：
      ```cpp
      // at::ScalarType::Half, at::ScalarType::Bool, at::ScalarType::BFloat16, at::ScalarType::ComplexHalf
      at::ScalarType::Bool # (暂时不支持Bool以外的类型)
      ```
    + 修改`AT_DISPATCH_ALL_TYPES_AND`中调用的核函数中的流为使用NPU的流
      ```cpp
        AT_DISPATCH_ALL_TYPES_AND(
        // at::ScalarType::Half, at::ScalarType::Bool, at::ScalarType::BFloat16,
        // at::ScalarType::ComplexHalf,
        at::ScalarType::Bool,
        in_tensor.scalar_type(), "roll_cuda",
        [&] {
        roll_asc_kernel_func<<<dim_grid, dim_block ,0 ,acl_stream>>>(
        // roll_cuda_kernel<<<dim_grid, dim_block, 0, at::cuda::getCurrentCUDAStream()>>>(
        ...
        });
      ```

### 步骤3. 引入头文件
用户需要在样例工程中的`pytorch_simt_extension.asc`文件，引入如下头文件，其中`TensorTransformations.asc`需要替换为用户使用工具转换后得到`${dst}.asc`。
```cpp
#include <torch/extension.h>
#include "torch_npu/csrc/core/npu/NPUStream.h"
#include "TensorTransformations.asc" 
```
### 步骤4. 编写PyTorch自定义算子的实现
在样例中的`pytorch_simt_extension.asc`文件中，通过调用`${dst}.asc`文件中对应的核函数实现PyTorch自定义算子。
```cpp
namespace ascendc_simt_ops {
at::Tensor roll(const at::Tensor &input, const at::IntArrayRef shifts, at::IntArrayRef dims) {
    ...
    // 调用${dst}.asc文件中的入口函数
    at::native::roll_asc(input, shifts, dims);
    ...
}
}
```

### 步骤5. 将自定义算子注册到PyTorch库
在样例中的`pytorch_simt_extension.asc`，使用`TORCH_LIBRARY`宏注册自定义roll算子，算子位于命名空间`ascendc_ops`中。
``` cpp 
namespace ascendc_simt_ops {
at::Tensor roll(const at::Tensor &input, const at::IntArrayRef shifts, at::IntArrayRef dims) {
    ...
}
TORCH_LIBRARY(ascendc_ops, m) {  // 命名空间ascendc_ops，m是torch::Library对象
  m.def("roll", &ascendc_simt_ops::roll); // 将roll算子和方法&ascendc_simt_ops::roll进行绑定
}
}// namespace   
``` 

### 步骤6.编译链接生成.so文件
编译命令可参考如下：
```bash
#!/bin/bash
# 设置变量
CANN_PATH="${cann install path}/cann"
TORCH_PATH="/home/anaconda3/lib/python3.8/site-packages/torch"
TORCH_NPU_PATH="/home/anaconda3/lib/python3.8/site-packages/torch_npu"
PYTHON_PATH="/home/anaconda3/include/python3.8"
CCCL_PATH="./usr/local/cuda-12.1/targets/x86_64-linux"

BISHENG="${CANN_PATH}-8.5.0/bin/bisheng"
SOURCE="./pytorch_simt_extension.asc"
OUTPUT="./pytorch_simt_extension.asc.o"

# 执行编译命令
$BISHENG \
    -Dascendc_pytorch_EXPORTS \
    -fPIC \
    -x dpp \
    -std=c++17 \
    --cce-aicore-arch=dav-c310-vec \
    -D_GLIBCXX_USE_CXX11_ABI=0 \
    -I${TORCH_PATH}/include/ \
    -I${TORCH_PATH}/include/torch/csrc/api/include/ \
    -I${PYTHON_PATH}/ \
    -I${TORCH_NPU_PATH}/include/ \
    -I${CCCL_PATH}/lib/cmake/libcudacxx/include \
    -I${CCCL_PATH}/include \
    -I${CANN_PATH}/include \
    -I${CANN_PATH}/include/ascendc/host_api \
    -I${CANN_PATH}/compiler/ascendc/include/highlevel_api \
    -I${CANN_PATH}/compiler/tikcpp/tikcfw \
    -I${CANN_PATH}/compiler/tikcpp/tikcfw/lib \
    -I${CANN_PATH}/compiler/tikcpp/tikcfw/lib/matmul \
    -I${CANN_PATH}/compiler/tikcpp/tikcfw/impl \
    -I${CANN_PATH}/compiler/tikcpp/tikcfw/interface \
    -MD \
    -MT "$OUTPUT" \
    -MF "${OUTPUT}.d" \
    -o "$OUTPUT" \
    -c "$SOURCE"
```
用户需要自行修改命令中的路径为实际环境中的路径。
+ `CANN_PATH`：CANN Tookit包安装路径
+ `TORCH_PATH`：Torch安装路径
+ `PYTHON_PATH`：Python安装路径
+ `SOURCE`：自定义算子的实现文件，即样例中的`pytorch_simt_extension.asc`文件
+ `CCCL_PATH`：CCCL库的路径，定义为CUDA安装路径中 targets 子目录下的对应目录。完整路径范式为：`${cuda_install_root}/targets/${target_triple}`，其中`${target_triple}`标识了目标操作系统与架构，比如x86_64-linux。
+ `OUTPUT`：编译输出的文件名

将.o链接生成.so文件，链接命令参考如下：
```bash
#!/bin/bash
# 设置变量
CANN_PATH="${cann install path}/cann"
TORCH_PATH="/home/anaconda3/lib/python3.8/site-packages/torch"
TORCH_NPU_PATH="/home/anaconda3/lib/python3.8/site-packages/torch_npu"
BISHENG="${CANN_PATH}-8.5.0/bin/bisheng"
OUTPUT="libascendc_pytorch.so"
OBJECT="./pytorch_simt_extension.asc.o"

#链接命令
$BISHENG -shared \
    -o "$OUTPUT" \
    "$OBJECT" \
    -Wl,-rpath, \
    -L"${TORCH_PATH}/lib" \
    -ltorch -ltorch_cpu -lc10 \
    -L"${TORCH_NPU_PATH}/lib" \
    -ltorch_npu
```
参数说明：
+ `OBJECT`：与编译命令中的.o文件路径一致
+ `OUTPUT`：输出的.so的文件名

编译链接成功，会在目录下产生对应自定义算子的.so文件。

### 步骤7. 编写Python调用程序
可以参考以下示例编写Python调用函数（对应示例工程中的`run_op.py`文件），其中`torch.ops.load_library`中需要填写步骤5中编译出的.so文件。

主要步骤是：
+ 生成输入数据
+ 数据迁移到NPU中，即`x_npu = x.npu()`
+ 调用自定义的算子，即`output = torch.ops.ascendc_ops.roll(x_npu, [1], [1])`
+ 精度验证，可以调用Torch原生接口进行结果比对
```py
  # 引入头文件
  import torch
  import torch_npu
  import numpy as np
  from torch_npu.testing.testcase import TestCase, run_tests
  # 加载二进制文件
  torch.npu.config.allow_internal_format = False
  torch.ops.load_library('./libascendc_pytorch.so')
  class TestAscendCOps(TestCase):
    def test_roll_custom_ops_float(self):
        x = torch.arange(128, dtype=torch.int32).reshape(4, 32)
        x_npu = x.npu()
        output = torch.ops.ascendc_ops.roll(x_npu, [1], [1])
        print(output)
        cpuout = torch.roll(x, shifts=1, dims=1)
        print(cpuout)
        self.assertRtolEqual(output, cpuout)  
  if __name__ == '__main__':
    run_tests()
```
### 步骤8.运行Python调用函数，进行验证
```shell
python run_op.py
```


## 附录
以roll算子为例，直调方式代码组织结构如下：
```
├── roll.asc                            # 用户使用工具转换roll算子.cu文件后的文件，即${dst}.asc
├── roll_include.asc                    # 用户自定义的算子调用文件，即${launch}.asc文件
├── golden.py                           # 启动PyTorch，调用roll算子产生真实数据
```

在当前roll算子样例中，用户需要先运行golden.py产生golden_result.txt，再进行编译运行。

roll.asc
```cpp
namespace at::native{
    template<typename scalar_t>
    __global__ void roll_cuda_kernel(
        const scalar_t* in_tensor,
        scalar_t* out_tensor,
        int64_t N,
        int64_t roll_dim,
        int64_t start,
        int64_t size,
        int64_t stride,
        int64_t total_dims) {
        int64_t linear_index = blockIdx.x * blockDim.x + threadIdx.x;
        if (linear_index >= N) {
            return;
        }
        int64_t roll_dim_idx = linear_index % (stride * size) / stride;
        int64_t source_idx = 0;
        if( roll_dim_idx >= (size - start) ) {
            source_idx = linear_index - ((size - start) * stride);
        } else {
            source_idx = linear_index + (start * stride);
        }
        out_tensor[linear_index] = in_tensor[source_idx];
    }
}
```

roll_include.asc
```cpp
#include "roll.asc"
#include "acl/acl.h"
#include <iostream>
#include <fstream>
#include <vector>
#include <string>
#include <sstream>
#include <cstdlib>
// 从文本文件读取（读取golden_result.txt的扁平化形式部分）
std::vector<int> readFromTextFile(const std::string& filename) {
    std::vector<int> data;
    std::ifstream file(filename);
    std::string line;
    bool inFlatSection = false;
    while (std::getline(file, line)) {
        // 寻找"扁平化形式"部分
        if (line.find("扁平化形式") != std::string::npos) {
            inFlatSection = true;
            continue;
        }
        if (inFlatSection) {
            if (line.empty()) continue;
            size_t colonPos = line.find(':');
            if (colonPos != std::string::npos) {
                std::string dataStr = line.substr(colonPos + 1);
                std::stringstream ss(dataStr);
                int value;
                while (ss >> value) {
                    data.push_back(value);
                }
            }
        }
    }
    file.close();
    return data;
}


template <typename T>
bool golden(std::vector<T>& actual, std::vector<T>& expected) {
    bool all_match = true;
    size_t mismatch_count = 0;
    // 逐元素比较，只输出第一个不匹配
    for (size_t i = 0; i < actual.size(); ++i) {
        if (actual[i] != expected[i]) {
            std::cout << "✗ FAIL: 第 " << i << " 个元素不匹配" << std::endl;
            std::cout << "  actual[" << i << "] = " << actual[i] << std::endl;
            std::cout << "  expected[" << i << "] = " << expected[i] << std::endl;
            return false;
        }
    }
    std::cout << "✓ PASS: 所有 " << actual.size() << " 个元素匹配" << std::endl;
   return true;
}

int main() {
    int threadNum = 32;
    int blockNum = 4;
    int count = threadNum * blockNum;
    size_t byteSize = count * sizeof(int);
    aclInit(nullptr);
    aclrtContext context;

    int deviceId = 0;
    aclrtSetDevice(deviceId);
    aclrtCreateContext(&context, deviceId);
    aclrtStream stream = nullptr;
    aclrtCreateStream(&stream);
    int *a;
    int *b;
    aclrtMallocHost((void **)&a, byteSize);
    aclrtMallocHost((void **)&b, byteSize);
    for (int i = 0; i < count; i++) {
        *(int *)(a + i) = i;
    }
    int *d_a;
    int *d_b;
    aclrtMalloc((void **)&d_a, byteSize,
                aclrtMemMallocPolicy::ACL_MEM_MALLOC_HUGE_FIRST);
    aclrtMalloc((void **)&d_b, byteSize,
                aclrtMemMallocPolicy::ACL_MEM_MALLOC_HUGE_FIRST);
    aclrtMemcpy(d_a, byteSize, a, byteSize, ACL_MEMCPY_HOST_TO_DEVICE);
    aclrtMemcpy(d_b, byteSize, b, byteSize, ACL_MEMCPY_HOST_TO_DEVICE);
    dim3 gridDim(1, 1, 1);
    dim3 blockDim(32*8, 1, 1);


    at::native::roll_cuda_kernel<<<gridDim, blockDim, 255, stream>>>(
              (int *)d_a, (int*)d_b, 8*32,
              1, 31,
              32,
              1,
              2);

    aclrtSynchronizeStream(stream);
    aclrtMemcpy(b, byteSize, d_b, byteSize, ACL_MEMCPY_DEVICE_TO_HOST);
    std::vector<int> actual(b, b + count);
    std::vector<int> expected = readFromTextFile("golden_result.txt");
    golden(actual, expected);
    std::cout << std::endl;
    aclrtFree(d_a);
    aclrtFree(d_b);

    aclrtFreeHost(a);
    aclrtFreeHost(b);

    aclrtDestroyStream(stream);
    aclrtDestroyContext(context);
    aclrtResetDevice(deviceId);
    aclFinalize();

    return 0;
}

```

golden.py
```python
import numpy as np
import torch

def generate_golden_with_torch():
    # 参数设置（与C++代码保持一致）
    threadNum = 32
    blockNum = 4
    count = threadNum * blockNum  # 128个元素
    
    # 生成输入数据 [0, 1, 2, ..., 127]
    in_tensor = np.arange(count, dtype=np.int32)
    torch_tensor = torch.from_numpy(in_tensor).reshape(blockNum, threadNum)  # 4x32
    
    # 使用PyTorch的roll函数进行计算
    golden_tensor = torch.roll(torch_tensor, shifts=1, dims=1)
    golden_result = golden_tensor.flatten().numpy()
    
     # 保存结果到文件
    with open("golden_result.txt", "w") as f:
        f.write(f"输入数据 (0-{count-1}):\n")
        f.write(f"形状: {blockNum} x {threadNum} = {count} 个元素\n")
        f.write(f"数据类型: int32\n\n")
        
        f.write("输入数据矩阵形式:\n")
        for i in range(blockNum):
            start_idx = i * threadNum
            end_idx = (i + 1) * threadNum
            row = in_tensor[start_idx:end_idx]
            f.write(f"行 {i}: " + " ".join(f"{x:3d}" for x in row) + "\n")
        
        f.write(f"\n参考结果 (PyTorch roll, shifts=1, dims=1):\n")
        f.write("结果矩阵形式:\n")
        result_matrix = np.reshape(golden_result, (blockNum, threadNum))
        for i in range(blockNum):
            row = result_matrix[i]
            f.write(f"行 {i}: " + " ".join(f"{x:3d}" for x in row) + "\n")
        
        f.write(f"\n扁平化形式 (每32个元素一行):\n")
        for i in range(0, len(golden_result), 32):
            chunk = golden_result[i:i+32]
            f.write(f"{i:3d}-{i+len(chunk)-1:3d}: " + " ".join(f"{x:3d}" for x in chunk) + "\n")
    
    print("✓ 参考结果已保存到 golden_result.txt")
    
    return golden_result


if __name__ == "__main__":
    print("使用PyTorch生成参考结果...")
    golden_torch = generate_golden_with_torch()
```

