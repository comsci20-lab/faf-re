# test memory [<part>...] [ctest options]: finds memory errors in what the tests run
#
# Group:     Look for faults
# For:       A change to code that allocates, indexes or keeps pointers. A read
#            past the end or after the delete often gives the right value here
#            and another one on the next machine. `test` runs this by itself
#            after a change to code.
# Runs:      The build of every test with the compiler's AddressSanitizer, in a
#            folder of its own, then all of them. A test with such an error
#            fails, and its output names the line, and where the memory came
#            from: https://clang.llvm.org/docs/AddressSanitizer.html
#            Small blocks of Lua and of the game's entities come from pages of
#            their own, inside which it sees nothing.
# Arguments: ctest's options: -R <regex> runs the tests whose name matches,
#            --rerun-failed those that failed last time.
# Example:   scfa test memory -R lua
# Time:      The first build takes as long as that of `test`; the tests take
#            about twice as long as without the sanitizer.
# Results:   In build/<os>-<arch>-memory/Testing/Temporary: LastTest.log with
#            every report, LastTestsFailed.log with the names of the tests.
# Exit:      0 when no test failed and no error was found, else not 0.

# A part of `test`.
list(APPEND SCFA_TEST_PARTS memory)
set(SCFA_TEST_FINDER_memory scfa_changed_code)

function(scfa_test_memory)
  scfa_build_tests("test memory" memory failure ${ARGV})
  scfa_build_folder(memory folder)
  if(EXISTS "${SCFA_ROOT}/${folder}/CMakeCache.txt")
    scfa_cached("${folder}" SCFA_ASAN_NOT_SEEN not_seen) # by cmake/ScfaAddressSanitizer.cmake
    if(not_seen)
      scfa_print("Not seen on this computer: ${not_seen}")
    endif()
  endif()
  scfa_run_tests(memory "test memory" "${failure}" ${ARGV})
endfunction()
