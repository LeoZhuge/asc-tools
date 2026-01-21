/*
Copyright (c) 2015 - present Advanced Micro Devices, Inc. All rights reserved.

Permission is hereby granted, free of charge, to any person obtaining a copy
of this software and associated documentation files (the "Software"), to deal
in the Software without restriction, including without limitation the rights
to use, copy, modify, merge, publish, distribute, sublicense, and/or sell
copies of the Software, and to permit persons to whom the Software is
furnished to do so, subject to the following conditions:

The above copyright notice and this permission notice shall be included in
all copies or substantial portions of the Software.

THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT.  IN NO EVENT SHALL THE
AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN
THE SOFTWARE.

Modified by Huawei Technologies Co., Ltd. on 2025-12-27
Modifications: translate CUDA source kernel code into pure simt
*/

#include <cstdio>
#include <fstream>
#include <set>
#include <cmath>
#include <chrono>
#include <iomanip>
#include <sstream>
#include "cuda_to_asc.h"
#include "llvm_compat.h"
#include "ascify_action.h"
#include "arg_parse.h"
#include "string_utils.h"
#include "llvm/Support/Debug.h"
#include "clang/Basic/Diagnostic.h"
#include "clang/Basic/DiagnosticIDs.h"
#include "clang/Basic/DiagnosticOptions.h"
#include "clang/Driver/Driver.h"
#include "clang/Driver/Compilation.h"
#if LLVM_VERSION_MAJOR >= 22
#include "clang/Driver/CudaInstallationDetector.h"
#endif
#include "clang/Driver/Tool.h"
#include "clang/Frontend/TextDiagnosticPrinter.h"

#define STRINGIFY(x) #x
#define STRINGIFY_EXPANDED(x) STRINGIFY(x)

namespace ct = clang::tooling;

void cleanupAscifyOptions(std::vector<const char*> &args) {
  for (const auto &a : ascifyOptions) {
    // remove all "-option=value" and "--option=value"
    args.erase(
      std::remove_if(args.begin(), args.end(),
        [a](const std::string &s) { return s.find("--" + a + "=") == 0 || s.find("-" + a + "=") == 0; }
      ),
      args.end()
    );
    // remove all pairs of arguments "--option value" and "-option value"
    auto it = args.erase(
      std::remove_if(args.begin(), args.end(),
        [a](const std::string &s) { return s.find("--" + a) == 0 || s.find("-" + a) == 0; }
      ),
      args.end()
    );
    if (it != args.end()) {
        args.erase(it);
    }
  }
}

void Init(int argc, const char **argv, std::vector<std::string> &files) {
  // 初始化诊断系统
  IntrusiveRefCntPtr<clang::DiagnosticOptions> diagOpts(new clang::DiagnosticOptions());
  clang::TextDiagnosticPrinter diagClient(llvm::errs(), &*diagOpts);
  clang::DiagnosticsEngine Diagnostics(IntrusiveRefCntPtr<clang::DiagnosticIDs>(new clang::DiagnosticIDs()), &*diagOpts, &diagClient, false);
  // 创建Clang编译器驱动
  std::unique_ptr<clang::driver::Driver> driver(new clang::driver::Driver("", "x86_64-nvidia-cuda", Diagnostics));
  // 构建编译任务：复制命令行参数到Args中，调用BuildCompilation构建编译任务
  std::vector<const char*> Args(argv, argv + argc);
  for (const char *args : Args) {
    llvm::errs() << sAscfy << "Get intput args: " << args << "\n";
  }
  // 清理编译选项
  cleanupAscifyOptions(Args);
}

bool checkLLVM(std::string &path_to_check) {
  const std::string file_name_to_check = "__clang_cuda_runtime_wrapper.h";
  const std::string file_name_to_check_2 = "algorithm";
  const std::string cuda_wrappers_dir = "cuda_wrappers";
  std::string fileToCheck = path_to_check + "/" + file_name_to_check;
  bool bExist = llvm::sys::fs::exists(llvm::Twine(fileToCheck.c_str()));
  if (bExist) {
    fileToCheck = path_to_check + "/" + cuda_wrappers_dir + "/" + file_name_to_check_2;
    bExist = llvm::sys::fs::exists(llvm::Twine(fileToCheck.c_str()));
  }
  return bExist;
}

