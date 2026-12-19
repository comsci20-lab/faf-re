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
#   SCFA_ANDROID_NDK                 NDK root. Default: the pinned release
#                                   (android-pins.cmake) under the SDK in
#                                   $ANDROID_HOME, $ANDROID_SDK_ROOT or Android
#                                   Studio's default location, else
#                                   $ANDROID_NDK_ROOT or $ANDROID_NDK_HOME (which
#                                   often name another release, e.g. on CI
#                                   runners).
#   SCFA_ANDROID_ALLOW_UNPINNED_NDK  ON: accept an NDK release other than the
#                                   pinned one.
#
# Code generation (what the simulation's results depend on) is in
# cmake/ScfaCodegen.cmake, shared with the other toolchains. Here: the NDK, the
# ABI, the API level and the C++ library (libc++, linked statically).

include("${CMAKE_CURRENT_LIST_DIR}/scfa-legacy-names.cmake")

if(NOT DEFINED SCFA_ANDROID_ABI)
  message(FATAL_ERROR "Include android-arm64.cmake or android-x64.cmake, not android-common.cmake.")
endif()

include("${CMAKE_CURRENT_LIST_DIR}/android-pins.cmake")

# try_compile projects re-read this file; pass the settings on.
list(APPEND CMAKE_TRY_COMPILE_PLATFORM_VARIABLES SCFA_ANDROID_ABI SCFA_ANDROID_NDK SCFA_ANDROID_ALLOW_UNPINNED_NDK)

# --- NDK ----------------------------------------------------------------------------------
if(NOT SCFA_ANDROID_NDK)
  set(_scfa_sdk_roots "")
  foreach(_scfa_var IN ITEMS ANDROID_HOME ANDROID_SDK_ROOT)
    if(DEFINED ENV{${_scfa_var}})
      list(APPEND _scfa_sdk_roots "$ENV{${_scfa_var}}")
    endif()
  endforeach()
  # Android Studio's default SDK location on Windows, macOS and Linux.
  if(DEFINED ENV{LOCALAPPDATA})
    list(APPEND _scfa_sdk_roots "$ENV{LOCALAPPDATA}/Android/Sdk")
  endif()
  if(DEFINED ENV{HOME})
    list(APPEND _scfa_sdk_roots "$ENV{HOME}/Library/Android/sdk" "$ENV{HOME}/Android/Sdk")
  endif()
  foreach(_scfa_sdk IN LISTS _scfa_sdk_roots)
    if(EXISTS "${_scfa_sdk}/ndk/${SCFA_ANDROID_PINNED_NDK_REVISION}/build/cmake/android.toolchain.cmake")
      set(SCFA_ANDROID_NDK "${_scfa_sdk}/ndk/${SCFA_ANDROID_PINNED_NDK_REVISION}")
      break()
    endif()
  endforeach()
endif()
if(NOT SCFA_ANDROID_NDK)
  foreach(_scfa_var IN ITEMS ANDROID_NDK_ROOT ANDROID_NDK_HOME)
    if(DEFINED ENV{${_scfa_var}} AND EXISTS "$ENV{${_scfa_var}}/build/cmake/android.toolchain.cmake")
      set(SCFA_ANDROID_NDK "$ENV{${_scfa_var}}")
      break()
    endif()
  endforeach()
endif()
file(TO_CMAKE_PATH "${SCFA_ANDROID_NDK}" SCFA_ANDROID_NDK)
set(SCFA_ANDROID_NDK "${SCFA_ANDROID_NDK}" CACHE PATH "Android NDK root")
option(SCFA_ANDROID_ALLOW_UNPINNED_NDK "Accept an NDK release other than the pinned one" OFF)

if(NOT EXISTS "${SCFA_ANDROID_NDK}/build/cmake/android.toolchain.cmake")
  message(FATAL_ERROR "Android NDK ${SCFA_ANDROID_PINNED_NDK_REVISION} not found: set SCFA_ANDROID_NDK, "
                      "ANDROID_NDK_ROOT or ANDROID_HOME (`sdkmanager \"ndk;${SCFA_ANDROID_PINNED_NDK_REVISION}\"` installs it).")
endif()

# --- Pin ----------------------------------------------------------------------------------
file(STRINGS "${SCFA_ANDROID_NDK}/source.properties" _scfa_ndk_revision REGEX "^Pkg\\.Revision")
string(REGEX REPLACE "^Pkg\\.Revision *= *" "" _scfa_ndk_revision "${_scfa_ndk_revision}")
if(NOT _scfa_ndk_revision STREQUAL SCFA_ANDROID_PINNED_NDK_REVISION)
  if(SCFA_ANDROID_ALLOW_UNPINNED_NDK)
    message(WARNING "Unpinned Android NDK ${_scfa_ndk_revision} (pinned ${SCFA_ANDROID_PINNED_NDK_REVISION}).")
  else()
    message(FATAL_ERROR "Android NDK ${_scfa_ndk_revision} differs from cmake/toolchains/android-pins.cmake "
                        "(${SCFA_ANDROID_PINNED_NDK_REVISION}): install the pinned release or set "
                        "SCFA_ANDROID_ALLOW_UNPINNED_NDK=ON.")
  endif()
endif()

# --- The NDK's toolchain ------------------------------------------------------------------
set(ANDROID_ABI "${SCFA_ANDROID_ABI}")
set(ANDROID_PLATFORM "android-${SCFA_ANDROID_API_LEVEL}")
set(ANDROID_STL c++_static)
include("${SCFA_ANDROID_NDK}/build/cmake/android.toolchain.cmake")
