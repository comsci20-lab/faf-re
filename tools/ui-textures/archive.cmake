# Draws scfa-ui.nx2 alone, for a build elsewhere that has no Chrome (its setting SCFA_UI_TEXTURES_FILE):
#
#   cmake -DOUT=<file> -P tools/ui-textures/archive.cmake
#
# The files of the archive lie beside it in <file>.files afterwards. cmake/ScfaUiTextures.cmake draws the same one in a
# build that has what README.md names.

get_filename_component(root "${CMAKE_CURRENT_LIST_DIR}/../.." ABSOLUTE)
include("${root}/cmake/ScfaPolicy.cmake" NO_POLICY_SCOPE)
if(NOT OUT)
  message(FATAL_ERROR "Name the file with -DOUT=<file>")
endif()
get_filename_component(OUT "${OUT}" ABSOLUTE BASE_DIR "${CMAKE_CURRENT_SOURCE_DIR}")
get_filename_component(folder "${OUT}" DIRECTORY)
file(MAKE_DIRECTORY "${folder}")

set(SCFA_DEPENDENCIES_ONLY exo2)
include("${root}/cmake/ScfaDependencies.cmake")
include("${root}/cmake/ScfaUiFonts.cmake")
set(fonts "")
foreach(font IN LISTS SCFA_UI_FONTS)
  list(APPEND fonts --font "${SCFA_DEPENDENCIES_DIR}/exo2/${font}")
endforeach()

find_package(Python3 COMPONENTS Interpreter REQUIRED)
cmake_host_system_information(RESULT jobs QUERY NUMBER_OF_LOGICAL_CORES)
execute_process(COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_LIST_DIR}/build.py" --out "${OUT}.files"
  --archive "${OUT}" --jobs "${jobs}" ${fonts} COMMAND_ERROR_IS_FATAL ANY)
