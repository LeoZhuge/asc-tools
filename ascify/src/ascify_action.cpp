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

#include <algorithm>
#include <set>
#include <string>
#include "ascify_action.h"
#include "clang/Basic/SourceLocation.h"
#include "clang/Frontend/CompilerInstance.h"
#include "clang/ASTMatchers/ASTMatchFinder.h"
#include "clang/ASTMatchers/ASTMatchers.h"
#include "clang/Lex/HeaderSearch.h"
#if LLVM_VERSION_MAJOR < 17
#include "clang/Basic/TargetInfo.h"
#endif
#include "llvm_compat.h"
#include "cuda_to_asc.h"
#include "string_utils.h"
#include "arg_parse.h"

// Matchers' names
const StringRef sCudaDeviceFuncCall = "cudaDeviceFuncCall";

/**
  * Look at, and consider altering, a given token.
  *
  * If it's not a CUDA identifier, nothing happens.
  * If it's an unsupported CUDA identifier, a warning is emitted.
  * Otherwise, the source file is updated with the corresponding ascification.
  */
void AscifyAction::RewriteToken(const clang::Token &t) {
  // 创建一个sr对象，表示当前token在源码中的位置
  clang::SourceRange sr(t.getLocation());
  // 遍历SkippedSourceRanges中的每一项，检查当前token的位置是否被这些跳过区域完全包含，是则跳过
  for (const auto &skipped : SkippedSourceRanges) {
    if (skipped.fullyContains(sr))
      return;
  }
  // 如果当前token是一个字符串字面量
  if (t.is(clang::tok::string_literal)) {
    return;
  } else if (!t.isAnyIdentifier()) {
    // 当前token既不是字符串字面量，也不是任何标识符(如变量名、函数名等)
    return;
  }
  // 如果当前token是标识符，获取其name
  StringRef name = t.getRawIdentifier();
  // 获取当前token在源码中的位置信息，存储在sl中
  clang::SourceLocation sl = t.getLocation();
  // 调用FindAndReplace函数，替换标识符
  FindAndReplace(name, sl, CUDA_RENAMES_MAP(), false);
}

void AscifyAction::FindAndReplace(StringRef name,
                                  clang::SourceLocation sl,
                                  const std::map<StringRef, ascCounter> &repMap,
                                  bool convert) {
  auto &SM = getCompilerInstance().getSourceManager();
  clang::FullSourceLoc fullSL(sl, SM);
  const auto found = repMap.find(name);
  if (found == repMap.end()) {
    if (convert) {
      AscifyStatistics::current().incrementCounter(found->second, name.str(), fullSL.getExpansionLineNumber(), false);
    }
    return;
  }
  // 增加该API的统计计数，用于性能分析或报告
  if (convert) {
    AscifyStatistics::current().incrementCounter(found->second, name.str(), fullSL.getExpansionLineNumber());
  }
  // 获取Clang的诊断引擎，用于输出警告信息
  clang::DiagnosticsEngine &DE = getCompilerInstance().getDiagnostics();
  // 如果API在CUDA中是deprecated，则报告警告
  if (AscifyStatistics::isCudaDeprecated(found->second)) {
    const auto ID = DE.getCustomDiagID(clang::DiagnosticsEngine::Warning, "'%0' is deprecated in CUDA.");
    DE.Report(sl, ID) << found->first;
  }
  // 如果该API不被ASC支持，则警告用户
  if (AscifyStatistics::isUnsupported(found->second)) {
    const auto ID = DE.getCustomDiagID(clang::DiagnosticsEngine::Warning, "'%0' is unsupported in '%1'.");
    DE.Report(sl, ID) << found->first << sAscfy;
    return;
  }
  // 如果该API在某些CUDA版本中不支持，则根据当前版本判断是否需要警告
  if (AscifyStatistics::isAscPartiallySupported(found->second)) {
    unsigned ver = AscifyStatistics::getCudaVersion();
    const auto it = CUDA_UNSUPPORTED_VER_MAP().find(name);
    if (it != CUDA_UNSUPPORTED_VER_MAP().end()) {
      bool bPartiallySupported = false;
      for (const auto &v : it->second) {
        if (v == ver) {
          bPartiallySupported = true;
          break;
        }
      }
      if (bPartiallySupported) {
        const auto ID = DE.getCustomDiagID(clang::DiagnosticsEngine::Warning, "'%0' of CUDA version '%1' is not supported.");
        DE.Report(sl, ID) << found->first << ver;
        return;
      }
    }
  }
  // 决定替换的API名称
  StringRef repName = found->second.ascName;
  // 使用Clang的源代码管理器，执行实际的源代码替换
  ct::Replacement Rep(SM, sl, name.size(), repName.str());
  insertReplacement(Rep, fullSL);
}

