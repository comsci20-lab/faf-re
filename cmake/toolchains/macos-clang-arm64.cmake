# Added in our engine implementation (macOS milestone, #271): macOS on Apple silicon (arm64) with
# Apple clang and libc++, native code with the GNU driver - no clang-cl, no MSVC ABI. Used by the
# macos-clang-arm64-* presets.
#
#   cmake --preset macos-clang-arm64-release && cmake --build --preset macos-clang-arm64-release
#
# The top-level CMakeLists.txt sees this file's name and builds the POSIX project
# (cmake/ScfaPosix.cmake) instead of the Windows one.
#
# Code generation (what the simulation's results depend on) is in cmake/settings/exact.cmake, shared
# with the other toolchains. Here: the target, the tools and the compiler.

include("${CMAKE_CURRENT_LIST_DIR}/scfa-legacy-names.cmake")
include("${CMAKE_CURRENT_LIST_DIR}/../ScfaTools.cmake")

set(CMAKE_SYSTEM_NAME Darwin)
set(CMAKE_SYSTEM_PROCESSOR arm64)
set(CMAKE_OSX_ARCHITECTURES arm64 CACHE STRING "One architecture per build (cmake/ScfaPlatform.cmake)")
# macOS 14: the oldest release whose libc++ has every C++23 library feature the engine uses
# (std::to_chars for floating point, std::format) without availability errors.
set(CMAKE_OSX_DEPLOYMENT_TARGET 14.0 CACHE STRING "Oldest macOS the build runs on")

# Apple clang from the active Xcode or Command Line Tools (xcrun), the compiler Apple's SDK and
# libc++ headers are made for.

# A Mac can have several: one that is new enough is taken, also when an older one is active.
include("${CMAKE_CURRENT_LIST_DIR}/../ScfaXcode.cmake")
scfa_tool_of(_scfa_oldest MACOS clang FLOOR)
scfa_use_xcode("${_scfa_oldest}")

# SDKROOT is left out of these queries: one left in the environment by another tool can name another Xcode's SDK.
set(_scfa_xcrun "${CMAKE_COMMAND}" -E env --unset=SDKROOT xcrun)
execute_process(COMMAND ${_scfa_xcrun} --find clang OUTPUT_VARIABLE _scfa_clang OUTPUT_STRIP_TRAILING_WHITESPACE)
execute_process(COMMAND ${_scfa_xcrun} --find clang++ OUTPUT_VARIABLE _scfa_clangxx OUTPUT_STRIP_TRAILING_WHITESPACE)
if(NOT _scfa_clangxx)
  message(FATAL_ERROR "xcrun found no clang++: install Xcode or the Command Line Tools (xcode-select --install)")
endif()
set(CMAKE_C_COMPILER "${_scfa_clang}")
set(CMAKE_CXX_COMPILER "${_scfa_clangxx}")

# The SDK of the same Xcode or Command Line Tools as the compiler and its linker. A newer SDK beside an older linker
# fails the link ("tapi error: malformed file ... unknown architecture arm64e"), as after a macOS update brings newer
# Command Line Tools. The name without a version (MacOSX.sdk) stays valid when that Xcode updates. -D
# CMAKE_OSX_SYSROOT=<path> names another.
# FORCE: a build folder from before this line has the name in its cache, and nothing behind it.
if(NOT CMAKE_OSX_SYSROOT)
  execute_process(COMMAND ${_scfa_xcrun} --show-sdk-path OUTPUT_VARIABLE _scfa_sdk OUTPUT_STRIP_TRAILING_WHITESPACE)
  if(NOT IS_DIRECTORY "${_scfa_sdk}")
    message(FATAL_ERROR "xcrun names no macOS SDK beside ${_scfa_clangxx}: reinstall that Xcode or the Command Line "
                        "Tools, or name one with -DCMAKE_OSX_SYSROOT=<path>")
  endif()
  set(CMAKE_OSX_SYSROOT "${_scfa_sdk}" CACHE PATH "The macOS SDK, from the compiler's Xcode or Command Line Tools" FORCE)
endif()

execute_process(COMMAND "${_scfa_clangxx}" --version OUTPUT_VARIABLE _scfa_clang_banner OUTPUT_STRIP_TRAILING_WHITESPACE)
string(REGEX MATCH "Apple clang version .*" _scfa_clang_banner "${_scfa_clang_banner}") # LLVM's own has other numbers
scfa_clang_version(_scfa_clang_version "${_scfa_clang_banner}")
scfa_at_least(MACOS clang "${_scfa_clang_version}" "Apple clang"
  "the newest Xcode, from the App Store or beside yours from https://xcodereleases.com")

foreach(_kind EXE SHARED MODULE)
  set(CMAKE_${_kind}_LINKER_FLAGS_INIT "-pthread")
endforeach()
