# scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
# Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
# Engine addition (#978): fails when the simulation's ARM64 machine code has an `fnmul`, a product and a minus in one.
#
# Compilers make it from `-(a * b)` and from `(-a) * b` alike, and it turns the product. For a NaN the two differ, so an
# ARM64 player and a PC would hold other bits. platform::Minus (src/platform/NanSign.h) is the minus of the original game.
#
#   scfa_check_nan_sign(<program> [SHARED_WITH_DRAWING])   each optimized link of an ARM64 <program> looks, in seconds
#   scfa_check_nan_sign(<program> OBJECTS <object>...)     the same on Windows
#
#   cmake -DOBJDUMP=<llvm-objdump> -DGREP=<grep> -DPROGRAM=<the linked program, with its symbols>
#     [-DNM=<llvm-nm> -DSIMULATION=<file that names the simulation's objects>]
#     [-DSYMBOLIZER=<llvm-symbolizer> -DSIMULATION=<as above>] -P ScfaCheckNanSign.cmake
#
# With SIMULATION a function counts only when one of these objects defines it: the client draws too, and what it draws
# reaches no checksum. A program for Windows has its names in the .pdb beside it, where SYMBOLIZER finds them. They are not
# those of llvm-nm (a lambda has another one), so there the source file of a function says whose it is.

include("${CMAKE_CURRENT_LIST_DIR}/ScfaPolicy.cmake" NO_POLICY_SCOPE)

if(NOT CMAKE_SCRIPT_MODE_FILE)
  function(scfa_check_nan_sign _target)
    cmake_parse_arguments(PARSE_ARGV 1 _check "SHARED_WITH_DRAWING" "" "OBJECTS")
    if(NOT SCFA_ARCH_ARM64)
      return()
    endif()
    # On a Windows host Git brings it, beside the programs in PATH.
    find_program(SCFA_GREP grep HINTS "$ENV{ProgramFiles}/Git/usr/bin")
    mark_as_advanced(SCFA_GREP)
    if(SCFA_PLATFORM_WINDOWS)
      set(_objdump "${SCFA_LLVM_ROOT}/bin/llvm-objdump.exe")
      set(_names_option SYMBOLIZER)
      set(_names "${SCFA_LLVM_ROOT}/bin/llvm-symbolizer.exe")
    else()
      set(_objdump "${CMAKE_OBJDUMP}")
      set(_names_option NM)
      set(_names "${CMAKE_NM}")
    endif()
    if(NOT SCFA_GREP OR NOT _objdump OR NOT _names)
      message(FATAL_ERROR "An ARM64 build looks at its machine code (cmake/ScfaCheckNanSign.cmake) with grep "
        "('${SCFA_GREP}'), llvm-objdump ('${_objdump}') and a reader of names ('${_names}'). Install what is missing, or "
        "name it: -DSCFA_GREP=<path>, -DCMAKE_OBJDUMP=<path>, -DCMAKE_NM=<path>. On Windows Git has grep in usr/bin.")
    endif()
    set(_options "-DOBJDUMP=${_objdump}" "-DGREP=${SCFA_GREP}" "-DPROGRAM=$<TARGET_FILE:${_target}>")
    if(_check_SHARED_WITH_DRAWING OR _check_OBJECTS)
      set(_simulation "$<TARGET_OBJECTS:scfa_sim>;$<TARGET_OBJECTS:scfa_x87_soft>")
      if(_check_OBJECTS)
        set(_simulation "${_check_OBJECTS}")
      endif()
      set(_objects "${CMAKE_CURRENT_BINARY_DIR}/nan-sign-objects-${_target}-$<CONFIG>.txt")
      file(GENERATE OUTPUT "${_objects}" CONTENT "\"$<JOIN:$<FILTER:${_simulation},EXCLUDE,[.]pch$>,\"\n\">\"\n")
      list(APPEND _options "-D${_names_option}=${_names}" "-DSIMULATION=${_objects}")
    endif()
    add_custom_command(TARGET ${_target} POST_BUILD
      COMMAND "$<IF:$<CONFIG:Debug>,${CMAKE_COMMAND};-E;true,${CMAKE_COMMAND};${_options};-P;${PROJECT_SOURCE_DIR}/cmake/ScfaCheckNanSign.cmake>"
      COMMAND_EXPAND_LISTS
      COMMENT "Checking the machine code of ${_target} for a joined product and minus"
      VERBATIM)
  endfunction()
  return()
