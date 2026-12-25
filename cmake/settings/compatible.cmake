# Compatible: the oldest computers and systems that the game starts on. The oldest processor is the first row of its
# architecture in cmake/settings/processors.cmake; the oldest system stands in the toolchain files, since CMake, the SDKs
# and the NDK ask for it before the first setting. The form of a row is explained in docs/development/BUILDING.md, "Settings".

scfa_setting(page-size link "starts on phones with memory pages of 16 KB, which Google Play demands" FOR everything
  WINDOWS "-- its pages have 4 KB"
  LINUX "-- the pages of x64 have 4 KB"
  MACOS "-- Apple's linker knows the 16 KB of its processors"
  ANDROID -Wl,-z,max-page-size=16384)
