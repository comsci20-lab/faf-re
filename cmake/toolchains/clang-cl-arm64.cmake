# clang-cl / lld-link, Windows on ARM64 (main_arm64.exe).
# See clang-cl-common.cmake for the toolset and SDK discovery.

set(CMAKE_SYSTEM_NAME Windows)
set(CMAKE_SYSTEM_PROCESSOR ARM64)
set(SCFA_TARGET_ARCH arm64)

set(CMAKE_C_COMPILER_TARGET aarch64-pc-windows-msvc)
set(CMAKE_CXX_COMPILER_TARGET aarch64-pc-windows-msvc)

include("${CMAKE_CURRENT_LIST_DIR}/clang-cl-common.cmake")
