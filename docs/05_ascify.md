# ascify
## 概述
ascify工具致力于解决跨平台开发中的核心挑战：让基于GPU平台（CUDA）开发的代码，能够以尽可能小的修改成本，高效迁移到NPU平台上运行，真正实现“一次编写，多处运行”的开发愿景。

本工具使用主要流程如下：
1. 按照[Kernel侧代码转换](#kernel侧代码转换)，使用ascify工具将CUDA的.cu文件转换为对应的.asc文件。
2. 按照[功能验证指导](#功能验证指导)验证对应的.asc文件中转换后的核函数功能是否正确。

## 环境准备
### 支持的产品型号
+ Ascend 950PR/Ascend 950DT

### 需要安装的依赖说明

+ [LLVM版本](https://github.com/llvm/llvm-project/releases)：18.1.8
+ [CUDA版本](https://developer.nvidia.com/cuda-toolkit-archive)：12.1.0
+ cmake版本：>=3.24.2
+ 本工具依赖CANN Toolkit开发套件包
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


#### CANN Toolkit 安装说明
请根据操作系统架构，下载对应的CANN Toolkit安装包，参考[quick_start](./00_quick_start.md)环境准备章节进行安装。
## Kernel侧代码转换
### 约束说明
当前ascify工具不支持`#if`宏定义语法，比如`#if defined(xxx) #else #endif`等，用户在使用工具前需要将相关代码进行改造，否则工具会出现转换报错。

例如：
原始的.cu文件中的代码为：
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
### 工具使用
#### 依赖软件的Linux环境变量配置
```bash
export PATH=${cmake install}/bin:$PATH
export PATH=${llvm install}/bin:$PATH
export PATH=${cuda install}/bin:$PATH
```
+ ${cmake install}： cmake安装路径，例：/usr/opt/cmake-3.24.2
+ ${llvm install}：llvm安装路径, 例：/usr/lib/llvm-18
+ ${cuda install}：cuda安装路径, 例：/usr/local/cuda-12.1
####  ascify工具编译和安装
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
+ 创建${output}目录：希望执行ascify转换工具的目录
+ ${output}目录下成功生成二进制文件ascify代表安装成功
####  ascify使用
指定`${src}.cu`算子文件转换为指定`${dst}.asc`算子文件执行以下命令。其中，`-o`选项是必选的；如果需要生成报告，需要增加`--o-stats`选项，报告的默认存放路径是工具安装目录，即上述的`${output}`目录。此外，用户也可以通过修改`${sta}`指定报告文件生成路径，输入输出文件路径同理：
```bash
# 指定生成${sta}.csv报告
./ascify -o ${dst}.asc --o-stats=${sta}.csv ${src}.cu
```
+ ${dst}：表示输出的asc算子文件名 无序列表
+ ${sta}：表示输出的csv报告文件名
+ ${src}：表示输入的cu算子文件名
ascify选项说明（不包含Clang自带的选项说明）

| 选项 | 取值 | 说明 | 可选/必选 |
|:-----|:-----|:-----|:------|
| -o | ${dst}.asc | 表示转换后输出的asc算子文件 | 必选    |
| --o-stats | ${sta}.csv | 表示转换后输出的csv报告文件 | 可选    |

此外，用户可以使用`--help`，打印当前工具支持的option选项信息。

#### ascify报告说明
使用ascify生成的报告说明存放在`${sta}.csv`，用户可以自行查看相关转换报告，重点关注CONVERTED CUDA ref name:count:line下显示的已转换API信息，和UNCONVERTED CUDA ref name:count:line下显示的未转换API信息。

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

## 功能验证指导

在[使用ascify工具](#ascify使用)完成文件转换后，会得到NPU平台下的`${dst}.asc`文件，用户需要按照如下步骤，使用`<<<>>>>`直调核函数的方式验证转换后的核函数代码在NPU侧是否正常运行。
### 步骤1：创建文件，引入头文件
创建进行调用核函数的`${launch}`.asc文件，和`${dst}.asc`同一目录下，`${launch}`是用户自定义的文件名。在自定义的`${launch}`.asc文件引入如下头文件：
```cpp
#include "acl/acl.h"
#include "${dst}.asc"
```

### 步骤2：调整头文件以及代码部分
需要注释掉`${dst}.asc`和核函数无关的头文件以及宏，以及需要把里面的除了要调用的核函数之外的代码都注释掉。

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
Host侧代码主要流程有：Host侧数据准备，调用核函数，精度验证。其中调用核函数的时候，`gridDim`，`blockDim`，`sharedMem`，`stream`必须配置。（可参考[附录](#附录)中roll算子代码示例）

核函数参数说明：
+ `gridDim`，`blockDim`用来配置启动的线程数。
+ `sharedMem`为预留参数，只占位。
+ `stream`为NPU流。

参数约束说明：
+ `gridDim.xyz`的范围为[1,65535]，默认为1。
+ `blockDim.xyz`的范围为[1,2048]，并且需要满足`blockDim.x * blockDim.y * blockDim.z <= LAUNCH_BOUND`，默认为1。`LAUNCH_BOUND`需要使用`__launch_bounds__(N)`设置，`LAUNCH_BOUND`的范围为(0,2048]，默认为1024。
```cpp
at::native::roll_cuda_kernel<<<gridDim, blockDim, 255, stream>>>(...)
```
### 步骤4：编译运行
编译命令会生成可以运行的文件，命令如下： 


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
+ ${cann install path}：用户安装CANN软件包的路径
+ ${dst}.asc：用户使用工具转换后的.asc文件
+ ${execute}.out：用户自定义可执行文件的文件名

运行命令如下：
```bash
./${execute}.out
```
用户可以通过精度验证结果，判断算子功能是否正常。
### 附录
以roll算子为例，代码组织结构如下：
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