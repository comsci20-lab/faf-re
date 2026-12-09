# Unit tests for the startup helpers (moho/misc/StartupHelpers.h): path splitting, joining and collapsing, map
# scenario names and the command-line resolution triple. Linux builds the path tests on scfa_sim (cmake/ScfaPosix.cmake).
#
#   cmake --build --preset clang-x64-release --target scfa_startup_tests
#   ctest --test-dir build/clang-x64-release -L Startup --output-on-failure
add_executable(scfa_startup_tests EXCLUDE_FROM_ALL
  StartupPathTests.cpp
  EnvNamesTests.cpp
  StartupArgsTests.cpp
)
target_link_libraries(scfa_startup_tests PRIVATE scfa_engine gtest_main)
set_target_properties(scfa_startup_tests PROPERTIES FOLDER "Tests/Startup")
add_test(NAME startup COMMAND scfa_startup_tests)
set_tests_properties(startup PROPERTIES LABELS "Startup")
