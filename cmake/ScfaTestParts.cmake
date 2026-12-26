# One test program as several tests that ctest runs side by side.
#
#   scfa_add_test_in_parts(<name> <count> <command>...)
#
# Adds <name>_1 to <name>_<count>. GoogleTest gives each case to exactly one of them, by the two variables below;
# scfa_math_dump divides its targets the same way (tools/difffuzz/src/dump_main.cpp). The parts run at the same time, so
# each has a folder of its own for temporary files: cases that use the same name there would meet in different parts.
# COST starts them before the short tests, else everything waits for them at the end.

include_guard(GLOBAL)

function(scfa_add_test_in_parts name count)
  foreach(part RANGE 1 ${count})
    math(EXPR index "${part} - 1")
    set(temporary "${CMAKE_BINARY_DIR}/test-parts/${name}_${part}")
    file(MAKE_DIRECTORY "${temporary}")
    add_test(NAME ${name}_${part} COMMAND ${ARGN})
    set_tests_properties(${name}_${part} PROPERTIES COST 100 ENVIRONMENT
      "GTEST_TOTAL_SHARDS=${count};GTEST_SHARD_INDEX=${index};TMPDIR=${temporary};TMP=${temporary};TEMP=${temporary}")
  endforeach()
endfunction()
