# scfa-ui.nx2: the textures of the engine's own interface (the remastered in-game interface behind Options >
# Interface > Updated UI visuals, and the launcher's logo), made from the design by tools/ui-textures/build.py and
# packed there. They are build output, never kept in the repository. The Windows executables carry them inside, in
# scfa.nx2 (cmake/ScfaDataArchive.cmake); a development build mounts the archive next to its executable at /scfa
# instead (moho/misc/StartupHelpers.cpp, AppendEngineHookFolder). One build folder draws them and the others of the user
# take them (cmake/ScfaBuildOnce.cmake).
#
# Making them needs Python 3 with Pillow and NumPy, and Chrome or Chromium to draw the design. SCFA_UI_TEXTURES:
# AUTO (default) makes them when those are there and says so when they aren't; ON stops the configure without them;
# OFF never makes them. Without the archive the game runs as before: the option keeps the original look and the
# launcher draws its outline emblem where the logo goes. SCFA_UI_TEXTURES_FILE names an archive that was made elsewhere
# (tools/ui-textures/archive.cmake), for a build without Chrome: it is taken as it is, and nothing is drawn.

include_guard(GLOBAL)

include("${CMAKE_CURRENT_LIST_DIR}/ScfaGlob.cmake")
include("${CMAKE_CURRENT_LIST_DIR}/ScfaTools.cmake")
set(SCFA_UI_TEXTURES "AUTO" CACHE STRING "Make scfa-ui.nx2, the engine's interface textures: AUTO, ON or OFF")
set_property(CACHE SCFA_UI_TEXTURES PROPERTY STRINGS AUTO ON OFF)
set(SCFA_UI_ARCHIVE "" CACHE INTERNAL "scfa-ui.nx2 as the build makes it, empty when it isn't made")

set(SCFA_UI_TEXTURES_FILE "" CACHE FILEPATH "A scfa-ui.nx2 made elsewhere, in place of drawing one")

set(_scfa_ui_dir "${PROJECT_SOURCE_DIR}/tools/ui-textures")
set(_scfa_ui_ok FALSE)
if(SCFA_UI_TEXTURES_FILE)
  get_filename_component(_scfa_ui_archive "${SCFA_UI_TEXTURES_FILE}" ABSOLUTE BASE_DIR "${PROJECT_SOURCE_DIR}")
  if(NOT EXISTS "${_scfa_ui_archive}")
    message(FATAL_ERROR "SCFA_UI_TEXTURES_FILE: there is no file ${_scfa_ui_archive}")
  endif()
  set(SCFA_UI_ARCHIVE "${_scfa_ui_archive}" CACHE INTERNAL "scfa-ui.nx2, made elsewhere")
elseif(NOT SCFA_UI_TEXTURES STREQUAL "OFF")
  find_package(Python3 COMPONENTS Interpreter QUIET)
  set(_scfa_ui_check_error "")
  if(Python3_Interpreter_FOUND)
    scfa_python_lacks(_scfa_ui_check_error "${Python3_EXECUTABLE}" "https://www.python.org/downloads/")
  endif()
  if(_scfa_ui_check_error)
    string(REGEX REPLACE "[.] To install it:\n.*" "" _scfa_ui_check_error "${_scfa_ui_check_error}")
    string(PREPEND _scfa_ui_check_error "it takes ")
  elseif(Python3_Interpreter_FOUND)
    execute_process(
      COMMAND "${Python3_EXECUTABLE}" "${_scfa_ui_dir}/build.py" --check
      RESULT_VARIABLE _scfa_ui_check
      OUTPUT_QUIET ERROR_VARIABLE _scfa_ui_check_error)
    if(_scfa_ui_check EQUAL 0)
      set(_scfa_ui_ok TRUE)
    endif()
  else()
    set(_scfa_ui_check_error "no Python 3")
  endif()
  if(NOT _scfa_ui_ok)
    string(STRIP "${_scfa_ui_check_error}" _scfa_ui_check_error)
    set(_scfa_ui_why "scfa-ui.nx2 (interface textures) not made: ${_scfa_ui_check_error}. It needs Python 3 with Pillow and NumPy (python -m pip install --upgrade pillow numpy) and Chrome or Chromium (the CHROME environment variable names it if it isn't found)")
    if(SCFA_UI_TEXTURES STREQUAL "ON")
      message(FATAL_ERROR "${_scfa_ui_why}")
    endif()
    message(STATUS "${_scfa_ui_why}")
  endif()
