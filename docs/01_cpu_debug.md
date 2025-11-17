# cpu_debug

## 概述

在算子部署到NPU上之前，cpu debug工具帮助用户在CPU上进行功能和精度的基本验证。基本方案如下：开发者通过调用Ascend C编程语言编写算子Kernel侧源码，Kernel侧源码通过通用的GCC编译器进行编译，编译生成通用的CPU域的二进制，可以通过gdb/printf等调试手段进行调试。

## 环境准备

请参考[快速入门](00_quick_start.md)完成环境准备

## 使用方法

- 使用CPU调测API编写的程序

- 编译CPU调试程序，基于CPU调试库完成算子的编译

- 使用gbd、printf打印等方法进行CPU侧调试

## 使用示例

下面以[add_custom](https://gitee.com/ascend/samples/blob/master/operator/ascendc/0_introduction/3_add_kernellaunch/AddKernelInvocationNeo/add_custom.cpp)为示例，介绍如何调用CPU调测API并使用gdb/printf对算子核函数进行调试，开发者可以基于用例所包含的一键式脚本适配自定义算子用例进行编译、执行。

**步骤1**:头文件适配

分别包含cpu侧和npu侧所需要的头文件，通过ASCENDC_CPU_DEBUG宏区分CPU和NPU侧的头文件。
``` c
#include "data_utils.h"
#ifndef ASCENDC_CPU_DEBUG
#include "acl/acl.h"
#else
#include "tikicpulib.h"
extern "C" __global__ __aicore__ void add_custom(GM_ADDR x, GM_ADDR y, GM_ADDR z); // 核函数声明
#endif
```

**步骤2**:接口适配

使用CPU调测API GmAlloc、ICPU_RUN_KF、GmFree(接口说明请参考[调测接口](https://www.hiascend.com/document/detail/zh/canncommercial/82RC1/API/ascendcopapi/atlasascendc_api_07_1207.html))编写调试程序。
``` c
int32_t main(int32_t argc, char* argv[])
{
    uint32_t blockDim = 8;
    size_t inputByteSize = 8 * 2048 * sizeof(uint16_t);
    size_t outputByteSize = 8 * 2048 * sizeof(uint16_t);

    // 使用GmAlloc分配共享内存，并进行数据初始化
    uint8_t* x = (uint8_t*)AscendC::GmAlloc(inputByteSize);
    uint8_t* y = (uint8_t*)AscendC::GmAlloc(inputByteSize);
    uint8_t* z = (uint8_t*)AscendC::GmAlloc(outputByteSize);

    ReadFile("./input/input_x.bin", inputByteSize, x, inputByteSize);
    ReadFile("./input/input_y.bin", inputByteSize, x, inputByteSize);
    // 矢量算子需要设置内核模式为AIV模式
    AscendC::SetKernelMode(KernelMode::AIV_MODE);
    // 调用ICPU_RUN_KF调测宏，完成核函数CPU侧的调用
    ICPU_RUN_KF(add_custom, blockDim, x, y, z);
    // 输出数据写出
    WriteFile("./output/output_z.bin", z, outputByteSize);
    // 调用GmFree释放申请的内存
    AscendC::GmFree((void *)x);
    AscendC::GmFree((void *)y);
    AscendC::GmFree((void *)z);
}
```

**步骤3**:编译CPU调试程序

参考[修改并执行一键式编译运行脚本](https://gitee.com/ascend/samples/blob/master/operator/ascendc/0_introduction/3_add_kernellaunch/AddKernelInvocationNeo/README.md)，执行以下命令编译生成CPU域的算子可执行文件。

```bash
# SOC_VERSION为昇腾AI处理器型号
bash run.sh -r cpu -v [SOC_VERSION]
```

**步骤4**:使用gbd等方法进行CPU调试

使用gdb等方法进行CPU调试。
``` shell
gdb --args add_custom_cpu
set follow-fork-mode child
break add_custom.cpp:45
run
list
backtrace
print i
break add_custom.cpp:56
continue
display xLocal
quit
```

- **调试单独一个子进程**

    启动gdb，示例中的add_custom_cpu为CPU域的算子可执行文件，参考[修改并执行一键式编译运行脚本](https://gitee.com/ascend/samples/blob/master/operator/ascendc/0_introduction/3_add_kernellaunch/AddKernelInvocationNeo/README.md)，将脚本中的run-mode设置成cpu，即可编译生成CPU域的算子可执行文件。
    gdb启动后，首先设置跟踪子进程，之后再打断点，就会停留在子进程中，但是这种方式只会停留在遇到断点的第一个子进程中，其余子进程和主进程会继续执行直到退出。涉及到核间同步的算子无法使用这种方式进行调试。
    ``` shell
    gdb --args add_custom_cpu // 启动gdb，add_custom_cpu为算子可执行文件
    (gdb) set follow-fork-mode child
    ```

- **调试多个子进程**

    如果涉及到核间同步，那么需要同时调试多个子进程。
    在gdb启动后，首先设置调试模式为只调试一个进程，挂起其他进程。设置的命令如下：
    ``` shell
    (gdb) set detach-on-fork off
    ```
    查看当前调试模式的命令为：
    ``` shell
    (gdb) show detach-on-fork
    ```
    中断gdb程序要使用捕捉事件的方式，即gdb程序捕捉fork这一事件并中断。这样在每一次起子进程时就可以中断gdb程序。设置的命令为：
    ``` shell
    (gdb) catch fork
    ```
    当执行r后，可以查看当前的进程信息：
    ``` shell
    (gdb) info inferiors
      Num Description
    * 1   process 19613
    ```
    可以看到，当第一次执行fork的时候，程序断在了主进程fork的位置，子进程还未生成。
    执行c后，再次查看info inferiors，可以看到此时第一个子进程已经启动。
    ``` shell
    (gdb) info inferiors
      Num Description
    * 1   process 19613
      2   process 19626
    ```
    这个时候可以gdb切换到第二个进程，也就是第一个子进程，再打上断点进行调试，此时主进程是暂停状态：
    ``` shell
    (gdb) inferior 2
    [Switching to inferior 2 [process 19626] ($HOME/demo)]
    (gdb) info inferiors
      Num Description
      1   process 19613
    * 2   process 19626
    ```
    请注意，inferior后面跟的数字是进程的序号，而不是进程号。
    如果遇到同步阻塞，可以切换回主进程继续生成子进程，然后再切换到新的子进程进行调试，等到同步条件完成后，再切回第一个子进程继续执行。

**步骤5**:printf命令打印

在代码中直接编写printf(...)来观察数值的输出。样例代码如下：

```c
printf("xLocal size: %d\n", xLocal.GetSize())
printf("tileLength: %d\n", tileLength)
```