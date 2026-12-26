# scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
# Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
# Engine addition (#978): fails when the simulation's ARM64 machine code has an `fnmul`, a product and a minus in one.
#
# Compilers make it from `-(a * b)` and from `(-a) * b` alike, and it turns the product. For a NaN the two differ, so an
# ARM64 player and a PC would hold other bits. platform::Minus (src/platform/NanSign.h) is the minus of the original game.
#
#   cmake -DOBJDUMP=<llvm-objdump> -DGREP=<grep> -DPROGRAM=<the linked program, with its symbols>
#     [-DNM=<llvm-nm> -DSIMULATION=<file that names the simulation's objects>] -P ScfaCheckNanSign.cmake
#
# With SIMULATION a function counts only when one of these objects defines it: the client draws too, and what it draws
# reaches no checksum.

if(NOT OBJDUMP OR NOT GREP OR NOT PROGRAM)
  message(FATAL_ERROR "ScfaCheckNanSign.cmake needs OBJDUMP ('${OBJDUMP}'), GREP ('${GREP}') and PROGRAM ('${PROGRAM}')")
endif()

# BoxSphereSweep only compares the product. A static program also holds the C library's strtod, which makes no product
# that is invalid. The client of a server predicts what it draws until the server's next record. The software x87 is not
# here: a recorded profile copies its fast paths into their callers, whose names say nothing of it, so it writes
# platform::Product (src/platform/NanSign.h) and has no such instruction.
set(_allowed "BoxSphereSweep::" "^_*strtodg?$" "^scfa::remote::client::")
list(JOIN _allowed "|" _allowed)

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
  message(FATAL_ERROR "A product and a minus are one instruction (fnmul) in:${_wrong}\n"
    "Write platform::Minus(a * b) or platform::Minus(a) * b there: src/platform/NanSign.h says why.")
endif()
