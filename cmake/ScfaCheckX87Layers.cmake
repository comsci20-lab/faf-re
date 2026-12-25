# scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
# Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
# Fails when a file includes a header of the software x87 it has no business with, or a header loses a mark its speed
# or its bits rest on.
#
#   cmake -DROOT=<source tree> -P ScfaCheckX87Layers.cmake

cmake_minimum_required(VERSION 3.25)
include("${CMAKE_CURRENT_LIST_DIR}/ScfaGlob.cmake")
scfa_glob_pattern(_root "${ROOT}")
set(_doc "docs/development/X87_MATH.md, Compiler settings")
set(_math "${ROOT}/src/legacy/math")
set(_errors "")

# --- Who includes what --------------------------------------------------------------------
# Kernels compiled into another file get that file's options, so only the folders whose commands
# ScfaCheckX87Commands.cmake reads may do so, and the engine reaches the math through X87Math.h alone.
#
# Inside legacy/math/x87 the fast paths and the model of Intel's procedures never include each other, so that an error
# in one cannot reach the other, which it is compared with. The entry files, which join them, include all.
#
# <header>|<files that may include it>
set(_soft "src/legacy/math/(X87Soft\\.h|x87/X87Soft[A-Za-z]+\\.cpp)")
set(_outside "${_soft}|tests/x87_soft/.*|tools/x87-oracle/.*")
set(_x87 "src/legacy/math/x87")
set(_layers
  "x87/common/[A-Za-z0-9]+\\.h|${_outside}|${_x87}/(common|intel|model|fast)/.*"
  "x87/intel/[A-Za-z0-9]+\\.h|${_outside}|${_x87}/(intel|model)/.*"
  "x87/model/[A-Za-z0-9]+\\.h|${_outside}|${_x87}/model/.*"
  "x87/fast/[A-Za-z0-9]+\\.h|${_outside}|${_x87}/fast/.*"
  "X87FastRoutines\\.h|tests/x87_soft/X87FastTests\\.cpp|tools/x87-oracle/X87FastProof\\.cpp"
  "X87Soft[A-Za-z]+\\.cpp|tests/x87_soft/X87(VisibleTests\\.cpp|CountedEntries\\.h)"
  "X87Soft\\.h|${_soft}|${_x87}/fast/.*|src/legacy/math/X87Math(Soft)?\\.h|tests/x87_soft/.*|tools/x87-oracle/.*"
  "X87MathSoft\\.h|src/legacy/math/X87Math\\.h"
  "X87Routines\\.h|src/legacy/math/(X87Math|x87/X87Soft[A-Za-z]+)\\.cpp|tests/x87_soft/X87CountedEntries\\.h|tools/x87-oracle/X87(Oracle\\.cpp|Cases\\.h)")
# An include of the software x87, by its path from src or from a folder beside it.
set(_kernel_include
  "^[ \t]*#[ \t]*include[ \t]*[\"<](x87/|.*(/x87/|X87(Soft|Routines|MathSoft|FastRoutines)))")
foreach(_planted IN ITEMS "legacy/math/x87/fast/A.h" "x87/fast/A.h" "../math/x87/fast/A.h" "X87Soft.h")
  if(NOT "#include \"${_planted}\"" MATCHES "${_kernel_include}")
    message(FATAL_ERROR "cmake/ScfaCheckX87Layers.cmake does not see an include of ${_planted}")
  endif()
endforeach()
foreach(_directory src tests tools)
  file(GLOB_RECURSE _files RELATIVE "${ROOT}"
    "${_root}/${_directory}/*.h" "${_root}/${_directory}/*.hpp" "${_root}/${_directory}/*.inl"
    "${_root}/${_directory}/*.inc" "${_root}/${_directory}/*.cpp" "${_root}/${_directory}/*.mm")
  foreach(_file IN LISTS _files)
    file(STRINGS "${ROOT}/${_file}" _includes REGEX "${_kernel_include}")
    # A header of legacy/math/x87 is named by its path from src, which the patterns below read.
    if(_file MATCHES "^${_x87}/")
      file(STRINGS "${ROOT}/${_file}" _relative REGEX "^[ \t]*#[ \t]*include[ \t]*\"[^\"]*\\.h\"")
      list(FILTER _relative EXCLUDE REGEX "\"(legacy/math/|platform/NanSign\\.h\")")
      foreach(_include IN LISTS _relative)
        list(APPEND _errors "${_file}: ${_include}: write the path from src, legacy/math/..., so that this check reads it")
      endforeach()
    endif()
    foreach(_include IN LISTS _includes)
      foreach(_layer IN LISTS _layers)
        string(FIND "${_layer}" "|" _bar)
        string(SUBSTRING "${_layer}" 0 ${_bar} _header)
        math(EXPR _bar "${_bar} + 1")
        string(SUBSTRING "${_layer}" ${_bar} -1 _allowed)
        if(_include MATCHES "[/\"<]${_header}[\">]" AND NOT _file MATCHES "^(${_allowed})$")
          list(APPEND _errors "${_file}: ${_include}: not for this file. The engine includes "
            "legacy/math/X87Math.h, the tests are in tests/x87_soft, the tools in tools/x87-oracle, and in legacy/math/x87 "
            "fast/ and intel/ or model/ never include each other")
        endif()
      endforeach()
    endforeach()
  endforeach()
