# scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
# Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
# Fails when the machine code of the software x87's fast paths (ARM64) loses what makes it fast. No timing: it counts.
#
#   cmake -DOBJDUMP=<llvm-objdump> -DNM=<llvm-nm> -DOBJECTS=<object|...> [-DAPPLE_NAMES=ON]
#         [-DCOMPILER=<clang++> -DTARGET=<its --target=, if any>] -P ScfaCheckX87Shape.cmake
#
# With link-time optimization an object is LLVM bitcode, and the linker makes the machine code. COMPILER then makes it
# of each object alone, as the linker does: the options travel in the bitcode, and each function gets its own
# section.

cmake_minimum_required(VERSION 3.25)
set(_doc "docs/development/X87_MATH.md, Compiler settings")

# GUARDED(speed): what each routine may cost.
#   Why: a slower routine gives the same bits, so no other test sees it.
#   Evidence: https://github.com/Draiget/scfa-re/blob/master/docs/development/X87_MATH.md#compiler-settings
#   Guard: this file. A routine of legacy/math/X87Soft.h without a row fails.
#   To change it: a row grows only with a measurement that shows the routine is no slower.
#
# <routine>|<instructions>|<movk>|<fmov from an integer register>: about a tenth more than the largest of Apple clang,
# LLVM and the NDK's clang give. A constant loaded from its table takes neither of the last two; one built from
# integers takes up to three movk and one fmov (https://github.com/llvm/llvm-project/issues/229238).
set(_routines
  "Sinf|51|0|1"
  "Cosf|51|0|1"
  "SinCosf|64|0|1"
  "Tanf|54|0|1"
  "Atan2f|79|1|0"
  "Acos|235|0|13"
  "Asin|235|0|13"
  "Acosf|70|0|0"
  "Asinf|66|0|0"
  "Pow|125|2|8"
  "Atan2Difference|161|1|2"
  "Atan2Plus|93|1|2"
  "SinTimesCos|98|0|2"
  "CosTimesCos|92|0|2"
  "SinOfProductTimes|91|0|2"
  "SlerpSphericalBlend|349|0|11"
  "IntrinsicExp|52|1|3"
  "IntrinsicLn|47|1|0"
  "IntrinsicLog10|48|1|0"
  "IntrinsicLnQuotient|77|2|1"
  "ScaledLnQuotient|60|1|1"
  "TwisterWordInRange|41|0|1"
  "BilinearHeight|69|0|0"
  "SubtractBilinearHeight|74|0|0"
  "ScaleVectorMaxLength|37|0|0"
  "ScaleVectorToLength|42|0|0"
  "ScaleVector|39|0|0"
  "BoxRadiusOnAxis|128|0|0"
  "BoxRadiiOnAxes|121|0|0"
  "ScaleVectorToLengthOf|70|0|0"
  "Multiply|16|0|0"
  "SmallRemainder|27|0|1"
  "VectorLengthZYX|28|0|0")
# This one keeps operands across the call of its fallback, so every call stores and loads a few registers. The others
# jump to a cold function with their own operands (legacy/math/x87/X87Soft*.cpp). A routine that no longer keeps one
# leaves the list.
set(_framed SlerpSphericalBlend)

set(_code "")
set(_symbols "")
if(APPLE_NAMES)
  set(_prefix "_")
endif()
string(REPLACE "|" ";" OBJECTS "${OBJECTS}")
if(NOT OBJECTS)
  message(FATAL_ERROR "OBJECTS names no object of the software x87")
