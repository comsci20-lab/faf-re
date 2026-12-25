# scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
# Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
# Engine addition: https://github.com/Draiget/scfa-re/issues/610
#
# Gives the linker a copy of Linux' C++ library that it can fold equal functions in without a warning.
#
# The distribution strips its libc++.a, and with that the lists of functions whose address is looked at
# (.llvm_addrsig) lose the table they point into. lld warns for each object of it with --icf=safe, and every warning
# stops our link (cmake/settings/strict.cmake). Without those lists lld takes each address in the library for looked at,
# as it does after the warning, so the game is the same bit for bit.
execute_process(COMMAND "${CMAKE_CXX_COMPILER}" -stdlib=libc++ -print-file-name=libc++.a
  OUTPUT_VARIABLE _scfa_libcxx OUTPUT_STRIP_TRAILING_WHITESPACE COMMAND_ERROR_IS_FATAL ANY)
if(NOT IS_ABSOLUTE "${_scfa_libcxx}") # clang gives back the name of a file that it does not find
  message(FATAL_ERROR "${CMAKE_CXX_COMPILER} has no libc++.a: bash tools/linux/toolchain.sh --client installs it")
endif()
cmake_path(GET CMAKE_CXX_COMPILER PARENT_PATH _scfa_llvm_bin)
find_program(SCFA_LLVM_OBJCOPY NAMES llvm-objcopy HINTS "${_scfa_llvm_bin}" NO_DEFAULT_PATH REQUIRED)
# The folder is named by what is in the library: an update of the package, whose files may be older than this copy, is
# another folder on the command line, and everything is linked anew.
set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS "${_scfa_libcxx}")
file(MD5 "${_scfa_libcxx}" _scfa_libcxx_folder)
string(PREPEND _scfa_libcxx_folder "${CMAKE_BINARY_DIR}/libc++/")
if(NOT EXISTS "${_scfa_libcxx_folder}/libc++.a")
  file(MAKE_DIRECTORY "${_scfa_libcxx_folder}")
  execute_process(COMMAND "${SCFA_LLVM_OBJCOPY}" --remove-section=.llvm_addrsig "${_scfa_libcxx}"
    "${_scfa_libcxx_folder}/libc++.a.new" COMMAND_ERROR_IS_FATAL ANY)
  file(RENAME "${_scfa_libcxx_folder}/libc++.a.new" "${_scfa_libcxx_folder}/libc++.a")
endif()
link_directories(BEFORE "${_scfa_libcxx_folder}")