endforeach()

# --- Marks --------------------------------------------------------------------------------
file(GLOB_RECURSE _headers "${_root}/src/legacy/math/x87/*.h")
file(GLOB _entries "${_root}/src/legacy/math/x87/*.cpp")
foreach(_header IN LISTS _headers)
  file(READ "${_header}" _text)
  file(RELATIVE_PATH _name "${_math}" "${_header}")
  if(NOT _text MATCHES "\n#pragma clang fp contract\\(off\\)\n")
    list(APPEND _errors "${_name}: has no '#pragma clang fp contract(off)': in a file with other options its products "
      "and sums fuse, which changes the stored bits")
  endif()
endforeach()
foreach(_file IN LISTS _headers _entries ITEMS "${_math}/X87Soft.h" "${_math}/X87MathSoft.h")
  file(STRINGS "${_file}" _flags REGEX "fpsr|FPSR|mxcsr|MXCSR|fetestexcept|_mm_getcsr|__arm_rsr|__builtin_readflm|<c?fenv")
  if(_flags)
    get_filename_component(_name "${_file}" NAME)
    list(APPEND _errors "${_name}: reads the processor's floating-point flags: the compiler may fold or move the "
      "operation that sets one, which changes the stored bits. Take the exactness from the values, as TwoSum does")
  endif()
endforeach()

file(READ "${_math}/X87Soft.h" _public)
string(FIND "${_public}" "\n#pragma clang attribute push(__attribute__((hot)), apply_to = function)\n" _push)
string(FIND "${_public}" "\n#pragma clang attribute pop\n" _pop)
string(FIND "${_public}" ") noexcept;" _first)
string(FIND "${_public}" "namespace testing" _testing)
if(_push EQUAL -1 OR _pop EQUAL -1 OR _push GREATER _first OR _pop LESS _push OR _testing LESS _pop)
  list(APPEND _errors "X87Soft.h: the routines are not all between the hot mark ('#pragma clang attribute push') and "
    "its pop: they would lie among the exact model's code")
else()
  string(SUBSTRING "${_public}" ${_pop} -1 _after)
  string(REGEX REPLACE "namespace testing.*" "" _after "${_after}")
  if(_after MATCHES "noexcept")
    list(APPEND _errors "X87Soft.h: a routine is declared after the hot mark's pop")
  endif()
endif()

# --- The way from the engine --------------------------------------------------------------------
file(READ "${_math}/X87MathSoft.h" _forwards)
file(STRINGS "${_math}/X87Math.h" _included REGEX "#include \"legacy/math/X87MathSoft\\.h\"")
if(NOT _included)
  list(APPEND _errors "X87Math.h: does not include X87MathSoft.h, so each call takes two more")
endif()
if(_forwards MATCHES "[^/] [*] [a-z]" AND NOT _forwards MATCHES "\n#pragma clang fp contract\\(off\\)\n")
  list(APPEND _errors "X87MathSoft.h: multiplies without '#pragma clang fp contract(off)': in a caller with other "
    "options the sum fuses, which changes the stored bits")
endif()
# X87Math.cpp has the domain's bounds before the inverse angles and the power.
set(_dispatched Acos Asin Pow Acosf Asinf)
string(REGEX REPLACE "namespace testing.*" "" _public "${_public}")
string(REGEX MATCHALL "[A-Z][A-Za-z0-9]+\\([^()]*\\) noexcept" _routines "${_public}")
foreach(_routine IN LISTS _routines)
  string(REGEX REPLACE "\\(.*" "" _routine "${_routine}")
  string(FIND "${_forwards}" "x87::${_routine}(" _at)
  file(STRINGS "${_math}/X87Math.h" _direct REGEX "x87::${_routine}\\(")
  if(_at EQUAL -1 AND NOT _direct AND NOT _routine IN_LIST _dispatched)
    list(APPEND _errors "${_routine}: X87MathSoft.h does not forward to it, so its callers take two more calls")
  endif()
endforeach()

if(_errors)
  list(JOIN _errors "\n  " _errors)
  message(FATAL_ERROR "The layers of the software x87 (${_doc}):\n  ${_errors}")
endif()
message(STATUS "The software x87's files include each other as they should")