endif()
foreach(_object IN LISTS OBJECTS)
  # Bitcode begins with its own mark, on Apple's systems with that of a wrapper around it. Its machine code goes from the
  # compiler to the readers through pipes: a test leaves no file.
  file(READ "${_object}" _mark LIMIT 4 HEX)
  set(_make "")
  set(_from "${_object}")
  if(_mark MATCHES "^(4243c0de|dec0170b)$")
    set(_for "")
    if(TARGET)
      set(_for "--target=${TARGET}")
    endif()
    set(_make COMMAND "${COMPILER}" --no-default-config ${_for} -x ir -O2 -ffunction-sections -c "${_object}" -o -)
    set(_from -)
  endif()
  execute_process(${_make} COMMAND "${OBJDUMP}" -d -r --no-show-raw-insn "${_from}"
    OUTPUT_VARIABLE _part ERROR_VARIABLE _error RESULTS_VARIABLE _status)
  execute_process(${_make} COMMAND "${NM}" -m "${_from}" OUTPUT_VARIABLE _names ERROR_QUIET)
  if(NOT _status MATCHES "^0(;0)?$" OR NOT _part MATCHES "Disassembly of section")
    message(FATAL_ERROR "The machine code of ${_object} cannot be read: ${_error}")
  endif()
  string(REPLACE ";" "," _part "${_part}")
  # The disassembler calls the first function of a Mach-O object by the assembler's own label.
  if(APPLE_NAMES AND _names MATCHES "(^|\n)0+ \\(__TEXT,__text\\) [^\n]*external (_[^\n ]*)\n")
    string(REPLACE "\n0000000000000000 <ltmp0>:\n" "\n0000000000000000 <${CMAKE_MATCH_2}>:\n" _part "${_part}")
  endif()
  string(APPEND _code "${_part}\n")
  string(APPEND _symbols "${_names}\n")
endforeach()

# Sets _symbol to the whole name of the function whose name begins with _mangled, and _body to its code; both to
# nothing when no object has it.
macro(scfa_x87_find_function _mangled)
  set(_symbol "")
  set(_body "")
  if(_code MATCHES "\n[0-9a-f]+ <(${_mangled}[a-zA-Z0-9_]*)>:\n")
    set(_symbol "${CMAKE_MATCH_1}")
    string(FIND "${_code}" "<${_symbol}>:\n" _begin)
    string(SUBSTRING "${_code}" ${_begin} -1 _body)
    string(FIND "${_body}" "\n\n" _end)
    string(SUBSTRING "${_body}" 0 ${_end} _body)
  endif()
endmacro()

set(_errors "")
set(_known "")
foreach(_row IN LISTS _routines)
  string(REPLACE "|" ";" _row "${_row}")
  list(GET _row 0 _name)
  list(GET _row 1 _most)
  list(GET _row 2 _most_movk)
  list(GET _row 3 _most_fmov)
  string(LENGTH "${_name}" _length)
  list(APPEND _known "${_name}")
  scfa_x87_find_function("${_prefix}_ZN2fa3x87${_length}${_name}E")
  if(NOT _symbol)
    list(APPEND _errors "${_name}: not in the object: remove its row with the routine")
    continue()
  endif()

  string(REGEX MATCHALL "\n +[0-9a-f]+:[ \t]+[a-z][^\n]*" _instructions "${_body}")
  list(FILTER _instructions EXCLUDE REGEX ":[ \t]+(nop|udf)")
  list(LENGTH _instructions _count)
  if(_count GREATER _most)
    list(APPEND _errors "${_name}: ${_count} instructions, at most ${_most}")
  endif()
  # A common path that moved into the cold function leaves only a jump here, which no limit above sees.
  math(EXPR _least "${_most} / 2")
  if(_count LESS _least)
    list(APPEND _errors "${_name}: ${_count} instructions, at least ${_least}: its common path is elsewhere, so every "
      "call takes the rare one. A routine that became shorter gets a smaller row")
  endif()
  set(_movk ${_instructions})
  list(FILTER _movk INCLUDE REGEX "[ \t]movk[ \t]")
  list(LENGTH _movk _count)
  if(_count GREATER _most_movk)
    list(APPEND _errors
      "${_name}: ${_count} movk, at most ${_most_movk}: load constants (Loaded(), x87/fast/Constants.h)")
  endif()
  set(_fmov ${_instructions})
  list(FILTER _fmov INCLUDE REGEX "[ \t]fmov[ \t]+d[0-9]+, x")
  list(LENGTH _fmov _count)
  if(_count GREATER _most_fmov)
    list(APPEND _errors
      "${_name}: ${_count} fmov from integers, at most ${_most_fmov}: load constants (Loaded(), x87/fast/Constants.h)")
  endif()
  # A frame set up before the first branch is paid by every call; one a rare path sets up for itself is not.
  string(REGEX REPLACE "[ \t](b\\.|cbn?z|tbn?z|ret|bl?[ \t]).*" "" _entry "${_body}")
  if(NOT _name IN_LIST _framed AND _entry MATCHES "[^a-z]sp[^a-z]")
    list(APPEND _errors "${_name}: has a stack frame at its entry: something is kept across a call")
  endif()
  # ELF names the section after the mark; Mach-O marks the symbol cold and keeps one section.
  if(NOT APPLE_NAMES AND NOT _code MATCHES "section \\.text\\.hot\\.${_symbol}:")
    list(APPEND _errors "${_name}: not in the hot section: the hot mark of X87Soft.h is gone")
  endif()

  string(REGEX MATCHALL "(BRANCH26|CALL26|JUMP26)[ \t]+[^\n]*" _calls "${_body}")
  list(TRANSFORM _calls REPLACE "^[A-Z0-9]+[ \t]+" "")
  list(REMOVE_DUPLICATES _calls)
  foreach(_callee IN LISTS _calls)
    if(APPLE_NAMES)
      string(REGEX MATCH "\\[cold func\\] ${_callee}\n" _cold "${_symbols}")
    elseif(_callee MATCHES "^\\.text\\.unlikely\\.")
      # A function of an unnamed namespace, named by its section.
      set(_cold "${_callee}")
    else()
      string(REGEX MATCH "section \\.text\\.unlikely\\.${_callee}:" _cold "${_code}")
    endif()
    if(NOT _cold)
      list(APPEND _errors
        "${_name}: calls ${_callee}: a fast path calls only its fallback, marked [[gnu::cold, gnu::noinline]]")
    endif()
  endforeach()
