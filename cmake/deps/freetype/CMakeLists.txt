# FreeType 2.15.0 (FTL, docs/LICENSE.TXT in the tree): reads font outlines for MSDF text
# (moho/render/font, issue #306). dependencies/freetype is the release archive, pinned by SHA256 in
# cmake/ScfaDependencies.cmake. A static library with only the TrueType and CFF drivers: fonts can
# come from mods, so everything else a font can ask a parser to do stays out (config/, issue #305).
# SCFA_FREETYPE_DIR, as a variable or in the environment, is for a tree that can't write to its
# dependencies folder.

if(DEFINED ENV{SCFA_FREETYPE_DIR})
  set(SCFA_FREETYPE_DIR "$ENV{SCFA_FREETYPE_DIR}" CACHE PATH "Where the FreeType release is unpacked")
else()
  set(SCFA_FREETYPE_DIR "${SCFA_DEPENDENCIES_DIR}/freetype" CACHE PATH "Where the FreeType release is unpacked")
endif()
if(NOT EXISTS "${SCFA_FREETYPE_DIR}/include/ft2build.h")
  message(FATAL_ERROR "Dependencies: FreeType not found in ${SCFA_FREETYPE_DIR}")
endif()
# A tree from SCFA_FREETYPE_DIR isn't patched by cmake/ScfaDependencies.cmake, and without this patch a
# mod's font that runs FreeType out of its capped memory crashes the game (dependencies/patches/freetype_2_15_0_scfa_oom.md).
file(READ "${SCFA_FREETYPE_DIR}/src/base/fthash.c" _scfa_fthash)
string(FIND "${_scfa_fthash}" "The free function walks `size` buckets" _scfa_fthash_patched)
if(_scfa_fthash_patched EQUAL -1)
  message(FATAL_ERROR "Dependencies: ${SCFA_FREETYPE_DIR} lacks dependencies/patches/freetype_2_15_0_scfa_oom.patch; "
                      "apply it there with git -c core.autocrlf=false apply")
endif()
unset(_scfa_fthash)

add_library(scfa_freetype STATIC
  "${SCFA_FREETYPE_DIR}/src/autofit/autofit.c"
  "${SCFA_FREETYPE_DIR}/src/base/ftbase.c"
  "${SCFA_FREETYPE_DIR}/src/base/ftbitmap.c"
  "${SCFA_FREETYPE_DIR}/src/base/ftdebug.c"
  "${SCFA_FREETYPE_DIR}/src/base/ftinit.c"
  # Synthetic bold and oblique (FT_GlyphSlot_Embolden / _Oblique): the map editor's panel text (imgui_freetype).
  "${SCFA_FREETYPE_DIR}/src/base/ftsynth.c"
  "${SCFA_FREETYPE_DIR}/src/base/ftsystem.c"
  "${SCFA_FREETYPE_DIR}/src/cff/cff.c"
  "${SCFA_FREETYPE_DIR}/src/psaux/psaux.c"
  "${SCFA_FREETYPE_DIR}/src/pshinter/pshinter.c"
  "${SCFA_FREETYPE_DIR}/src/psnames/psnames.c"
  "${SCFA_FREETYPE_DIR}/src/sfnt/sfnt.c"
  "${SCFA_FREETYPE_DIR}/src/smooth/smooth.c"
  "${SCFA_FREETYPE_DIR}/src/truetype/truetype.c")
target_include_directories(scfa_freetype SYSTEM PUBLIC
  "${CMAKE_CURRENT_SOURCE_DIR}/config"
  "${SCFA_FREETYPE_DIR}/include")
# Public: every file including FreeType's headers has to see the same options.
target_compile_definitions(scfa_freetype
  PUBLIC "FT_CONFIG_OPTIONS_H=<scfa_ftoption.h>" "FT_CONFIG_MODULES_H=<scfa_ftmodule.h>"
  PRIVATE FT2_BUILD_LIBRARY)
if(SCFA_PLATFORM_POSIX)
  target_compile_options(scfa_freetype PRIVATE -w)
else()
  target_compile_options(scfa_freetype PRIVATE /W0)
endif()
target_link_libraries(scfa_freetype PRIVATE scfa_codegen)
set_target_properties(scfa_freetype PROPERTIES FOLDER "dependencies")
