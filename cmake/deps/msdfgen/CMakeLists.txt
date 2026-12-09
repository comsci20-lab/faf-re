# msdfgen 1.13 (MIT, LICENSE.txt in the tree): generates MSDF glyphs for text (moho/render/font,
# issue #306). dependencies/msdfgen is the tag's source archive, pinned by SHA256 in
# cmake/ScfaDependencies.cmake. A static library of the generator and its font import, without the
# command line tool, the file writers or SVG and PNG support. SCFA_MSDFGEN_DIR, as a variable or in
# the environment, is for a tree that can't write to its dependencies folder.

if(DEFINED ENV{SCFA_MSDFGEN_DIR})
  set(SCFA_MSDFGEN_DIR "$ENV{SCFA_MSDFGEN_DIR}" CACHE PATH "Where the msdfgen release is unpacked")
else()
  set(SCFA_MSDFGEN_DIR "${SCFA_DEPENDENCIES_DIR}/msdfgen" CACHE PATH "Where the msdfgen release is unpacked")
endif()
if(NOT EXISTS "${SCFA_MSDFGEN_DIR}/msdfgen.h")
  message(FATAL_ERROR "Dependencies: msdfgen not found in ${SCFA_MSDFGEN_DIR}")
endif()

add_library(scfa_msdfgen STATIC
  "${SCFA_MSDFGEN_DIR}/core/Contour.cpp"
  "${SCFA_MSDFGEN_DIR}/core/DistanceMapping.cpp"
  "${SCFA_MSDFGEN_DIR}/core/EdgeHolder.cpp"
  "${SCFA_MSDFGEN_DIR}/core/MSDFErrorCorrection.cpp"
  "${SCFA_MSDFGEN_DIR}/core/Projection.cpp"
  "${SCFA_MSDFGEN_DIR}/core/Scanline.cpp"
  "${SCFA_MSDFGEN_DIR}/core/Shape.cpp"
  "${SCFA_MSDFGEN_DIR}/core/contour-combiners.cpp"
  "${SCFA_MSDFGEN_DIR}/core/convergent-curve-ordering.cpp"
  "${SCFA_MSDFGEN_DIR}/core/edge-coloring.cpp"
  "${SCFA_MSDFGEN_DIR}/core/edge-segments.cpp"
  "${SCFA_MSDFGEN_DIR}/core/edge-selectors.cpp"
  "${SCFA_MSDFGEN_DIR}/core/equation-solver.cpp"
  "${SCFA_MSDFGEN_DIR}/core/msdf-error-correction.cpp"
  "${SCFA_MSDFGEN_DIR}/core/msdfgen.cpp"
  "${SCFA_MSDFGEN_DIR}/core/rasterization.cpp"
  "${SCFA_MSDFGEN_DIR}/ext/import-font.cpp")
target_include_directories(scfa_msdfgen SYSTEM PUBLIC "${SCFA_MSDFGEN_DIR}")
# MSDFGEN_PUBLIC set: no generated msdfgen-config.h, these definitions stand in for it.
target_compile_definitions(scfa_msdfgen
  PUBLIC MSDFGEN_PUBLIC= MSDFGEN_USE_CPP11 MSDFGEN_DISABLE_SVG MSDFGEN_DISABLE_PNG MSDFGEN_DISABLE_VARIABLE_FONTS)
if(SCFA_PLATFORM_POSIX)
  target_compile_options(scfa_msdfgen PRIVATE -w)
else()
  target_compile_options(scfa_msdfgen PRIVATE /W0)
endif()
target_link_libraries(scfa_msdfgen PRIVATE scfa_codegen scfa_freetype)
set_target_properties(scfa_msdfgen PROPERTIES FOLDER "dependencies")