endforeach()

# The exact logarithm divides once, by a reciprocal: GUARDED(speed) at DivideFraction(), x87/common/WideInt.h. The
# compiler's own 128-bit division would be a call of its runtime. Compilers differ in which of the logarithm's functions
# they keep out of line.
foreach(_name IN ITEMS 5exact11IntrinsicLn 6detail9microcode9TimesLog2 6detail9microcode4Log2)
  scfa_x87_find_function("${_prefix}_ZN2fa3x87${_name}E")
  if(_body MATCHES "(BRANCH26|CALL26|JUMP26)[ \t]+_+u?(div|mod|divmod)ti[34]")
    list(APPEND _errors "${_symbol}: calls the compiler's 128-bit division: use DivideFraction(), x87/common/WideInt.h")
  elseif(NOT _symbol AND _name MATCHES "^5exact")
    list(APPEND _errors "exact::IntrinsicLn: not in the object: name another exact logarithm here")
  endif()
endforeach()

# A new routine needs a row.
string(REGEX MATCHALL "\n[0-9a-f]+ <${_prefix}_ZN2fa3x87[0-9]+[A-Za-z0-9]+E" _public "${_code}")
foreach(_symbol IN LISTS _public)
  string(REGEX MATCH "x87([0-9]+)(.*)$" _ "${_symbol}")
  string(SUBSTRING "${CMAKE_MATCH_2}" 0 ${CMAKE_MATCH_1} _name)
  # A longer name is a nested namespace's (exact, testing), whose mangling has a second length.
  if(_name MATCHES "^[A-Z]" AND NOT _name IN_LIST _known)
    list(APPEND _errors "${_name}: has no row in cmake/ScfaCheckX87Shape.cmake")
  endif()
endforeach()

if(_errors)
  list(REMOVE_DUPLICATES _errors)
  list(JOIN _errors "\n  " _errors)
  message(FATAL_ERROR "The software x87's fast paths lost their shape (${_doc}):\n  ${_errors}\n  in ${OBJECTS}")
endif()
list(LENGTH _routines _count)
message(STATUS "${_count} fast paths of the software x87 have their shape")