endif()

if(NOT OBJDUMP OR NOT GREP OR NOT PROGRAM)
  message(FATAL_ERROR "ScfaCheckNanSign.cmake needs OBJDUMP ('${OBJDUMP}'), GREP ('${GREP}') and PROGRAM ('${PROGRAM}')")
endif()

# BoxSphereSweep only compares the product. A static program also holds the C library's strtod, which makes no product
# that is invalid. The client of a server predicts what it draws until the server's next record. The software x87 is not
# here: a recorded profile copies its fast paths into their callers, whose names say nothing of it, so it writes
# platform::Product (src/platform/NanSign.h) and has no such instruction. The shield ripples and the weather's slow changes
# are only drawn, and stand in headers that no source of the simulation includes.
set(_allowed "BoxSphereSweep::" "^_*strtodg?$" "^scfa::remote::client::" "^moho::shieldripple::"
  "^moho::environment::(Glide|HourTravel)::")
list(JOIN _allowed "|" _allowed)
set(_advice "Write platform::Minus(a * b) or platform::Minus(a) * b there: src/platform/NanSign.h says why.")

if(SYMBOLIZER)
  # Sets <out> to the functions of <places>, "<address>\n<function>\n<file>:<line>:<column>\n" for each, that are neither
  # allowed nor of a source that the simulation has not. An inline function of a header belongs to nobody: it counts.
  function(wrong_places out places objects)
    string(REGEX MATCHALL "0x[0-9a-f]+\n[^\n]*\n[^\n]*\n" places "${places}")
    set(wrong "")
    foreach(place IN LISTS places)
      string(REGEX MATCH "^0x[0-9a-f]+\n([^\n]*)\n([^\n]*):[0-9]+:[0-9]+" place "${place}")
      set(function "${CMAKE_MATCH_1}")
      string(REPLACE "\\" "/" file "${CMAKE_MATCH_2}")
      if(function MATCHES "${_allowed}" OR NOT file MATCHES "^.*/src/(.*)$") # a library has no place of ours
        continue()
      endif()
      set(file "${CMAKE_MATCH_1}")
      if(file MATCHES "[.]c(pp)?$") # log2.c of the C library has such a place too
        string(FIND "${objects}" "/${file}.obj\"" at)
        if(at EQUAL -1)
          continue()
        endif()
      endif()
      string(APPEND wrong "${function} (src/${file})\n")
    endforeach()
    set(${out} "${wrong}" PARENT_SCOPE)
  endfunction()

  # Planted: what has to be found, and what has to be let through.
  set(_known "\"a/scfa_engine.dir/moho/sim/A.cpp.obj\"\n\"a/scfa_engine.dir/./moho/sim/B.cpp.obj\"\n")
  foreach(_row IN ITEMS "f|moho/sim/A.cpp|ON" "f|moho/sim/B.cpp|ON" "f::<lambda_1>::operator()|moho/math/V.h|ON"
      "Box|moho/ui/A.cpp|OFF" "log2|math/log2.c|OFF" "`anonymous namespace'::BoxSphereSweep::Hit|moho/sim/A.cpp|OFF")
    string(REPLACE "|" ";" _row "${_row}")
    list(GET _row 0 _name)
    list(GET _row 1 _file)
    list(GET _row 2 _expected)
    string(REPLACE "/" "\\" _file "${_file}")
    wrong_places(_wrong "0x14\n${_name}\nG:\\x\\src\\${_file}:2:0\n" "${_known}")
    if((_wrong AND NOT _expected) OR (_expected AND NOT _wrong))
      message(FATAL_ERROR "ScfaCheckNanSign.cmake is wrong about an fnmul of '${_name}' in ${_file}")
    endif()
  endforeach()

  execute_process(
    COMMAND "${OBJDUMP}" -d --no-show-raw-insn "${PROGRAM}"
    COMMAND "${GREP}" -E "[[:space:]]fn?mul[[:space:]]"
    OUTPUT_VARIABLE _found ERROR_VARIABLE _error RESULTS_VARIABLE _statuses)
  if(NOT _statuses STREQUAL "0;0")
    message(FATAL_ERROR "${OBJDUMP} or ${GREP} failed on ${PROGRAM} (${_statuses}), so nothing was checked: ${_error}")
  endif()
  # Beside the instruction itself a few plain products: their files show that the names and lines are there at all.
  string(REGEX MATCHALL "[0-9a-f]+:[ \t]+fnmul" _asked "${_found}")
  string(SUBSTRING "${_found}" 0 20000 _plain)
  string(REGEX MATCHALL "[0-9a-f]+:[ \t]+fmul" _plain "${_plain}")
  list(APPEND _asked ${_plain})
  list(TRANSFORM _asked REPLACE "^([0-9a-f]+):.*$" "0x\\1")
  list(JOIN _asked "\n" _asked)
  file(WRITE "${PROGRAM}.products.txt" "${_asked}\n")
  execute_process(
    COMMAND "${SYMBOLIZER}" "--obj=${PROGRAM}" --functions=short --no-inlines --addresses
    INPUT_FILE "${PROGRAM}.products.txt"
    OUTPUT_VARIABLE _places ERROR_VARIABLE _error RESULT_VARIABLE _status)
  file(REMOVE "${PROGRAM}.products.txt")
  if(NOT _status EQUAL 0 OR NOT _places MATCHES "[/\\]src[/\\]moho[/\\]")
    message(FATAL_ERROR
      "${SYMBOLIZER} names no source of ${PROGRAM} (${_status}), so nothing was checked: is its .pdb there? ${_error}")
  endif()
  # Only the places with the instruction, which were asked for first.
  string(REGEX MATCHALL "[ \t]fnmul" _count "${_found}")
  list(LENGTH _count _count)
  string(REGEX MATCHALL "0x[0-9a-f]+\n[^\n]*\n[^\n]*\n" _places "${_places}")
  list(SUBLIST _places 0 ${_count} _places)
  list(JOIN _places "" _places)
  file(READ "${SIMULATION}" _names)
  string(REPLACE "\\" "/" _names "${_names}")
  wrong_places(_wrong "${_places}" "${_names}")
  string(REGEX REPLACE "([^\n]+)\n" "\n  \\1" _wrong "${_wrong}")
  if(_wrong)
    message(FATAL_ERROR "A product and a minus are one instruction (fnmul) in:${_wrong}\n${_advice}")
  endif()
  return()
