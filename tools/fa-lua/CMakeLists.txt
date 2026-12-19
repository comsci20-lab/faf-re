# scfa_pack_zip (pack_zip.cpp) on its own, for the build machine: a cross build can't run the packer
# it builds for the target, so cmake/ScfaLuaArchive.cmake builds this project with the build machine's
# compiler and packs scfa-lua.nx2 with it.
cmake_minimum_required(VERSION 3.25)
project(ScfaFaLuaTools LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 23) # as the engine's build compiles it
set(CMAKE_CXX_STANDARD_REQUIRED ON)

add_executable(scfa_pack_zip pack_zip.cpp)