endif()

if(_scfa_ui_ok)
  scfa_glob_pattern(_scfa_ui_pattern "${_scfa_ui_dir}")
  scfa_glob_pattern(_scfa_root_pattern "${PROJECT_SOURCE_DIR}")
  file(GLOB _scfa_ui_inputs CONFIGURE_DEPENDS "${_scfa_ui_pattern}/*.*" "${_scfa_ui_pattern}/design/*"
    "${_scfa_ui_pattern}/maps/*"
    "${_scfa_root_pattern}/tools/ui-vec/vecpack.py")
  list(FILTER _scfa_ui_inputs EXCLUDE REGEX "/(README[.]md|test_[^/]*|[.][^/]*)$")
  # the vector pictures' pack (vec/scfa-vec.bin) is compiled from the launcher's icon table
  list(APPEND _scfa_ui_inputs "${PROJECT_SOURCE_DIR}/data/scfa/modules/lua/ui/launcher/icons.lua")
  list(APPEND _scfa_ui_inputs "${PROJECT_SOURCE_DIR}/docs/images/logo.png")
  # Exo 2 (cmake/ScfaDependencies.cmake), the design's face for labels and titles, with its licence. The archive would
  # be made without a file that is missing, and the interface would silently show another face.
  set(_scfa_ui_fonts "")
  include(ScfaUiFonts)
  foreach(_font IN LISTS SCFA_UI_FONTS)
    set(_face "${SCFA_DEPENDENCIES_DIR}/exo2/${_font}")
    if(NOT EXISTS "${_face}")
      message(FATAL_ERROR "${_face} is missing, a file of the interface's typeface. Delete the folder "
        "${SCFA_DEPENDENCIES_DIR}/exo2 and configure again: that unpacks it anew.")
    endif()
    list(APPEND _scfa_ui_fonts --font "${_face}")
    list(APPEND _scfa_ui_inputs "${_face}")
  endforeach()
  set(_scfa_ui_folder "${CMAKE_BINARY_DIR}/ui-textures")
  set(_scfa_ui_archive "${_scfa_ui_folder}/result/scfa-ui.nx2")
  set(_scfa_ui_files "<WORK>/files")
  if(WIN32) # cmake/ScfaDataArchive.cmake packs the loose files into the executable
    set(_scfa_ui_files "<RESULT>/files")
  endif()
  include(ScfaBuildOnce)
  scfa_build_once(scfa_ui_archive
    NAME ui-textures
    TITLE "Interface textures (scfa-ui.nx2)"
    FOLDER "${_scfa_ui_folder}"
    FILES scfa-ui.nx2
    COMMAND "${Python3_EXECUTABLE}" "${_scfa_ui_dir}/build.py" --out ${_scfa_ui_files} --archive <RESULT>/scfa-ui.nx2
      --jobs <JOBS> ${_scfa_ui_fonts}
    INPUTS ${_scfa_ui_inputs}
    ASK "${Python3_EXECUTABLE}" "${_scfa_ui_dir}/build.py" --versions)
  set(SCFA_UI_ARCHIVE "${_scfa_ui_archive}" CACHE INTERNAL
    "scfa-ui.nx2 as the build makes it, empty when it isn't made")
endif()

# Puts scfa-ui.nx2 in `directory` (the folder `target`'s executable is built into) when the build makes it.
function(scfa_stage_ui_archive target directory)
  if(NOT SCFA_UI_ARCHIVE)
    return()
  endif()
  set(_staged "${directory}/scfa-ui.nx2")
  add_custom_command(
    OUTPUT "${_staged}"
    COMMAND "${CMAKE_COMMAND}" -E copy_if_different "${SCFA_UI_ARCHIVE}" "${_staged}"
    DEPENDS "${SCFA_UI_ARCHIVE}"
    VERBATIM)
  add_custom_target(${target}_ui_archive DEPENDS "${_staged}")
  add_dependencies(${target} ${target}_ui_archive)
endfunction()