endif()

# The disassembly has 100 MB of text: only the names and the instruction come here.
execute_process(
  COMMAND "${OBJDUMP}" -d --demangle --no-show-raw-insn "${PROGRAM}"
  COMMAND "${GREP}" -E ">:$|[[:space:]]fnmul"
  COMMAND "${GREP}" -B1 -E "[[:space:]]fnmul|<.*CSimDriver.*>:$"
  OUTPUT_VARIABLE _found ERROR_VARIABLE _error RESULTS_VARIABLE _statuses)
if(NOT _statuses STREQUAL "0;0;0")
  message(FATAL_ERROR "${OBJDUMP} or ${GREP} failed on ${PROGRAM} (${_statuses}), so nothing was checked: ${_error}")
endif()
# A program without names would pass whatever it holds: each of ours has the functions of moho::CSimDriver.
if(NOT _found MATCHES "CSimDriver[^\n]*>:")
  message(FATAL_ERROR "${PROGRAM} has no names of its functions, so nothing was checked")
endif()

if(_found MATCHES "^[^\n<]*[ \t]fnmul")
  message(FATAL_ERROR "${PROGRAM} has an fnmul before the first name of a function")
endif()
# Sets <out> to the functions of the disassembly <found> that have the instruction and may not, a line for each. With
# <names>, what llvm-nm said of the simulation's objects, only to those that it has.
function(wrong_functions out found names)
  string(REGEX MATCHALL "[^\n]*>:\n[^\n]*[ \t]fnmul" places "${found}")
  set(wrong "")
  foreach(place IN LISTS places)
    string(REGEX REPLACE "^[0-9a-f]+ <(.*)>:\n.*$" "\\1" function "${place}")
    # The endings of the linker and the optimizer, of which the objects know nothing: "f(int) (.llvm.1)",
    # "f(int) (.cold)", "f(int) (.specialized.1)", and in C "f.cold.1".
    string(REGEX REPLACE
      "( [(][.][^()]*[)]|[.](llvm|cold|part|constprop|isra|specialized)([.][0-9]+)*)+$" "" function "${function}")
    if(function MATCHES "${_allowed}")
      continue()
    endif()
    # A piece that several functions share has a name of its own. Nobody can say from it that the simulation is not among
    # them, so it stops the build rather than pass unseen: the disassembly shows who calls it.
    if(names AND NOT function MATCHES "OUTLINED_FUNCTION_[0-9]+$")
      # An object can hold a function in a changed form alone, as "f(int) (.specialized.1)" or "f.cold.1".
      set(known OFF)
      foreach(end IN ITEMS "\n" " (." ".")
        string(FIND "\n${names}\n" "\n${function}${end}" at)
        if(NOT at EQUAL -1)
          set(known ON)
        endif()
      endforeach()
      if(NOT known)
        continue()
      endif()
    endif()
    string(APPEND wrong "${function}\n")
  endforeach()
  set(${out} "${wrong}" PARENT_SCOPE)
