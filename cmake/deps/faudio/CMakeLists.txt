# scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
# Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
# FAudio for the Windows build on ARM64: static, over the SDL3 of cmake/deps/sdl3. The other systems take it in
# cmake/ScfaPosixClient.cmake.

set(BUILD_SHARED_LIBS OFF CACHE BOOL "" FORCE)
set(SDL3_INCLUDE_DIRS "${SCFA_DEPENDENCIES_DIR}/SDL3/include")
set(SDL3_LIBRARIES SDL3-static)
add_subdirectory("${SCFA_DEPENDENCIES_DIR}/FAudio" "${CMAKE_BINARY_DIR}/deps/FAudio" EXCLUDE_FROM_ALL SYSTEM)
target_compile_options(FAudio-static PRIVATE -w) # a pinned library: its warnings are not ours to mend
