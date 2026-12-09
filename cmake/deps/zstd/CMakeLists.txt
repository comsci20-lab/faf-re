# Zstandard 1.5.7 (BSD-3-Clause, LICENSE in the tree): packs the save a returning player is
# sent (moho/net/CRejoinFeed.cpp, issue #275). dependencies/zstd is the release archive, pinned
# by SHA256 in cmake/ScfaDependencies.cmake. Only the library's C files; no assembly, so one set
# of sources builds for every target. SCFA_ZSTD_DIR is for a tree that can't write to its
# dependencies folder.

set(SCFA_ZSTD_DIR "${SCFA_DEPENDENCIES_DIR}/zstd" CACHE PATH "Where the zstd release is unpacked")
if(NOT EXISTS "${SCFA_ZSTD_DIR}/lib/zstd.h")
  message(FATAL_ERROR "Dependencies: zstd not found in ${SCFA_ZSTD_DIR}")
endif()

file(GLOB _zstd_sources CONFIGURE_DEPENDS
  "${SCFA_ZSTD_DIR}/lib/common/*.c"
  "${SCFA_ZSTD_DIR}/lib/compress/*.c"
  "${SCFA_ZSTD_DIR}/lib/decompress/*.c")
add_library(scfa_zstd STATIC ${_zstd_sources})
target_include_directories(scfa_zstd SYSTEM PUBLIC "${SCFA_ZSTD_DIR}/lib")
target_compile_definitions(scfa_zstd PRIVATE ZSTD_DISABLE_ASM=1 ZSTD_LEGACY_SUPPORT=0)
if(SCFA_PLATFORM_POSIX)
  target_compile_options(scfa_zstd PRIVATE -w)
else()
  target_compile_options(scfa_zstd PRIVATE /W0)
endif()
target_link_libraries(scfa_zstd PRIVATE scfa_codegen)
set_target_properties(scfa_zstd PROPERTIES FOLDER "dependencies")
