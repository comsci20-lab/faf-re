# The planner of `scfa check --plan` (tools/plan) on a build in memory that is shaped like the engine's. It reads and
# writes nothing. Added from tests/CMakeLists.txt (Windows) and cmake/ScfaPosix.cmake (Linux and macOS).

add_subdirectory("${PROJECT_SOURCE_DIR}/tools/plan" "${CMAKE_BINARY_DIR}/plan-tool")

add_executable(scfa_plan_tests EXCLUDE_FROM_ALL "${CMAKE_CURRENT_LIST_DIR}/PlanTests.cpp" ${SCFA_PLAN_SOURCES})
target_link_libraries(scfa_plan_tests PRIVATE gtest_main)
target_include_directories(scfa_plan_tests PRIVATE "${PROJECT_SOURCE_DIR}/src" "${PROJECT_SOURCE_DIR}/tools")
target_compile_features(scfa_plan_tests PRIVATE cxx_std_23)
if(SCFA_PLATFORM_WINDOWS)
  target_compile_options(scfa_plan_tests PRIVATE /EHsc)
  target_compile_definitions(scfa_plan_tests PRIVATE _CRT_SECURE_NO_WARNINGS)
endif()
scfa_ours(scfa_plan_tests)
set_target_properties(scfa_plan_tests PROPERTIES FOLDER "Tests/Toolchain")
add_test(NAME plan COMMAND scfa_plan_tests)
set_tests_properties(plan PROPERTIES LABELS "Launch")
