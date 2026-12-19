# Added in our engine implementation (dedicated-server plan WPL.2): Linux x86_64 with clang,
# libc++ and lld, for the headless simulation (scfa_sim, headless, later server). Used by the
# linux-clang-x64-release preset.
#
#   cmake --preset linux-clang-x64-release && cmake --build --preset linux-clang-x64-release
#
# The top-level CMakeLists.txt sees SCFA_LINUX and builds the Linux project
# (cmake/ScfaPosix.cmake) instead of the Windows one.
#
#   SCFA_LINUX_LLVM_ROOT               LLVM install with clang, clang++ and
#                                     ld.lld. Default: the pinned one
#                                     (linux-clang-pins.cmake).
#   SCFA_LINUX_ALLOW_UNPINNED_TOOLCHAIN  ON: accept a clang or glibc other than
#                                     the pinned release (not a parity build).
#
# Code generation (what the simulation's results depend on) is in
# cmake/ScfaCodegen.cmake, shared with the Windows toolchains. Here: the tools,
# the C++ library (libc++, linked statically: plan D9) and the linker.

include("${CMAKE_CURRENT_LIST_DIR}/scfa-legacy-names.cmake")

include("${CMAKE_CURRENT_LIST_DIR}/linux-clang-pins.cmake")

set(SCFA_LINUX ON)

# try_compile projects re-read this file; pass the settings on.
list(APPEND CMAKE_TRY_COMPILE_PLATFORM_VARIABLES SCFA_LINUX_LLVM_ROOT SCFA_LINUX_ALLOW_UNPINNED_TOOLCHAIN)

if(NOT SCFA_LINUX_LLVM_ROOT)
  set(SCFA_LINUX_LLVM_ROOT "${SCFA_LINUX_PINNED_LLVM_ROOT}")
endif()
set(SCFA_LINUX_LLVM_ROOT "${SCFA_LINUX_LLVM_ROOT}" CACHE PATH "LLVM install root (clang, clang++, ld.lld)")
option(SCFA_LINUX_ALLOW_UNPINNED_TOOLCHAIN "Accept a clang or glibc release other than the pinned one" OFF)

if(NOT EXISTS "${SCFA_LINUX_LLVM_ROOT}/bin/clang++")
  message(FATAL_ERROR "clang++ not found under SCFA_LINUX_LLVM_ROOT=${SCFA_LINUX_LLVM_ROOT}")
endif()

# --- Pins ---------------------------------------------------------------------------------
execute_process(COMMAND "${SCFA_LINUX_LLVM_ROOT}/bin/clang++" --version
  OUTPUT_VARIABLE _scfa_clang_banner OUTPUT_STRIP_TRAILING_WHITESPACE)
string(REGEX MATCH "clang version ([0-9]+\\.[0-9]+\\.[0-9]+)" _scfa_clang_match "${_scfa_clang_banner}")
set(_scfa_clang_version "${CMAKE_MATCH_1}")
execute_process(COMMAND getconf GNU_LIBC_VERSION
  OUTPUT_VARIABLE _scfa_glibc_banner OUTPUT_STRIP_TRAILING_WHITESPACE)
string(REGEX REPLACE "^glibc " "" _scfa_glibc_version "${_scfa_glibc_banner}")

set(_scfa_pin_problems "")
if(NOT _scfa_clang_version STREQUAL SCFA_LINUX_PINNED_CLANG_VERSION)
  string(APPEND _scfa_pin_problems " clang ${_scfa_clang_version} (pinned ${SCFA_LINUX_PINNED_CLANG_VERSION});")
endif()
if(NOT _scfa_glibc_version STREQUAL SCFA_LINUX_PINNED_GLIBC_VERSION)
  string(APPEND _scfa_pin_problems " glibc ${_scfa_glibc_version} (pinned ${SCFA_LINUX_PINNED_GLIBC_VERSION});")
endif()
if(_scfa_pin_problems)
  if(SCFA_LINUX_ALLOW_UNPINNED_TOOLCHAIN)
    message(WARNING "Unpinned Linux toolchain:${_scfa_pin_problems} this is not a parity build.")
  else()
    message(FATAL_ERROR "Linux toolchain differs from cmake/toolchains/linux-clang-pins.cmake:${_scfa_pin_problems} "
                        "install the pinned release or set SCFA_LINUX_ALLOW_UNPINNED_TOOLCHAIN=ON.")
  endif()
endif()

# --- Tools ----------------------------------------------------------------------------------
set(CMAKE_C_COMPILER   "${SCFA_LINUX_LLVM_ROOT}/bin/clang")
set(CMAKE_CXX_COMPILER "${SCFA_LINUX_LLVM_ROOT}/bin/clang++")
# ar, ranlib and nm: the system's binutils (the pinned LLVM packages have no
# llvm-ar).

# libc++, linked statically (-static-libstdc++ links libc++.a and libc++abi.a
# with -stdlib=libc++); glibc, libm and libgcc_s stay shared. lld links.
set(CMAKE_CXX_FLAGS_INIT "-stdlib=libc++")
# Some distributions' clang drivers do not add libc++abi for static libc++.
# Name both archives explicitly so those builds resolve the C++ ABI as well.
set(CMAKE_CXX_STANDARD_LIBRARIES_INIT "-Wl,--start-group -l:libc++.a -l:libc++abi.a -Wl,--end-group")
foreach(_kind EXE SHARED MODULE)
  set(CMAKE_${_kind}_LINKER_FLAGS_INIT "-fuse-ld=lld -stdlib=libc++ -static-libstdc++ -pthread")
endforeach()

# Release optimises as the Windows builds' /O2 does (CMake's GNU default is -O3).
set(CMAKE_C_FLAGS_RELEASE_INIT "-O2 -DNDEBUG")
set(CMAKE_CXX_FLAGS_RELEASE_INIT "-O2 -DNDEBUG")
