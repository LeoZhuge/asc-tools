cmake_minimum_required(VERSION 3.24.2)

project(ascify)

include(GNUInstallDirs)

option(ASCIFY_INSTALL_CLANG_HEADERS "Include clang headers in ASCIFY installation" ON)

if(NOT WIN32)
  set(CPACK_SET_DESTDIR ON CACHE BOOL "Installer package will install ascify to CMAKE_INSTALL_PREFIX instead of CPACK_PACKAGING_INSTALL_PREFIX")
endif()

set(ASCIFY_BUILD "ON")

message(STATUS "ASCIFY config:")
message(STATUS "   - Build ascify    : ${ASCIFY_BUILD}")
message(STATUS "   - Install clang headers : ${ASCIFY_INSTALL_CLANG_HEADERS}")

find_package(Clang REQUIRED CONFIG PATHS ${CMAKE_PREFIX_PATH})
find_package(LLVM REQUIRED CONFIG PATHS ${CMAKE_PREFIX_PATH})

message(STATUS "Found LLVM ${LLVM_PACKAGE_VERSION}:")
message(STATUS "   - CMake module path     : ${LLVM_CMAKE_DIR}")
message(STATUS "   - Clang include path    : ${CLANG_INCLUDE_DIRS}")
message(STATUS "   - LLVM Include path     : ${LLVM_INCLUDE_DIRS}")
message(STATUS "   - Binary path           : ${LLVM_TOOLS_BINARY_DIR}")

list(APPEND CMAKE_MODULE_PATH ${LLVM_CMAKE_DIR})
include(AddLLVM)

if(MSVC AND MSVC_VERSION VERSION_LESS "1900")
  message(SEND_ERROR "ascify could be built by Visual Studio 14 2015 or higher.")
  return()
endif()

include_directories(${CLANG_INCLUDE_DIRS})
include_directories(${LLVM_INCLUDE_DIRS})
add_definitions(${LLVM_DEFINITIONS})

