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

- **启动gdb调试**

    在对应目录下找到run.sh文件，并通过Ctrl + F搜索"./ascendc_kernels_bbit"。搜索到之后在cpu分支以及else分支之前加入"gdb --args "，然后再次执行一键式编译运行脚本。
  
    ``` bash
    python3 scripts/gen_data.py
    (
      export LD_LIBRARY_PATH=$(pwd)/out/lib:$(pwd)/out/lib64:${_ASCEND_INSTALL_PATH}/lib64:$LD_LIBRARY_PATH
      if [[ "$RUN_WITH_TOOLCHAIN" -eq 1 ]]; then
          if [ "${RUN_MODE}" = "npu" ]; then
              msprof op --application=./ascendc_kernels_bbit
          elif [ "${RUN_MODE}" = "sim" ]; then
              msprof op simulator --application=./ascendc_kernels_bbit
          elif [ "${RUN_MODE}" = "cpu" ]; then
              # 原本代码如下
              # ./ascendc_kernels_bbit
              # 以下为修改后的代码
              gdb --args ./ascendc_kernels_bbit
          fi
      else
          # 原本代码如下
          # ./ascendc_kernels_bbit
          # 以下为修改后的代码
          gdb --args ./ascendc_kernels_bbit
      fi
    )
    ```

    由于代码中xLocal、yLocal的值存放在内存中，无法直接在gdb中通过print输出，想要查看具体的值需要在kernel侧代码中加入printf输出。示例中在Compute函数中加入打印代码如下。
    ```cpp
    AscendC::LocalTensor<half> xLocal = inQueueX.DeQue<half>();
    AscendC::LocalTensor<half> yLocal = inQueueY.DeQue<half>();
    //加入打印操作
    printf("xLocal[0]: %d \n", xLocal[0]);
    printf("yLocal[0]: %d \n", yLocal[0]);
    //其余代码保持不变
    AscendC::LocalTensor<half> zLocal = outQueueZ.AllocTensor<half>();
    AscendC::Add(zLocal, xLocal, yLocal, TILE_LENGTH);
    outQueueZ.EnQue<half>(zLocal);
    inQueueX.FreeTensor(xLocal);
    inQueueY.FreeTensor(yLocal);
    ```

    再次执行运行脚本，进入gdb调试模式。

    ```bash
    # SOC_VERSION为昇腾AI处理器型号
    bash run.sh -r cpu -v [SOC_VERSION]
    ```

- **调试单独一个子进程**

    gdb启动后，首先设置跟踪子进程，之后再打断点，就会停留在子进程中，但是这种方式只会停留在遇到断点的第一个子进程中，其余子进程和主进程会继续执行直到退出。涉及到核间同步的算子无法使用这种方式进行调试。
    ``` shell
    (gdb) set follow-fork-mode child
    ```
    查看当前调试模式的命令为：
    ``` shell
    (gdb) show detach-on-fork
    Whether gdb will detach the child of a fork is on.
    ```
    设置断点，在"(y or [n])"时输入y。
    ``` shell
    (gdb) break add_custom.cpp:37
    ```
    执行run，进程会在断点处停止。
    ``` shell
    (gdb) run
    ```
    此时其余进程正常执行，会依次输出xLocal和yLocal的值，可以输入CTRL + C进入当前进程gdb。
    ``` shell
    ...
    xLocal[0] : -15616
    yLocal[0] : -15616
    Quit
    (gdb)
    ```
    执行list，可以查看断点处前后的代码。
    ``` shell
    (gdb) list

            {
              int32_t loopCount = TILE_NUM * BUFFER_NUM;
              for (int32_t i = 0; i < loopCount; i++) {
                  CopyIn(i);
                  Compute(i);
                  CopyOut(i);
              } 
            }
    ```
    此时通过print可查看i、loopCount的值。
    ``` shell
    (gdb) print i
    $1 = 0
    (gdb) print loopCount
    $2 = 16
    ```
    继续执行continue即可打印当前循环xLocal和yLocal的值。
    ``` shell
    (gdb) continue
    continuing.
    xLocal[0] : -15616
    yLocal[0] : -15616
    ```
    重复以上print和continue操作即可查看每次循环中需要打印的值。若想继续执行，可输入delete删除所有断点。
    ``` shell
    (gdb) delete
    Delete all breakpoints? (y or n) y
    ```
    继续执行指令设置断点，使进程停在56行处。
    ``` shell
    (gdb) break add_custom.cpp:56
    (gdb) continue
    ```
    此时执行以下指令可以查看xlocal相关信息。
    ``` shell
    (gdb) display xLocal
    1:xLocal = {<AscendC::BaseLocalTensor<half>> = {...}}
    ```
    执行quit可退出gdb模式。
    ``` shell
    (gdb) quit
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
    Whether gdb will detach the child of a fork is on.
    ```
    中断gdb程序要使用捕捉事件的方式，即gdb程序捕捉fork这一事件并中断。这样在每一次起子进程时就可以中断gdb程序。设置的命令为：
    ``` shell
    (gdb) catch fork
    Catchpoint 1 (fork)
    ```
    当执行run后，可以查看当前的进程信息：
    ``` shell
    (gdb) run
    (gdb) info inferiors
      Num Description
    * 1   process 1118790
    ```
    可以看到，当第一次执行fork的时候，程序断在了主进程fork的位置，子进程还未生成。
    执行c后，再次查看info inferiors，可以看到此时第一个子进程已经启动。
    ``` shell
    (gdb) c
    (gdb) info inferiors
      Num Description
    * 1   process 1118790
      2   process 1118824
    ```
    这个时候可以gdb切换到第二个进程，也就是第一个子进程，再打上断点进行调试，此时主进程是暂停状态：
    ``` shell
    (gdb) inferior 2
    [Switching to inferior 2 [process 1118824] ($HOME/demo)]
    (gdb) info inferiors
      Num Description
      1   process 1118790
    * 2   process 1118824
    ```
    请注意，inferior后面跟的数字是进程的序号，而不是进程号。
    如果遇到同步阻塞，可以切换回主进程继续生成子进程，然后再切换到新的子进程进行调试，等到同步条件完成后，再切回第一个子进程继续执行。

**步骤5**:printf命令打印

在代码中直接编写printf(...)来观察数值的输出。样例代码如下：

```c
printf("xLocal size: %d\n", xLocal.GetSize())
printf("tileLength: %d\n", tileLength)
```