bool setLLVM(ct::RefactoringTool &Tool, const char *ascify_exe) {
  static int Dummy;
  std::string ascifyMain = llvm::sys::fs::getMainExecutable(ascify_exe, (void*)&Dummy);
  std::string ascifyParentPath = std::string(llvm::sys::path::parent_path(ascifyMain));
  std::string clangResPath, clangIncPath;
  const std::string includeDir = "include";
  // Check for ascify standalone package
  clangResPath = ascifyParentPath + "/./" + includeDir + "/ascify";
  clangIncPath = clangResPath + "/" + includeDir;
  bool bExist = checkLLVM(clangIncPath);
  llvm::errs() << sAscfy << "Check standalone package of llvm: " << bExist << "\n";
  if (!bExist) {
    // Check for clang include copied by cmake install
    clangResPath = ascifyParentPath;
    clangIncPath = clangResPath + "/" + includeDir;
    bExist = checkLLVM(clangIncPath);
    llvm::errs() << sAscfy << "Check cmake install package of llvm: " << bExist << "\n";
  }
  if (bExist) {
    std::string sRes = "-resource-dir=" + clangResPath;
    Tool.appendArgumentsAdjuster(ct::getInsertArgumentAdjuster(sRes.c_str(), ct::ArgumentInsertPosition::BEGIN));
  }
  return bExist;
}

bool appendArgumentsAdjusters(ct::RefactoringTool &Tool, const std::string &sSourceAbsPath, const char *ascify_exe) {
  if (!setLLVM(Tool, ascify_exe)) {
    llvm::errs() << sAscfy << sError << "LLVM to work with not found. Ascification is impossible. Exiting. To provide ascify with LLVM to work with, please export clang resource directory in PATH." << "\n";
    return false;
  }
  // Standard c++ to use in ascification by default
  llcompat::setStdCPP(Tool);
  std::string sInclude = "-I" + sys::path::parent_path(sSourceAbsPath).str();
  Tool.appendArgumentsAdjuster(ct::getInsertArgumentAdjuster(sInclude.c_str(), ct::ArgumentInsertPosition::BEGIN));
  Tool.appendArgumentsAdjuster(ct::getInsertArgumentAdjuster("-fno-delayed-template-parsing", ct::ArgumentInsertPosition::BEGIN));
  if (llcompat::pragma_once_outside_header()) {
    Tool.appendArgumentsAdjuster(ct::getInsertArgumentAdjuster("-Wno-pragma-once-outside-header", ct::ArgumentInsertPosition::BEGIN));
  }
  Tool.appendArgumentsAdjuster(ct::getInsertArgumentAdjuster("--cuda-host-only", ct::ArgumentInsertPosition::BEGIN));
  Tool.appendArgumentsAdjuster(ct::getInsertArgumentAdjuster("--cuda-gpu-arch=sm_75", ct::ArgumentInsertPosition::BEGIN)); 
  Tool.appendArgumentsAdjuster(ct::getInsertArgumentAdjuster("cuda", ct::ArgumentInsertPosition::BEGIN));
  Tool.appendArgumentsAdjuster(ct::getInsertArgumentAdjuster("-x", ct::ArgumentInsertPosition::BEGIN));
  Tool.appendArgumentsAdjuster(ct::getClangSyntaxOnlyAdjuster());
  llvm::errs() << sAscfy << "Success to appendArgumentsAdjuster" << "\n";
  return true;
}

bool handleAscification(const std::string &srcPath,
                               const std::string &dstPath,
                               const ct::CompilationDatabase *compDB,
                               ct::CommonOptionsParser *OptionsParserPtr,
                               const char *ascify_exe_path,
                               const std::string &mainContextPath,
                               bool preserveTemp) {
  std::error_code EC;
  SmallString<128> tmpFile;
  StringRef srcFileName = sys::path::filename(srcPath);
  // 创建临时文件
  EC = sys::fs::createTemporaryFile(srcFileName, "asc", tmpFile);
  if (EC) {
    llvm::errs() << "\n" << sAscfy << sError << "Failed to create temporary file: " << EC.message() << "\n";
    return false;
  }
  // 复制源文件到临时文件
  EC = sys::fs::copy_file(srcPath, tmpFile);
  if (EC) {
    llvm::errs() << "\n" << sAscfy << sError << EC.message() 
                 << ": while copying " << srcPath << " to " << tmpFile << "\n";
    sys::fs::remove(tmpFile);
    return false;
  }
  // 初始化RefactoringTool，传入编译数据库和临时文件路径
  ct::RefactoringTool Tool((compDB ? *compDB : OptionsParserPtr->getCompilations()),
                           std::string(tmpFile.c_str()));
  // 设置Replacements，用于记录和应用代码替换
  ct::Replacements &replacementsToUse = llcompat::getReplacements(Tool, tmpFile.c_str());
  // 穿件前端动作工厂
  AscifyFactory<AscifyAction> actionFactory(&replacementsToUse);
  // 调整工具参数
  if (!appendArgumentsAdjusters(Tool, mainContextPath, ascify_exe_path)) {
    llvm::errs() << "\n" << sAscfy << sError 
                 << "LLVM/resource config failed for: " << srcPath << "\n";
    sys::fs::remove(tmpFile);
    return false;
  }
  // 调用Tool.runAndSave，执行Ascify操作
  if (Tool.runAndSave(&actionFactory)) {
    llvm::errs() << "\n" << sAscfy << sError 
                 << "Ascify failed: " << srcPath << "\n";
    sys::fs::remove(tmpFile);
    return false;
  }
  // Copy the tmpfile to the output
  if (!dstPath.empty()) {
    EC = sys::fs::copy_file(tmpFile, dstPath);
    if (EC) {
      llvm::errs() << "\n" << sAscfy << sError << EC.message() 
                   << ": while copying " << tmpFile << " to " << dstPath << "\n";
      sys::fs::remove(tmpFile);
      return false;
    }
  }
  // Remove the tmp file without error chec
  sys::fs::remove(tmpFile);

  return true;
}

