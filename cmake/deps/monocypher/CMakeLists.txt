# Monocypher 4.0.2 (BSD-2-Clause or CC0, LICENCE.md in the tree): the net channel's
# authenticated encryption (src/remote/net, issue #145). dependencies/monocypher is the
# tag's source archive, pinned by SHA256 in cmake/ScfaDependencies.cmake. One C file.

set(_monocypher_src "${SCFA_DEPENDENCIES_DIR}/monocypher/src")
if(NOT EXISTS "${_monocypher_src}/monocypher.c")
  # Nothing in the engine needs the net channel yet, so a tree fetched before it existed
  # (or configured with SCFA_FETCH_DEPENDENCIES=OFF) still builds; the channel is left out.
  message(STATUS "Dependencies: Monocypher not found in ${_monocypher_src}; the net channel (src/remote/net) is not built")
  return()
endif()

# The optional Ed25519 (SHA-512) signatures too: the game checks a release's signed release.json
# with them before it installs the release (moho/app/ReleaseSigning.h).
add_library(scfa_monocypher STATIC "${_monocypher_src}/monocypher.c" "${_monocypher_src}/optional/monocypher-ed25519.c")
target_include_directories(scfa_monocypher SYSTEM PUBLIC "${_monocypher_src}" "${_monocypher_src}/optional")
if(SCFA_PLATFORM_POSIX)
  target_compile_options(scfa_monocypher PRIVATE -w)
else()
  target_compile_options(scfa_monocypher PRIVATE /W0)
endif()
target_link_libraries(scfa_monocypher PRIVATE scfa_codegen)
set_target_properties(scfa_monocypher PROPERTIES FOLDER "dependencies")
