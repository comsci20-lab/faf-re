# scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
# Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
# Engine addition: https://github.com/Draiget/scfa-re/issues/610

# Writes <list>: the files that the compiler may open beside the text of a source when it compiles for the cache
# (cmake/ScfaCompile.sh). They are <profile>, the names of another system in it, <names>, the list of what the memory
# tests pass over, which ccache compares with the option that names it, and the compiler's own ones, which tell a
# sanitizer what to leave alone and count as the compiler does. It looks for them by these names.
# The cache and its test get the list here: a test with a list of its own did not see that the cache's one was wrong.
function(scfa_write_compile_files list profile names)
  execute_process(COMMAND "${CMAKE_CXX_COMPILER}" -print-resource-dir OUTPUT_VARIABLE own_files
    OUTPUT_STRIP_TRAILING_WHITESPACE COMMAND_ERROR_IS_FATAL ANY)
  if(NOT profile)
    set(profile /no/profile)
  endif()
  set(ignored "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/settings/memory-ignored.txt")
  configure_file("${CMAKE_CURRENT_FUNCTION_LIST_DIR}/ScfaCompileFiles.json.in" "${list}" @ONLY)
endfunction()
