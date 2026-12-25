# scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
# Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
# Engine addition (#262): fails when an object file calls anything outside a list. For code whose results
# must not come from the host's libraries, and whose speed must not go into calls.
#
#   cmake -DNM=<nm> -DOBJECTS=<object;...> -DALLOWED=<regex> -P ScfaCheckObjectCalls.cmake

if(NOT NM OR NOT OBJECTS OR NOT ALLOWED)
  message(FATAL_ERROR "ScfaCheckObjectCalls.cmake needs NM ('${NM}'), OBJECTS ('${OBJECTS}') and ALLOWED ('${ALLOWED}')")
endif()

foreach(_object IN LISTS OBJECTS)
  execute_process(COMMAND "${NM}" -u "${_object}" OUTPUT_VARIABLE _lines ERROR_VARIABLE _error RESULT_VARIABLE _status)
  if(NOT _status EQUAL 0)
    message(FATAL_ERROR "${NM} cannot read ${_object}: ${_error}")
  endif()
  string(REPLACE "\n" ";" _lines "${_lines}")
  foreach(_line IN LISTS _lines)
    # ELF prints "U name", Mach-O "_name".
    if(NOT _line MATCHES "([^ ]+)$")
      continue()
    endif()
    set(_symbol "${CMAKE_MATCH_1}")
    if(APPLE_NAMES)
      string(REGEX REPLACE "^_(.*)$" "\\1" _symbol "${_symbol}")
    endif()
    if(_symbol AND NOT _symbol MATCHES "^(${ALLOWED})$")
      list(APPEND _calls "${_symbol}")
    endif()
  endforeach()
endforeach()
if(_calls)
  list(JOIN _calls ", " _calls)
  message(FATAL_ERROR "The object calls ${_calls}, which it may not: ${OBJECTS}")
endif()