void AscifyAction::InclusionDirective(clang::SourceLocation hash_loc,
                                      const clang::Token&,
                                      StringRef file_name,
                                      bool is_angled,
                                      clang::CharSourceRange filename_range,
                                      const clang::FileEntry*, StringRef,
                                      StringRef, const clang::Module*) {
  auto &SM = getCompilerInstance().getSourceManager();
  if (!SM.isWrittenInMainFile(hash_loc)) return;
  if (!firstHeader) {
    firstHeader = true;
    firstHeaderLoc = hash_loc;
  }
  const auto found = CUDA_INCLUDE_MAP.find(file_name);
  if (found == CUDA_INCLUDE_MAP.end()) return;
  clang::FullSourceLoc fullSL(hash_loc, SM);
  AscifyStatistics::current().incrementCounter(found->second, file_name.str(), fullSL.getExpansionLineNumber());
  clang::SourceLocation sl = filename_range.getBegin();
  if (AscifyStatistics::isUnsupported(found->second)) {
    return;
  }
  clang::StringRef newInclude;
  clang::SmallString<128> includeBuffer;
  llvm::StringRef name = found->second.ascName;
  if (is_angled) {
    newInclude = llvm::Twine("<" + name+ ">").toStringRef(includeBuffer);
  } else {
    newInclude = llvm::Twine("\"" + name + "\"").toStringRef(includeBuffer);
  }
  const char *B = SM.getCharacterData(sl);
  const char *E = SM.getCharacterData(filename_range.getEnd());
  ct::Replacement Rep(SM, sl, E - B, newInclude.str());
  insertReplacement(Rep, clang::FullSourceLoc{sl, SM});
}

void AscifyAction::PragmaDirective(clang::SourceLocation Loc, clang::PragmaIntroducerKind Introducer) {
}

bool AscifyAction::cudaDeviceFuncCall(const mat::MatchFinder::MatchResult &Result) {
  if (const clang::CallExpr *call = Result.Nodes.getNodeAs<clang::CallExpr>(sCudaDeviceFuncCall)) {
    auto *funcDcl = call->getDirectCallee();
    if (!funcDcl) return false;
    FindAndReplace(funcDcl->getDeclName().getAsString(), llcompat::getBeginLoc(call), CUDA_DEVICE_FUNCTION_MAP);
    return true;
  }
  return false;
}

void AscifyAction::insertReplacement(const ct::Replacement &rep, const clang::FullSourceLoc &fullSL) {
  llcompat::insertReplacement(*replacements, rep);
  // store statistic information
  rep.getLength();
  AscifyStatistics::current().lineTouched(fullSL.getExpansionLineNumber());
  AscifyStatistics::current().bytesChanged(rep.getLength());
}

std::unique_ptr<clang::ASTConsumer> AscifyAction::CreateASTConsumer(clang::CompilerInstance &CI, StringRef) {
  Finder.reset(new mat::MatchFinder);
  Finder->addMatcher(
    mat::callExpr(
      mat::isExpansionInMainFile(),
      mat::callee(
        mat::functionDecl(
          mat::anyOf(
            mat::hasAttr(clang::attr::CUDADevice),
            mat::hasAttr(clang::attr::CUDAGlobal)
          ),
          mat::unless(mat::hasAttr(clang::attr::CUDAHost))
        )
      )
    ).bind(sCudaDeviceFuncCall),
    this
  );
  return Finder->newASTConsumer();
}

void AscifyAction::Ifndef(clang::SourceLocation Loc, const clang::Token &MacroNameTok, const clang::MacroDefinition &MD) {
  auto &SM = getCompilerInstance().getSourceManager();
  if (!SM.isWrittenInMainFile(Loc)) return;
  StringRef Text(SM.getCharacterData(MacroNameTok.getLocation()), MacroNameTok.getLength());
  Ifndefs.insert(std::make_pair(Text.str(), MacroNameTok.getEndLoc()));
}

void AscifyAction::EndSourceFileAction() {
  if (!insertedRuntimeHeader) {
    bool placeForIncludeCalculated = false;
    clang::SourceLocation sl, controllingMacroLoc;
    auto &CI = getCompilerInstance();
    auto &SM = CI.getSourceManager();
    const clang::IdentifierInfo *controllingMacro = llcompat::getControllingMacro(CI);
    if (controllingMacro) {
      auto found = Ifndefs.find(controllingMacro->getName().str());
      if (found != Ifndefs.end()) {
        controllingMacroLoc = found->second;
        placeForIncludeCalculated = true;
      }
    }
    if (pragmaOnce) {
      if (placeForIncludeCalculated) sl = pragmaOnceLoc < controllingMacroLoc ? pragmaOnceLoc : controllingMacroLoc;
      else                           sl = pragmaOnceLoc;
      placeForIncludeCalculated = true;
    }
    if (!placeForIncludeCalculated) {
      if (firstHeader)               sl = firstHeaderLoc;
      else                           sl = SM.getLocForStartOfFile(SM.getMainFileID());
    }
    clang::FullSourceLoc fullSL(sl, SM);
    ct::Replacement Rep(SM, sl, 0, "\n#include <simt_api/asc_simt.h>\n");
    insertReplacement(Rep, fullSL);
  }
  clang::ASTFrontendAction::EndSourceFileAction();
  llvm::errs() << sAscfy << "Success to EndSourceFileAction" << "\n";
}

