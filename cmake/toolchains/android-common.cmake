# Added in our engine implementation (Android port): the shared part of the Android
# toolchains (android-arm64.cmake, android-x64.cmake): the NDK's clang, bionic and
# libc++, for the simulation (scfa_sim, headless, the sim-math tests) on Android devices
# and the emulator. Used by the android-*-release presets.
#
#   cmake --preset android-arm64-release && cmake --build --preset android-arm64-release
#
# Android is Linux with another C library, so the top-level CMakeLists.txt
# builds the Linux project (cmake/ScfaPosix.cmake) for it; SCFA_PLATFORM_ANDROID
# (cmake/ScfaPlatform.cmake, from the NDK's CMAKE_SYSTEM_NAME) selects what
# differs there (bionic, the ABI, tests that cannot run on the build host).
#
#   SCFA_ANDROID_NDK   NDK root. Default: ndk.cmake says which
#
# Code generation (what the simulation's results depend on) is in
# cmake/settings/exact.cmake, shared with the other toolchains. Here: the NDK, the
# ABI, the API level and the C++ library (libc++, linked statically).

include("${CMAKE_CURRENT_LIST_DIR}/scfa-legacy-names.cmake")

if(NOT DEFINED SCFA_ANDROID_ABI)
  message(FATAL_ERROR "Include android-arm64.cmake or android-x64.cmake, not android-common.cmake.")
endif()

include("${CMAKE_CURRENT_LIST_DIR}/ndk.cmake")

# try_compile projects re-read this file; pass the settings on.
list(APPEND CMAKE_TRY_COMPILE_PLATFORM_VARIABLES SCFA_ANDROID_ABI SCFA_ANDROID_NDK)

# --- NDK ----------------------------------------------------------------------------------
if(NOT SCFA_ANDROID_NDK)
  scfa_find_android_ndk(SCFA_ANDROID_NDK)
endif()
file(TO_CMAKE_PATH "${SCFA_ANDROID_NDK}" SCFA_ANDROID_NDK)
set(SCFA_ANDROID_NDK "${SCFA_ANDROID_NDK}" CACHE PATH "Android NDK root")

if(NOT EXISTS "${SCFA_ANDROID_NDK}/build/cmake/android.toolchain.cmake")
  message(FATAL_ERROR "No Android NDK found: set SCFA_ANDROID_NDK, ANDROID_NDK_ROOT or ANDROID_HOME. To install it:\n"
                      "  ${SCFA_ANDROID_INSTALLS}")
endif()
scfa_android_ndk_revision(_scfa_ndk_revision "${SCFA_ANDROID_NDK}")
scfa_at_least(ANDROID ndk "${_scfa_ndk_revision}" "the Android NDK" "${SCFA_ANDROID_INSTALLS}")

# --- The NDK's toolchain ------------------------------------------------------------------
set(ANDROID_ABI "${SCFA_ANDROID_ABI}")
set(ANDROID_PLATFORM "android-${SCFA_ANDROID_API_LEVEL}")
set(ANDROID_STL c++_static)
include("${SCFA_ANDROID_NDK}/build/cmake/android.toolchain.cmake")
