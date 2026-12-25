# meshoptimizer 1.3 (MIT, LICENSE.md in the tree): simplifies a model's triangles
# (moho/mesh/MeshAutoLod.cpp). dependencies/meshoptimizer is the tag's source archive,
# pinned by SHA256 in cmake/ScfaDependencies.cmake. One static library of the parts used, without
# its codecs, tools or install rules. SCFA_MESHOPTIMIZER_DIR, as a variable or in the environment,
# is for a tree that can't write to its dependencies folder.

if(DEFINED ENV{SCFA_MESHOPTIMIZER_DIR})
  set(SCFA_MESHOPTIMIZER_DIR "$ENV{SCFA_MESHOPTIMIZER_DIR}" CACHE PATH "Where the meshoptimizer release is unpacked")
else()
  set(SCFA_MESHOPTIMIZER_DIR "${SCFA_DEPENDENCIES_DIR}/meshoptimizer" CACHE PATH "Where the meshoptimizer release is unpacked")
endif()
set(_meshopt_src "${SCFA_MESHOPTIMIZER_DIR}/src")
if(NOT EXISTS "${_meshopt_src}/meshoptimizer.h")
  message(FATAL_ERROR "Dependencies: meshoptimizer not found in ${SCFA_MESHOPTIMIZER_DIR} (cmake -P cmake/ScfaDependencies.cmake)")
endif()

add_library(scfa_meshoptimizer STATIC
  "${_meshopt_src}/allocator.cpp"
  "${_meshopt_src}/simplifier.cpp"
  "${_meshopt_src}/vcacheoptimizer.cpp")
target_include_directories(scfa_meshoptimizer SYSTEM PUBLIC "${_meshopt_src}")
if(SCFA_PLATFORM_POSIX)
  target_compile_options(scfa_meshoptimizer PRIVATE -w)
else()
  target_compile_options(scfa_meshoptimizer PRIVATE /W0)
endif()
target_link_libraries(scfa_meshoptimizer PRIVATE scfa_codegen)
set_target_properties(scfa_meshoptimizer PROPERTIES FOLDER "dependencies")
