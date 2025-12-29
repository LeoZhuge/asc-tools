# ASCIFY

ASCIFY is a tool that you can use to automatically translate CUDA source kernel code into pure simt code.

## Documentation

To build ascify tool, run the following command.

```bash
cd ascify
mkdir build
cd build

# optional: cmake>=3.24.2; llvm=18.1.8; cuda=12.1.0
export PATH=/<cmake install>/bin:$PATH
export PATH=/<llvm install>/bin:$PATH
export PATH=/<cuda install>/bin:$PATH

# make and install tool to where you want to execute
cmake -DCMAKE_INSTALL_PREFIX=../output -DCMAKE_BUILD_TYPE=Release ../
make -j install

# quick start
./ascify -o <file>.asc --o-stats=<file>.csv <file>.cu

# check ascify support options, include default options created by Clang
./ascify --help
```