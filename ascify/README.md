# ascify

ascify工具具备将CUDA核函数API转换为纯SIMT函数API的能力，可减少算子开发时间。

## 依赖说明

cmake >= 3.24.2  
LLVM  == 18.1.8  
CUDA  == 12.1.0  

### LLVM安装
下载[LLVM](https://github.com/llvm/llvm-project/releases)源码，编译和安装。参考步骤如下:

```bash
#解压并进入llvm-18.1.8目录
cd llvm-18.1.8
mkdir build
cd build
cmake -DCMAKE_INTSALL_PREFIX=/usr/lib/llvm-18 -DLLVM_TARGETS_TO_BUILD="x86" -DLLVM_ENABLE_PROJECTS="clang" -DLLVM_INCLUDE_TESTS=OFF -DCMAKE_BUILD_TYPE=Release ../llvm
make -j8 install
```

### CUDA安装
请按[CUDA](https://developer.nvidia.com/cuda-toolkit-archive)官网步骤安装

## ascify工具使用

### 依赖软件的Linux环境变量配置
```bash
export PATH=${cmake install}/bin:$PATH
export PATH=${llvm install}/bin:$PATH
export PATH=${cuda install}/bin:$PATH
```
+ ${cmake install}： cmake安装路径，例：/usr/opt/cmake-3.24.2
+ ${llvm install}：llvm安装路径, 例：/usr/lib/llvm-18
+ ${cuda install}：cuda安装路径, 例：/usr/local/cuda-12.1

### ascify工具编译和安装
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

### ascify使用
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

## ascify报告说明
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
# 已转换的API名字:次数:位置
CONVERTED CUDA ref name:count:line
# 未转换的API类型
UNCONVERTED CUDA ref type
# 未转换的API所属
UNCONVERTED CUDA API
# 未转换的API名字:次数:位置
UNCONVERTED CUDA ref name:count:line
```