namespace {

/**
  * A silly little class to proxy PPCallbacks back to the AscifyAction class.
  */
class PPCallbackProxy : public clang::PPCallbacks {
  AscifyAction &ascifyAction;

public:
  explicit PPCallbackProxy(AscifyAction &action): ascifyAction(action) {}
  void InclusionDirective(clang::SourceLocation hash_loc, const clang::Token &include_token,
                          StringRef file_name, bool is_angled, clang::CharSourceRange filename_range,
#if LLVM_VERSION_MAJOR < 15
                          const clang::FileEntry *file,
#elif LLVM_VERSION_MAJOR == 15
                          Optional<clang::FileEntryRef> file,
#else
                          clang::OptionalFileEntryRef file,
#endif
                          StringRef search_path, StringRef relative_path,
#if LLVM_VERSION_MAJOR < 19
                          const clang::Module *SuggestedModule
#else
                          const clang::Module *SuggestedModule,
                          bool ModuleImported
#endif
#if LLVM_VERSION_MAJOR > 6
                        , clang::SrcMgr::CharacteristicKind FileType
#endif
                         ) override {
    if (!file) {
      llvm::errs() << sAscfy << "Not found inclusion:" << file_name << "\n";
      return;
    }
    auto f = &file->getFileEntry();
    ascifyAction.InclusionDirective(hash_loc, include_token, file_name, is_angled, filename_range, f, search_path, relative_path, SuggestedModule);
  }

  void PragmaDirective(clang::SourceLocation Loc, clang::PragmaIntroducerKind Introducer) override {
    ascifyAction.PragmaDirective(Loc, Introducer);
  }

  void Ifndef(clang::SourceLocation Loc, const clang::Token &MacroNameTok, const clang::MacroDefinition &MD) override {
    ascifyAction.Ifndef(Loc, MacroNameTok, MD);
  }

  void SourceRangeSkipped(clang::SourceRange Range, clang::SourceLocation EndifLoc) override {
    ascifyAction.AddSkippedSourceRange(Range);
  }
};
}

bool AscifyAction::BeginInvocation(clang::CompilerInstance &CI) {
  llcompat::RetainExcludedConditionalBlocks(CI);
  llvm::errs() << sAscfy << "Success to BeginInvocation" << "\n";
  return true;
}

void AscifyAction::ExecuteAction() {
  // 获取预处理器，将AscifyAction注册为预处理器的回调(通过PPCallbackProxy代理)
  clang::Preprocessor &PP = getCompilerInstance().getPreprocessor();
  // 预处理阶段的指令(#include、#ifdef)都会触发AscifyAction的处理函数
  PP.addPPCallbacks(std::unique_ptr<PPCallbackProxy>(new PPCallbackProxy(*this)));
  // 获取CUDA SDK版本，并进行统计和记录
  AscifyStatistics::cudaVersionUsedByClang = AscifyStatistics::convertCudaToolkitVersion(clang::ToCudaVersion(PP.getTargetInfo().getSDKVersion()));
  llvm::errs() << sAscfy << "Get latest partiallly supported CUDA version: " << AscifyStatistics::getCudaVersion(AscifyStatistics::getCudaVersionUsedByClang()) << "\n";
  // 调用基类的ExecuteAction，构建AST，触发后续的AST遍历和匹配
  clang::ASTFrontendAction::ExecuteAction();
  llvm::errs() << sAscfy << "Success to ExecuteAction" << "\n";
  auto &SM = getCompilerInstance().getSourceManager();
  llcompat::Memory_Buffer FromFile = llcompat::getMemoryBuffer(SM);
  // 调用原始词法分析器(Raw Lexer)进行标识符重写,遍历源码中的每个token，并调用RewriteToken进行重写
  clang::Lexer RawLex(SM.getMainFileID(), FromFile, SM, PP.getLangOpts());
  RawLex.SetKeepWhitespaceMode(true);
  clang::Token RawTok;
  RawLex.LexFromRawLexer(RawTok);
  while (RawTok.isNot(clang::tok::eof)) {
    RewriteToken(RawTok);
    RawLex.LexFromRawLexer(RawTok);
  }
}

void AscifyAction::AddSkippedSourceRange(clang::SourceRange Range) {
  SkippedSourceRanges.push_back(Range);
}

void AscifyAction::run(const mat::MatchFinder::MatchResult &Result) {
  if (cudaDeviceFuncCall(Result)) return;
}
