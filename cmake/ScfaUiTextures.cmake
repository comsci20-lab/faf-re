# scfa-ui.nx2: the textures of the engine's own interface (the remastered in-game interface behind Options >
# Interface > Updated UI visuals, and the launcher's logo), made from the design by tools/ui-textures/build.py and
# packed there. They are build output, never kept in the repository. The Windows executables carry them inside, in
# scfa.nx2 (cmake/ScfaDataArchive.cmake); a development build mounts the archive next to its executable at /scfa
# instead (moho/misc/StartupHelpers.cpp, AppendEngineHookFolder).
#
# Making them needs Python 3 with Pillow and NumPy, and Chrome or Chromium to draw the design. SCFA_UI_TEXTURES:
# AUTO (default) makes them when those are there and says so when they aren't; ON stops the configure without them;
# OFF never makes them. Without the archive the game runs as before: the option keeps the original look and the
# launcher draws its outline emblem where the logo goes.

include_guard(GLOBAL)

set(SCFA_UI_TEXTURES "AUTO" CACHE STRING "Make scfa-ui.nx2, the engine's interface textures: AUTO, ON or OFF")
set_property(CACHE SCFA_UI_TEXTURES PROPERTY STRINGS AUTO ON OFF)
set(SCFA_UI_ARCHIVE "" CACHE INTERNAL "scfa-ui.nx2 as the build makes it, empty when it isn't made")

set(_scfa_ui_dir "${PROJECT_SOURCE_DIR}/tools/ui-textures")
set(_scfa_ui_ok FALSE)
if(NOT SCFA_UI_TEXTURES STREQUAL "OFF")
  find_package(Python3 COMPONENTS Interpreter QUIET)
  if(Python3_Interpreter_FOUND)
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
    set(_scfa_ui_why "scfa-ui.nx2 (interface textures) not made: ${_scfa_ui_check_error}. It needs Python 3 with Pillow and NumPy (python -m pip install pillow numpy) and Chrome or Chromium (the CHROME environment variable names it if it isn't found)")
    if(SCFA_UI_TEXTURES STREQUAL "ON")
      message(FATAL_ERROR "${_scfa_ui_why}")
    endif()
    message(STATUS "${_scfa_ui_why}")
  endif()
endif()

if(_scfa_ui_ok)
  set(SCFA_UI_ARCHIVE "${CMAKE_BINARY_DIR}/ui-textures/scfa-ui.nx2" CACHE INTERNAL "scfa-ui.nx2 as the build makes it, empty when it isn't made")
  file(GLOB _scfa_ui_inputs CONFIGURE_DEPENDS
    "${_scfa_ui_dir}/*.py" "${_scfa_ui_dir}/*.html" "${_scfa_ui_dir}/design/*.js" "${_scfa_ui_dir}/maps/*.json"
    "${PROJECT_SOURCE_DIR}/tools/ui-vec/vecpack.py")
  # the vector pictures' pack (vec/scfa-vec.bin) is compiled from the launcher's icon table
  list(APPEND _scfa_ui_inputs "${PROJECT_SOURCE_DIR}/data/scfa/modules/lua/ui/launcher/icons.lua")
  list(APPEND _scfa_ui_inputs "${PROJECT_SOURCE_DIR}/docs/images/logo.png")
  # Exo 2 (cmake/ScfaDependencies.cmake), the design's face for labels and titles, with its licence.
  set(_scfa_ui_fonts "")
  foreach(_font fonts/ttf/Exo2-Bold.ttf fonts/ttf/Exo2-SemiBold.ttf fonts/ttf/Exo2-SemiBoldItalic.ttf OFL.txt)
    if(EXISTS "${SCFA_DEPENDENCIES_DIR}/exo2/${_font}")
      list(APPEND _scfa_ui_fonts --font "${SCFA_DEPENDENCIES_DIR}/exo2/${_font}")
      list(APPEND _scfa_ui_inputs "${SCFA_DEPENDENCIES_DIR}/exo2/${_font}")
    endif()
  endforeach()
  # The folder is made anew each time, so a texture the map no longer has doesn't stay in the archive.
  add_custom_command(
    OUTPUT "${SCFA_UI_ARCHIVE}"
    COMMAND "${CMAKE_COMMAND}" -E rm -rf "${CMAKE_BINARY_DIR}/ui-textures/files"
    COMMAND "${Python3_EXECUTABLE}" "${_scfa_ui_dir}/build.py" --out "${CMAKE_BINARY_DIR}/ui-textures/files"
            --archive "${SCFA_UI_ARCHIVE}" ${_scfa_ui_fonts}
    DEPENDS ${_scfa_ui_inputs}
    COMMENT "Drawing the interface textures (scfa-ui.nx2)"
    VERBATIM)
  add_custom_target(scfa_ui_archive DEPENDS "${SCFA_UI_ARCHIVE}")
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
