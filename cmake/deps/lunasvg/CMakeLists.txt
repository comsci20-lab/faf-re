# lunasvg 3.5.0 and the plutovg 1.3.1 in its tree (both MIT, LICENSE in each): draws SVG for the interface's
# vector panels (moho/ui/UiArt.cpp). dependencies/lunasvg is the tag's source archive, pinned by SHA256 in
# cmake/ScfaDependencies.cmake. One static library of both, without their examples or install rules.
# SCFA_LUNASVG_DIR, as a variable or in the environment, is for a tree that can't write to its dependencies folder.

if(DEFINED ENV{SCFA_LUNASVG_DIR})
  set(SCFA_LUNASVG_DIR "$ENV{SCFA_LUNASVG_DIR}" CACHE PATH "Where the lunasvg release is unpacked")
else()
  set(SCFA_LUNASVG_DIR "${SCFA_DEPENDENCIES_DIR}/lunasvg" CACHE PATH "Where the lunasvg release is unpacked")
endif()
if(NOT EXISTS "${SCFA_LUNASVG_DIR}/include/lunasvg.h" OR NOT EXISTS "${SCFA_LUNASVG_DIR}/plutovg/include/plutovg.h")
  message(FATAL_ERROR "Dependencies: lunasvg (with plutovg) not found in ${SCFA_LUNASVG_DIR}")
endif()

set(_pvg "${SCFA_LUNASVG_DIR}/plutovg/source")
set(_svg "${SCFA_LUNASVG_DIR}/source")
add_library(scfa_lunasvg STATIC
  "${_pvg}/plutovg-blend.c"
  "${_pvg}/plutovg-canvas.c"
  "${_pvg}/plutovg-font.c"
  "${_pvg}/plutovg-matrix.c"
  "${_pvg}/plutovg-paint.c"
  "${_pvg}/plutovg-path.c"
  "${_pvg}/plutovg-rasterize.c"
  "${_pvg}/plutovg-surface.c"
  "${_pvg}/plutovg-ft-math.c"
  "${_pvg}/plutovg-ft-raster.c"
  "${_pvg}/plutovg-ft-stroker.c"
  "${_svg}/lunasvg.cpp"
  "${_svg}/graphics.cpp"
  "${_svg}/svgelement.cpp"
  "${_svg}/svggeometryelement.cpp"
  "${_svg}/svglayoutstate.cpp"
  "${_svg}/svgpaintelement.cpp"
  "${_svg}/svgparser.cpp"
  "${_svg}/svgproperty.cpp"
  "${_svg}/svgrenderstate.cpp"
  "${_svg}/svgtextelement.cpp")
target_include_directories(scfa_lunasvg SYSTEM PUBLIC "${SCFA_LUNASVG_DIR}/include")
target_include_directories(scfa_lunasvg PRIVATE
  "${SCFA_LUNASVG_DIR}/plutovg/include" "${_pvg}" "${_svg}")
target_compile_definitions(scfa_lunasvg
  PUBLIC LUNASVG_BUILD_STATIC
  PRIVATE LUNASVG_BUILD PLUTOVG_BUILD PLUTOVG_BUILD_STATIC)
if(SCFA_PLATFORM_POSIX)
  # plutovg's hypot and hypotf bound to their glibc 2.2.5 versions, so the client still runs on glibc 2.34
  target_compile_options(scfa_lunasvg PRIVATE -w -include "${CMAKE_CURRENT_LIST_DIR}/../lunasvg-linux-glibc.h")
  find_library(SCFA_LUNASVG_MATH m)
  if(SCFA_LUNASVG_MATH)
    target_link_libraries(scfa_lunasvg PRIVATE "${SCFA_LUNASVG_MATH}")
  endif()
else()
  target_compile_options(scfa_lunasvg PRIVATE /W0)
endif()
target_link_libraries(scfa_lunasvg PRIVATE scfa_codegen)
set_target_properties(scfa_lunasvg PROPERTIES FOLDER "dependencies")
