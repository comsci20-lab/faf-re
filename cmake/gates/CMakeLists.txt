# scfa_gates (Gates.cpp) on its own, for the machine that builds: a cross build cannot run the program that it builds
# for its target. cmake/ScfaGates.cmake builds this project then.
cmake_minimum_required(VERSION 3.25)
project(ScfaGates LANGUAGES CXX)

find_package(Threads REQUIRED)
add_executable(scfa_gates Gates.cpp MathCalls.cpp X87Includes.cpp ../../src/scfa/core/algorithms/SHA256.cpp)
target_compile_features(scfa_gates PRIVATE cxx_std_23)
target_include_directories(scfa_gates PRIVATE ../../src)
target_link_libraries(scfa_gates PRIVATE Threads::Threads)
