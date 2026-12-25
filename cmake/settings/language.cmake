# Language: how the compiler reads the engine's source. The standard itself (C++23, C17) is CMAKE_CXX_STANDARD. The form
# of a row is explained in docs/development/BUILDING.md, "Settings".

# Exceptions, with extern "C" functions allowed to throw (/EHs, not /EHsc): the Lua fork raises script errors as C++
# exceptions out of functions declared extern "C". /EHsc lets the optimizer drop the handlers around them, and the
# try/catch of luaB_pcall then vanishes.
scfa_setting(exceptions compile "a function in C may throw" FOR own
  WINDOWS /EHs
  LINUX "-- clang's default"
  MACOS "-- clang's default"
  ANDROID "-- clang's default")

scfa_setting(standard-only compile "Microsoft's own readings of C++ are off" FOR own
  WINDOWS /permissive-
  LINUX "-- it has none of them"
  MACOS "-- it has none of them"
  ANDROID "-- it has none of them")

# windows.h defines macros named min and max, and std::max( does not compile then. No check on another system sees that,
# so it holds for each program of this project, the tools and tests too.
scfa_setting(no-min-max-macros compile "windows.h leaves the names min and max alone" FOR ours
  WINDOWS /DNOMINMAX
  LINUX "-- it has no windows.h"
  MACOS "-- it has no windows.h"
  ANDROID "-- it has no windows.h")

# getenv, sscanf and fopen are standard C. Microsoft's headers call them deprecated for functions that only Windows has.
scfa_setting(standard-c-functions compile "standard C functions give no warning on Windows" FOR ours
  WINDOWS /D_CRT_SECURE_NO_WARNINGS
  LINUX "-- its headers do not warn of them"
  MACOS "-- its headers do not warn of them"
  ANDROID "-- its headers do not warn of them")

scfa_setting(platform-header compile "SCFA_PLATFORM_LINUX and the other names, in every file" FOR own
  WINDOWS /FIplatform/PlatformDefines.h
  LINUX "-include platform/PlatformDefines.h"
  MACOS "-include platform/PlatformDefines.h"
  ANDROID "-include platform/PlatformDefines.h")

scfa_setting(windows-names compile "the Windows names that the shared code uses" FOR own
  WINDOWS "-- it has them"
  LINUX "-include platform/PosixCompat.h"
  MACOS "-include platform/PosixCompat.h"
  ANDROID "-include platform/PosixCompat.h")

scfa_setting(microsoft-extensions compile "the extensions of Microsoft's compiler that the shared code uses" FOR own
  WINDOWS "-- clang-cl has them on"
  LINUX -fms-extensions
  MACOS "-- src/platform/PlatformDefines.h defines the spellings instead"
  ANDROID -fms-extensions)

scfa_setting(threads compile "threads" FOR own
  WINDOWS "-- nothing to ask for"
  LINUX -pthread
  MACOS -pthread
  ANDROID -pthread)

scfa_setting(effects11 compile "Microsoft's Effects 11 is compiled as its own project does" FOR effects11
  WINDOWS /std:c++17 /permissive /Zc:twoPhase- /W0
  LINUX "-- Direct3D is on Windows only"
  MACOS "-- Direct3D is on Windows only"
  ANDROID "-- Direct3D is on Windows only")
