# Zstandard (BSD-3-Clause, LICENSE in the tree): packs the save a returning player is
# sent (moho/net/CRejoinFeed.cpp, issue #275). dependencies/zstd is the release archive,
# its row in cmake/settings/tools.cmake. Only the library's C files; no assembly, so one set
# of sources builds for every target. SCFA_ZSTD_DIR, as a variable or in
# the environment, is for a tree that can't write to its
# dependencies folder.

include("${CMAKE_CURRENT_LIST_DIR}/../../ScfaGlob.cmake")
include("${CMAKE_CURRENT_LIST_DIR}/../../ScfaLibraryFolder.cmake")
scfa_library_folder(SCFA_ZSTD_DIR _scfa_ours zstd SCFA_ZSTD_DIR)
if(NOT EXISTS "${SCFA_ZSTD_DIR}/lib/zstd.h")
  message(FATAL_ERROR "Dependencies: zstd not found in ${SCFA_ZSTD_DIR}")
endif()

scfa_glob_pattern(_scfa_pattern "${SCFA_ZSTD_DIR}")
file(GLOB _zstd_sources CONFIGURE_DEPENDS
  "${_scfa_pattern}/lib/common/*.c"
  "${_scfa_pattern}/lib/compress/*.c"
  "${_scfa_pattern}/lib/decompress/*.c")
add_library(scfa_zstd STATIC ${_zstd_sources})
target_include_directories(scfa_zstd SYSTEM PUBLIC "${SCFA_ZSTD_DIR}/lib")
# ZSTD_MULTITHREAD: a caller can have threads of zstd's own pack beside it (ZSTD_c_nbWorkers, as
# headless/KeyframeFile.cpp). Whoever doesn't ask gets what it got before, on its own thread.
target_compile_definitions(scfa_zstd PRIVATE ZSTD_DISABLE_ASM=1 ZSTD_LEGACY_SUPPORT=0 ZSTD_MULTITHREAD=1)
if(SCFA_PLATFORM_POSIX)
  target_compile_options(scfa_zstd PRIVATE -w)
else()
  target_compile_options(scfa_zstd PRIVATE /W0)
endif()
target_link_libraries(scfa_zstd PRIVATE scfa_codegen)
set_target_properties(scfa_zstd PROPERTIES FOLDER "dependencies")