file(GLOB_RECURSE ASCIFY_SOURCES src/*.cpp)
file(GLOB_RECURSE ASCIFY_HEADERS src/*.h)

# In order to be compatible with an LLVM that uses LLVM_LINK_LLVM_DYLIB=ON,
# ascify must link core LLVM libraries via LLVM_LINK_COMPONENTS vs directly adding
# them.
set(ASCIFY_ADDL_LINK_LIBS)
set(LLVM_LINK_COMPONENTS
  ProfileData
  Support
  MCParser
  MC
  BitReader
  Option
  Core
)

if(LLVM_PACKAGE_VERSION VERSION_GREATER "6.0.1")
  list(APPEND ASCIFY_ADDL_LINK_LIBS clangToolingInclusions)
endif()

if(LLVM_PACKAGE_VERSION VERSION_GREATER "9.0.1")
  list(APPEND LLVM_LINK_COMPONENTS FrontendOpenMP)
endif()

if(LLVM_PACKAGE_VERSION VERSION_EQUAL "15.0.0" OR LLVM_PACKAGE_VERSION VERSION_GREATER "15.0.0")
  list(APPEND LLVM_LINK_COMPONENTS WindowsDriver)
  list(APPEND ASCIFY_ADDL_LINK_LIBS clangSupport)
endif()


add_llvm_executable(ascify
  ${ASCIFY_SOURCES} ${ASCIFY_HEADERS}
)
target_link_directories(ascify PRIVATE ${LLVM_LIBRARY_DIRS})

# Overriding CMAKE_CXX_COMPILER/CMAKE_C_COMPILER below is sketchy - could
# that be removed or reworked instead?
set(CMAKE_CXX_COMPILER ${LLVM_TOOLS_BINARY_DIR}/clang++)
set(CMAKE_C_COMPILER ${LLVM_TOOLS_BINARY_DIR}/clang)

# Link against LLVM and CLANG libraries.
target_link_libraries(ascify PRIVATE
  clangASTMatchers
  clangFrontend
  clangTooling
  clangParse
  clangSerialization
  clangSema
  clangEdit
  clangFormat
  clangLex
  clangAnalysis
  clangDriver
  clangAST
  clangToolingCore
  clangRewrite
  clangBasic
  ${ASCIFY_ADDL_LINK_LIBS}
)

if(LLVM_PACKAGE_VERSION VERSION_EQUAL "5.0.0" OR LLVM_PACKAGE_VERSION VERSION_GREATER "5.0.0")
  if(MSVC)
    set(STD "/std:c++17")
  else()
    set(STD "-std=c++17")
  endif()
elseif(LLVM_PACKAGE_VERSION VERSION_GREATER "3.4.0")
  if(MSVC)
    set(STD "/std:c++14")
  else()
    set(STD "-std=c++14")
  endif()
endif()

if(MSVC)
  target_link_libraries(ascify PRIVATE version)
  target_compile_options(ascify PRIVATE ${STD} /Od /GR- /EHs- /EHc- /MP)
  if((LLVM_PACKAGE_VERSION VERSION_EQUAL "18.0.0" OR LLVM_PACKAGE_VERSION VERSION_GREATER "18.0.0") AND MSVC_VERSION VERSION_GREATER "1919")
    target_compile_options(ascify PRIVATE /Zc:preprocessor)
  endif()
  set(CMAKE_CXX_LINK_FLAGS "${CMAKE_CXX_LINK_FLAGS} /SUBSYSTEM:WINDOWS")
else()
  set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} ${STD} -pthread -fno-rtti -fvisibility-inlines-hidden")
endif()

# Address Sanitize Flag.
if(ADDRESS_SANITIZER)
  set(addr_var -fsanitize=address)
else()
  set(addr_var )
endif()
set(CMAKE_C_FLAGS "${CMAKE_C_FLAGS} ${EXTRA_CFLAGS} ${addr_var}")

if(LLVM_PACKAGE_VERSION VERSION_EQUAL "16.0.0" OR LLVM_PACKAGE_VERSION VERSION_GREATER "16.0.0")
  set(LIB_CLANG_RES ${LLVM_VERSION_MAJOR})
else()
  set(LIB_CLANG_RES ${LLVM_VERSION_MAJOR}.${LLVM_VERSION_MINOR}.${LLVM_VERSION_PATCH})
endif()

set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} ${EXTRA_CFLAGS} -DLIB_CLANG_RES=${LIB_CLANG_RES} ${addr_var}")
set(ASCIFY_BIN_INSTALL_PATH "${CMAKE_INSTALL_PREFIX}/")

install(TARGETS ascify DESTINATION .)
# Headers are already included in ASC SDK, so skip those if including ASCIFY in ASC SDK.
if(ASCIFY_INSTALL_CLANG_HEADERS)
  # Install all folders under clang/version/ in CMAKE_INSTALL_PREFIX path.
  install(
    DIRECTORY ${LLVM_LIBRARY_DIRS}/clang/${LIB_CLANG_RES}/include/
    DESTINATION ${CMAKE_INSTALL_INCLUDEDIR}/ascify/${CMAKE_INSTALL_INCLUDEDIR}
    COMPONENT clang-resource-headers
    FILES_MATCHING
    PATTERN "*.h"
    PATTERN "*.modulemap"
    PATTERN "algorithm"
    PATTERN "complex"
    PATTERN "new"
    PATTERN "ppc_wrappers" EXCLUDE
    PATTERN "omp-tools.h" EXCLUDE
    PATTERN "omp.h" EXCLUDE
    PATTERN "ompt.h" EXCLUDE
    PATTERN "openmp_wrappers" EXCLUDE)
endif()

if(UNIX)
  # Get rid of any RPATH definations already.
  set_target_properties(ascify PROPERTIES INSTALL_RPATH "")
  # Set RPATH for the binary.
  set_target_properties(ascify PROPERTIES LINK_FLAGS "-Wl,--enable-new-dtags -Wl,--rpath,\\$ORIGIN/../lib" )

  set(CPACK_PACKAGING_INSTALL_PREFIX "/opt/rocm" CACHE PATH "ASC Package Installation Path")
  set(BUILD_DIR ${CMAKE_CURRENT_BINARY_DIR}/packages/ascify)

  configure_file(packaging/ascify.txt ${BUILD_DIR}/CMakeLists.txt @ONLY)
  configure_file(${CMAKE_SOURCE_DIR}/LICENSE.txt ${BUILD_DIR}/LICENSE.txt @ONLY)

  add_custom_target(package_ascify COMMAND ${CMAKE_COMMAND} .
    WORKING_DIRECTORY ${PROJECT_BINARY_DIR}
    COMMAND rm -rf *.deb *.rpm *.tar.gz
    COMMAND make package
    COMMAND cp *.deb ${PROJECT_BINARY_DIR}
    COMMAND cp *.rpm ${PROJECT_BINARY_DIR}
    COMMAND cp *.tar.gz ${PROJECT_BINARY_DIR}
    WORKING_DIRECTORY ${BUILD_DIR})
endif()