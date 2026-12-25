# A recipe with words that a list, a string or code of CMake would change. ProgramTests.cpp lets
# cmake/ScfaBuildOnceRun.cmake run its program, which prints them.
scfa_recipe(ASK "${CMAKE_COMMAND}" -E echo "a;b" "" "x]======]y" [[$q "w" \z]] "<JOBS>")