endfunction()

# Planted: each name that a link can give a function of the simulation, and what has to be let through.
set(_known "h()\nf(int)\ng\nk(int) (.specialized.1)\nfa::x87::Pow(float)\n(anonymous namespace)::BoxSphereSweep::Hit(float)")
foreach(_name IN ITEMS "f(int)" "f(int) (.cold)" "f(int) (.cold.1)" "f(int) (.llvm.42)" "f(int) (.specialized.1)"
    "f(int) (.llvm.42) (.cold)" "g.cold.1" "OUTLINED_FUNCTION_7" "k(int) (.specialized.2)" "fa::x87::Pow(float)")
  wrong_functions(_wrong "0a <${_name}>:\n  4: fnmul s0, s1, s2" "${_known}")
  if(NOT _wrong)
    message(FATAL_ERROR "ScfaCheckNanSign.cmake no longer finds an fnmul in '${_name}'")
  endif()
endforeach()
foreach(_name IN ITEMS "draw(int)" "draw(int) (.cold)" "f(int, int)" "(anonymous namespace)::BoxSphereSweep::Hit(float)")
  wrong_functions(_wrong "0a <${_name}>:\n  4: fnmul s0, s1, s2" "${_known}")
  if(_wrong)
    message(FATAL_ERROR "ScfaCheckNanSign.cmake blames '${_name}', which is none of the simulation or allowed")
  endif()
endforeach()

set(_names "")
if(SIMULATION)
  execute_process(COMMAND "${NM}" --defined-only --demangle --format=just-symbols "@${SIMULATION}"
    OUTPUT_VARIABLE _names ERROR_VARIABLE _error RESULT_VARIABLE _status)
  if(NOT _status EQUAL 0 OR NOT _names)
    message(FATAL_ERROR "${NM} failed on the simulation's objects (${_status}), so nothing was checked: ${_error}")
  endif()
  # The software x87 is a library of its own, so its objects are easily left out, and what it computes reaches every beat.
  if(NOT _names MATCHES "\nfa::x87::Atan2f")
    message(FATAL_ERROR "${SIMULATION} does not name the objects of the software x87, so they were not checked")
  endif()
endif()
wrong_functions(_wrong "${_found}" "${_names}")
string(REGEX REPLACE "([^\n]+)\n" "\n  \\1" _wrong "${_wrong}")
if(_wrong)
  message(FATAL_ERROR "A product and a minus are one instruction (fnmul) in:${_wrong}\n${_advice}")
endif()