int main(int argc, const char **argv) {
  std::vector<const char*> new_argv(argv, argv + argc);
  auto it = std::find(new_argv.begin(), new_argv.end(), std::string("-p"));
  bool bCompilationDatabase = it == new_argv.end() ? false : true;
  if (!bCompilationDatabase && std::find(new_argv.begin(), new_argv.end(), std::string("--")) == new_argv.end()) {
    new_argv.push_back("--");
    new_argv.push_back(nullptr);
    argv = new_argv.data();
    argc++;
  }
  llcompat::PrintStackTraceOnErrorSignal();
  auto cop = ct::CommonOptionsParser::create(argc, argv, ToolTemplateCategory, llvm::cl::ZeroOrMore);
  if (!cop) {
    llvm::errs() << "\n" << sAscfy << sError << cop.takeError() << "\n";
    return 1;
  }
  ct::CommonOptionsParser &OptionsParser = cop.get();
  std::unique_ptr<ct::CompilationDatabase> compilationDatabase;
  std::vector<std::string> fileSources;
  fileSources = OptionsParser.getSourcePathList();
  if (fileSources.empty()) {
    llvm::errs() << "\n" << sAscfy << sError << "Must specify positional argument for source file" << "\n";
    return 1;
  }

  std::string dst = OutputFilename;
  std::string dstExtension = getfileExtension(dst);
  if (dstExtension != ".asc") {
    llvm::errs() << sAscfy << sError << "Read invalid -o file extension: " << dstExtension << ", which need to be .asc " << "\n";
    return 1;
  }
  llvm::errs() << sAscfy << "Get output file name: " << dst << "\n";
  std::unique_ptr<std::ostream> csv = nullptr;
  llvm::raw_ostream *statPrint = &llvm::errs();
  bool create_csv = false;
  if (!OutputStatsFilename.empty()) {
    create_csv = true;
    std::string statsExtension = getfileExtension(std::string(OutputStatsFilename));
    if (statsExtension != ".csv") {
      llvm::errs() << sAscfy << sError << "Read invalid --o-stats file extension: " << statsExtension << ", which need to be .csv " << "\n";
      return 1;
    }
  } else {
    if (fileSources.size() > 0) {
      OutputStatsFilename = "stats.csv";
      create_csv = true;
    }
  }
  if (create_csv) {
    llvm::errs() << sAscfy << "Get output stat file name: " << OutputStatsFilename << "\n";
    csv = std::unique_ptr<std::ostream>(new std::ofstream(OutputStatsFilename, std::ios_base::trunc));
  }

  Init(argc, argv, fileSources);
  int Result = 0;
  std::error_code EC;
  std::string sSourceAbsPath;
  llvm::StringRef sourceFileName;
  for (const auto &src : fileSources) {
    sSourceAbsPath = getAbsoluteFilePath(src, EC);
    if (EC) {
      continue;
    }
    llvm::errs() << sAscfy << "Get source file absolute path: " << sSourceAbsPath << "\n";
    sourceFileName = sys::path::filename(sSourceAbsPath);
    std::string srcExtension = getfileExtension(sourceFileName.str());
    if (srcExtension != ".cu" && srcExtension != ".cuh" && srcExtension != ".h") {
      llvm::errs() << sAscfy << sError << "Read invalid source file extension: " << srcExtension << ", which need to be .cu " << "\n";
      return 1;
    }
    AscifyStatistics::setActive(src);
    std::string outputPath = dst;
    if (!handleAscification(src, outputPath,
                            compilationDatabase.get(),
                            &OptionsParser,
                            argv[0],
                            sSourceAbsPath,
                            false)) {
      AscifyStatistics::current().hasErrors = true;
      Result = 1;
      LLVM_DEBUG(llvm::dbgs() << "Ascification failed for: " << src << "\n");
    }

    AscifyStatistics::current().markCompletion();
    AscifyStatistics::current().print(csv.get(), statPrint);
    dst.clear();
  }

  return Result;
}
