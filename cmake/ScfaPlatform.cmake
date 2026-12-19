# Added in our engine implementation: the platform and processor a build targets, as CMake variables
# named like the C macros of src/platform/PlatformDefines.h, each ON or OFF. CMake files test these,
# never WIN32, UNIX, APPLE, CMAKE_SYSTEM_NAME or CMAKE_SYSTEM_PROCESSOR, which this file alone reads.
#
#   SCFA_PLATFORM_WINDOWS  SCFA_PLATFORM_LINUX  SCFA_PLATFORM_MACOS  SCFA_PLATFORM_POSIX
#   SCFA_PLATFORM_ANDROID  (Android, which is Linux to the others, as to the C macros)
#   SCFA_ARCH_X86  SCFA_ARCH_X64  SCFA_ARCH_ARM64  SCFA_ARCH_64BIT  SCFA_ARCH_X87
#   SCFA_PLATFORM_MACOS_ARM64
#   SCFA_TARGET_ARCH         x86, x64 or arm64: the name in file and folder names (headless_x64, ...)
#
# Included right after project(), which reads the toolchain file that sets the target.

set(SCFA_PLATFORM_WINDOWS OFF)
set(SCFA_PLATFORM_LINUX OFF)
set(SCFA_PLATFORM_MACOS OFF)
set(SCFA_PLATFORM_ANDROID OFF)
if(CMAKE_SYSTEM_NAME STREQUAL "Windows")
  set(SCFA_PLATFORM_WINDOWS ON)
elseif(CMAKE_SYSTEM_NAME STREQUAL "Linux")
  set(SCFA_PLATFORM_LINUX ON)
elseif(CMAKE_SYSTEM_NAME STREQUAL "Android")
  set(SCFA_PLATFORM_LINUX ON)
  set(SCFA_PLATFORM_ANDROID ON)
elseif(CMAKE_SYSTEM_NAME STREQUAL "Darwin")
  set(SCFA_PLATFORM_MACOS ON)
else()
  message(FATAL_ERROR "cmake/ScfaPlatform.cmake: unsupported system ${CMAKE_SYSTEM_NAME}")
endif()
if(SCFA_PLATFORM_LINUX OR SCFA_PLATFORM_MACOS)
  set(SCFA_PLATFORM_POSIX ON)
else()
  set(SCFA_PLATFORM_POSIX OFF)
endif()

# The processor: what the compiler targets, not the build machine. CMAKE_SYSTEM_PROCESSOR is the
# host's unless a toolchain sets it, and macOS names the target in CMAKE_OSX_ARCHITECTURES.
set(SCFA_ARCH_X86 OFF)
set(SCFA_ARCH_X64 OFF)
set(SCFA_ARCH_ARM64 OFF)
if(SCFA_PLATFORM_MACOS AND CMAKE_OSX_ARCHITECTURES)
  set(_scfa_processor "${CMAKE_OSX_ARCHITECTURES}")
else()
  set(_scfa_processor "${CMAKE_SYSTEM_PROCESSOR}")
endif()
string(TOLOWER "${_scfa_processor}" _scfa_processor)
if(_scfa_processor MATCHES "^(arm64|aarch64)$")
  set(SCFA_ARCH_ARM64 ON)
  set(SCFA_TARGET_ARCH arm64)
elseif(CMAKE_SIZEOF_VOID_P EQUAL 4)
  set(SCFA_ARCH_X86 ON)
  set(SCFA_TARGET_ARCH x86)
elseif(_scfa_processor MATCHES "^(x86_64|amd64)$")
  set(SCFA_ARCH_X64 ON)
  set(SCFA_TARGET_ARCH x64)
else()
  message(FATAL_ERROR "cmake/ScfaPlatform.cmake: unsupported processor '${_scfa_processor}' "
                      "(one architecture per build; CMAKE_OSX_ARCHITECTURES names exactly one on macOS)")
endif()
unset(_scfa_processor)

if(SCFA_ARCH_X64 OR SCFA_ARCH_ARM64)
  set(SCFA_ARCH_64BIT ON)
else()
  set(SCFA_ARCH_64BIT OFF)
endif()
if(SCFA_ARCH_X86 OR SCFA_ARCH_X64)
  set(SCFA_ARCH_X87 ON)
else()
  set(SCFA_ARCH_X87 OFF)
endif()
if(SCFA_PLATFORM_MACOS AND SCFA_ARCH_ARM64)
  set(SCFA_PLATFORM_MACOS_ARM64 ON)
else()
  set(SCFA_PLATFORM_MACOS_ARM64 OFF)
endif()

# The names before 2026-12-08 (FAFRE_<name>), for CMake code written before: each holds its SCFA_ value.
foreach(_scfa_name IN ITEMS PLATFORM_WINDOWS PLATFORM_LINUX PLATFORM_MACOS PLATFORM_ANDROID PLATFORM_POSIX PLATFORM_MACOS_ARM64 ARCH_X86 ARCH_X64 ARCH_ARM64 ARCH_64BIT ARCH_X87)
  set(FAFRE_${_scfa_name} ${SCFA_${_scfa_name}})
endforeach()
