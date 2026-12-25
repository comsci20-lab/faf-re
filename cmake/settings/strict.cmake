# Strict: what stops a build, and which warnings do not. The form of a row is explained in docs/development/BUILDING.md, "Settings".

scfa_setting(warnings compile "the compiler looks for mistakes" FOR ours
  WINDOWS /W3 -Wextra # /Wall is every warning for clang-cl
  LINUX -Wall -Wextra
  MACOS -Wall -Wextra
  ANDROID -Wall -Wextra)

scfa_setting(warnings-off compile "what the engine cannot follow yet" FOR ours
  # The layout static_asserts use offsetof on types that aren't standard layout. boost 1.34 and the window library
  # give the two of -microsoft and -deprecated on every include. The members that every step reads are declared first,
  # while many constructors follow the older order; they are initialized in the order of declaration either way.
  WINDOWS -Wno-invalid-offsetof -Wno-microsoft-unqualified-friend -Wno-deprecated-enum-enum-conversion -Wno-reorder-ctor
  LINUX -Wno-invalid-offsetof -Wno-microsoft-unqualified-friend -Wno-deprecated-enum-enum-conversion -Wno-reorder-ctor
  MACOS -Wno-invalid-offsetof -Wno-microsoft-unqualified-friend -Wno-deprecated-enum-enum-conversion -Wno-reorder-ctor
  ANDROID -Wno-invalid-offsetof -Wno-microsoft-unqualified-friend -Wno-deprecated-enum-enum-conversion
    -Wno-reorder-ctor)

scfa_setting(unknown-warnings compile "an option above that an older clang does not know is no fault" FOR ours
  WINDOWS "-- its compiler knows them all"
  LINUX -Wno-unknown-warning-option
  MACOS -Wno-unknown-warning-option
  ANDROID -Wno-unknown-warning-option)

scfa_setting(contraction-again compile "that -ffp-contract follows the floating-point model is meant" FOR engine
  WINDOWS -Wno-overriding-option
  LINUX -Wno-overriding-option
  MACOS -Wno-overriding-option
  ANDROID -Wno-overriding-option)

scfa_setting(warnings-stop compile "a warning stops the build" FOR ours WHEN WARNINGS
  WINDOWS -Werror
  LINUX -Werror
  MACOS -Werror
  ANDROID -Werror)
scfa_setting(warnings-stop-link link "a warning of the linker stops the build" FOR programs WHEN WARNINGS
  WINDOWS /WX
  LINUX -Wl,--fatal-warnings
  MACOS -Wl,-fatal_warnings
  ANDROID -Wl,--fatal-warnings)

scfa_setting(platform-names compile "a name of a platform that src/platform/PlatformDefines.h does not have is an error"
  FOR ours
  WINDOWS /clang:-Wundef-prefix=SCFA_PLATFORM_ /clang:-Werror=undef-prefix
  LINUX -Wundef-prefix=SCFA_PLATFORM_ -Werror=undef-prefix
  MACOS -Wundef-prefix=SCFA_PLATFORM_ -Werror=undef-prefix
  ANDROID -Wundef-prefix=SCFA_PLATFORM_ -Werror=undef-prefix)

scfa_setting(same-library-twice link "a library that is named twice is one" FOR programs
  WINDOWS "-- lld-link does not mind"
  LINUX "-- lld does not mind"
  MACOS -Wl,-no_warn_duplicate_libraries
  ANDROID "-- lld does not mind")

scfa_setting(all-errors link "the linker names every missing symbol, not the first twenty" FOR everything
  WINDOWS /errorlimit:0
  LINUX -Wl,--error-limit=0
  MACOS "-- Apple's linker names them all"
  ANDROID -Wl,--error-limit=0)

# The table macros cast each handler to the one type of member function that the tables hold, as those of the window
# library 2.4 did. Everything else keeps the warning.
set(SCFA_EVENT_TABLE_SOURCES # below src
  moho/app/WD3DViewport.cpp
  moho/app/WRenViewport.cpp
  moho/app/WSupComFrame.cpp
  moho/ui/CMauiLuaDragger.cpp
  moho/ui/UiMisc.cpp)
scfa_setting(event-tables compile "the casts in the tables of window events are meant" FOR event-tables
  WINDOWS -Wno-cast-function-type-mismatch
  LINUX -Wno-cast-function-type-mismatch
  MACOS -Wno-cast-function-type-mismatch
  ANDROID -Wno-cast-function-type-mismatch)

# FFmpeg is compiled as released. This is what its own sources do: raw demuxers that nobody uses, INT64_MAX as a double,
# its own deprecated fields, a late declaration, and an enum that is named before it is declared.
scfa_setting(ffmpeg compile "what FFmpeg's own sources do is not ours to change" FOR ffmpeg
  WINDOWS -Wno-unused-function -Wno-implicit-const-int-float-conversion -Wno-deprecated-declarations
    -Wno-declaration-after-statement -Wno-microsoft-enum-forward-reference
  LINUX -w
  MACOS -w
  ANDROID -w)

# On Linux, macOS and Android FFmpeg's own configure builds it (cmake/ScfaPosixClient.cmake). It takes -O3 by itself, and
# FFmpeg picks its code for newer processors as the game runs. So the rows FOR everything are not for it, and only the
# system and its SDK are named there.
