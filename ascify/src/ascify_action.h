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

#pragma once

#include "clang/Lex/PPCallbacks.h"
#include "clang/Tooling/Tooling.h"
#include "clang/Tooling/Core/Replacement.h"
#include "clang/Frontend/FrontendAction.h"
#include "clang/ASTMatchers/ASTMatchFinder.h"
#include "ascify_factory.h"
#include "ascify_statistics.h"

namespace ct = clang::tooling;
namespace mat = clang::ast_matchers;
using namespace llvm;

/**
  * A FrontendAction that ascify CUDA programs.
  */
class AscifyAction : public clang::ASTFrontendAction,
                     public mat::MatchFinder::MatchCallback {
private:
  ct::Replacements *replacements;
  std::map<std::string, clang::SourceLocation> Ifndefs;
  std::vector<clang::SourceRange> SkippedSourceRanges;
  std::unique_ptr<mat::MatchFinder> Finder;
  bool insertedRuntimeHeader = false;
  bool insertedBLASHeader = false;
  bool insertedBLASHeader_V2 = false;
  bool insertedRANDHeader = false;
  bool insertedRAND_kernelHeader = false;
  bool insertedRocRAND_discreteHeader = false;
  bool insertedRocRAND_mtgp32Header = false;
  bool insertedRocRAND_normalHeader = false;
  bool insertedDNNHeader = false;
  bool insertedFFTHeader = false;
  bool insertedSPARSEHeader = false;
  bool insertedSPARSEHeader_V2 = false;
  bool insertedComplexHeader = false;
  bool insertedSOLVERHeader = false;
  bool firstHeader = false;
  bool pragmaOnce = false;
  clang::SourceLocation firstHeaderLoc;
  clang::SourceLocation pragmaOnceLoc;
  void RewriteString(StringRef s, clang::SourceLocation start);
  void RewriteToken(const clang::Token &t);

public:
  explicit AscifyAction(ct::Replacements *replacements): clang::ASTFrontendAction(),
    replacements(replacements) {}
  bool cudaDeviceFuncCall(const mat::MatchFinder::MatchResult &Result);
  // 处理和重写CUDA头文件为等效asc头文件
  void InclusionDirective(clang::SourceLocation hash_loc,
                          const clang::Token &include_token,
                          StringRef file_name,
                          bool is_angled,
                          clang::CharSourceRange filename_range,
                          const clang::FileEntry *file,
                          StringRef search_path,
                          StringRef relative_path,
                          const clang::Module *imported);
  // 处理CUDA的#pragma指令
  void PragmaDirective(clang::SourceLocation Loc, clang::PragmaIntroducerKind Introducer);
  // 处理CUDA的#ifdef指令
  void Ifndef(clang::SourceLocation Loc, const clang::Token &MacroNameTok, const clang::MacroDefinition &MD);
  // 标记被跳过的源代码范围，避免重复处理或冲突
  void AddSkippedSourceRange(clang::SourceRange Range);

protected:
  void insertReplacement(const ct::Replacement &rep, const clang::FullSourceLoc &fullSL);
  void ExecuteAction() override;
  bool BeginInvocation(clang::CompilerInstance &CI) override;
  void EndSourceFileAction() override;
  void run(const mat::MatchFinder::MatchResult &Result) override;
  std::unique_ptr<clang::ASTConsumer> CreateASTConsumer(clang::CompilerInstance &CI, StringRef InFile) override;
  // 查找并替换指定的Token或字符串
  void FindAndReplace(StringRef name, clang::SourceLocation sl, const std::map<StringRef, ascCounter> &repMap, bool convert = true);
};

// BeginInvocation 设置编译器环境 ->
// CreateASTConsumer 创建AST消费者 ->
// ExecuteAction 执行AST操作 ->
// run 匹配器匹配AST节点，调用回调函数 ->
// InclusionDirective/PragmaDirective/Ifndef 处理预处理指令 -> 
// insertReplacement/RewriteToken ... 执行具体的替换逻辑 -> 
// EndSourceFileAction 处理文件结束时的清理和插入操作