# Added in our engine implementation (macOS milestone, #272): the macOS app, "Forged Alliance (scfa-re).app", built
# on the Mac it runs on from a client build (SCFA_POSIX_CLIENT=ON), as docs/MACOS.md describes:
#
#   cmake --preset macos-clang-arm64-release -DSCFA_POSIX_CLIENT=ON
#   cmake --build --preset macos-clang-arm64-release --target scfa_macos_app
#
# The app holds the client, its libraries (MoltenVK, DXC), the engine's own data (scfa/, scfa-lua.nx2, scfa-ui.nx2 when
# built), the server that hosts a game "On my PC", scfa-re-setup for FAF's game files, and its start script
# (tools/release/macos/launcher.sh) as the app's program: everything the engine looks for beside its program sits in
# Contents/MacOS. The icon is the project's logo (docs/images/logo.png); Info.plist carries the build's version
# (cmake/ScfaBuildInfo.cmake). The app is signed with SCFA_MACOS_SIGN_IDENTITY: "-" signs it for the Mac that built it
# only; a Developer ID identity also turns on the hardened runtime that notarization asks for (not tried yet, #272).
# tools/release/macos/build.sh builds it and copies it into Applications.
#
# The same file is the target's script (cmake -P), which assembles the app in a fresh folder and then replaces the
# old one, so a failed step leaves the previous app as it was.

if(CMAKE_SCRIPT_MODE_FILE)
  # --- Script mode: APP, CLIENT, SETUP, SERVER (may be empty), SOURCE_DIR, BUILD_INFO, MIN_MACOS, IDENTITY -----------
  get_filename_component(_client_dir "${CLIENT}" DIRECTORY)
  get_filename_component(_app_name "${APP}" NAME_WLE)
  set(_work "${APP}.new")
  set(_macos "${_work}/Contents/MacOS")
  set(_resources "${_work}/Contents/Resources")
  file(REMOVE_RECURSE "${_work}")
  file(MAKE_DIRECTORY "${_macos}" "${_resources}")

  # The engine finds its libraries, its data and the server beside its own program.
  file(COPY "${CLIENT}" DESTINATION "${_macos}" USE_SOURCE_PERMISSIONS)
  file(COPY "${SETUP}" DESTINATION "${_macos}" USE_SOURCE_PERMISSIONS)
  if(SERVER)
    file(COPY "${SERVER}" DESTINATION "${_macos}" USE_SOURCE_PERMISSIONS)
  endif()
  file(GLOB _libraries "${_client_dir}/*.dylib")
  if(NOT _libraries)
    message(FATAL_ERROR "No libraries beside ${CLIENT}: the client's build copies MoltenVK and DXC there")
  endif()
  file(COPY ${_libraries} DESTINATION "${_macos}" FOLLOW_SYMLINK_CHAIN)
  file(COPY "${_client_dir}/scfa" DESTINATION "${_macos}")
  foreach(_archive scfa-lua.nx2 scfa-ui.nx2)
    if(EXISTS "${_client_dir}/${_archive}")
      file(COPY "${_client_dir}/${_archive}" DESTINATION "${_macos}")
    endif()
  endforeach()
  file(COPY_FILE "${SOURCE_DIR}/tools/release/macos/launcher.sh" "${_macos}/ForgedAlliance")
  file(CHMOD "${_macos}/ForgedAlliance" PERMISSIONS OWNER_READ OWNER_WRITE OWNER_EXECUTE GROUP_READ GROUP_EXECUTE
       WORLD_READ WORLD_EXECUTE)

  # The icon, every size macOS asks for, from the 512-pixel logo.
  set(_iconset "${_work}.iconset/AppIcon.iconset")
  file(REMOVE_RECURSE "${_work}.iconset")
  file(MAKE_DIRECTORY "${_iconset}")
  foreach(_size 16 32 128 256 512)
    math(EXPR _double "${_size} * 2")
    foreach(_pair "${_size};icon_${_size}x${_size}.png" "${_double};icon_${_size}x${_size}@2x.png")
      list(GET _pair 0 _pixels)
      list(GET _pair 1 _file)
      execute_process(COMMAND sips -z ${_pixels} ${_pixels} "${SOURCE_DIR}/docs/images/logo.png" --out "${_iconset}/${_file}"
        OUTPUT_QUIET RESULT_VARIABLE _rc)
      if(NOT _rc EQUAL 0)
        message(FATAL_ERROR "sips could not make ${_file} from docs/images/logo.png")
      endif()
    endforeach()
  endforeach()
  execute_process(COMMAND iconutil -c icns "${_iconset}" -o "${_resources}/AppIcon.icns" RESULT_VARIABLE _rc)
  file(REMOVE_RECURSE "${_work}.iconset")
  if(NOT _rc EQUAL 0)
    message(FATAL_ERROR "iconutil could not make AppIcon.icns")
  endif()

  # The version the build shows players (Finder's Get Info shows it), and its numbers for CFBundleVersion.
  file(STRINGS "${BUILD_INFO}" _shown_line REGEX "^#define SCFA_BUILD_SHOWN ")
  file(STRINGS "${BUILD_INFO}" _numbers_line REGEX "^#define SCFA_BUILD_VERSION_NUMBERS ")
  string(REGEX REPLACE "^#define SCFA_BUILD_SHOWN \"(.*)\"$" "\\1" SCFA_APP_SHOWN "${_shown_line}")
  string(REGEX REPLACE "^#define SCFA_BUILD_VERSION_NUMBERS ([0-9]+),([0-9]+),([0-9]+),[0-9]+$" "\\1.\\2.\\3"
         SCFA_APP_NUMBERS "${_numbers_line}")
  if(NOT SCFA_APP_SHOWN OR NOT SCFA_APP_NUMBERS MATCHES "^[0-9]+\\.[0-9]+\\.[0-9]+$")
    message(FATAL_ERROR "${BUILD_INFO} has no SCFA_BUILD_SHOWN or SCFA_BUILD_VERSION_NUMBERS")
  endif()
  set(SCFA_APP_NAME "${_app_name}")
  set(SCFA_APP_MIN_MACOS "${MIN_MACOS}")
  configure_file("${SOURCE_DIR}/tools/release/macos/Info.plist.in" "${_work}/Contents/Info.plist" @ONLY)

  # Everything in the app at once (--deep): Contents/MacOS holds the engine's data beside its programs, which a
  # signature of the programs alone leaves unsealed. A Developer ID gets the hardened runtime and a timestamp, as
  # notarization asks; "-" signs for this Mac only.
  set(_sign codesign --force --deep --sign "${IDENTITY}")
  if(NOT IDENTITY STREQUAL "-")
    list(APPEND _sign --options runtime --timestamp)
  endif()
  execute_process(COMMAND ${_sign} "${_work}" RESULT_VARIABLE _rc)
  if(NOT _rc EQUAL 0)
    message(FATAL_ERROR "codesign could not sign the app with \"${IDENTITY}\"")
  endif()

  file(REMOVE_RECURSE "${APP}")
  file(RENAME "${_work}" "${APP}")
  message(STATUS "Built ${APP} (${SCFA_APP_SHOWN})")
  return()
endif()

# --- Configure mode -----------------------------------------------------------------------------------------------
set(SCFA_MACOS_APP_NAME "Forged Alliance (scfa-re)" CACHE STRING "The macOS app's name, without .app")
set(SCFA_MACOS_SIGN_IDENTITY "-" CACHE STRING
    "codesign identity for the macOS app: \"-\" signs it for this Mac only; a Developer ID signs it for others")
option(SCFA_MACOS_APP_SERVER "Put the server, which hosts a game On my PC, into the macOS app" ON)

set(_scfa_macos_app "${CMAKE_BINARY_DIR}/${SCFA_MACOS_APP_NAME}.app")
set(_scfa_macos_app_server "")
if(SCFA_MACOS_APP_SERVER)
  set(_scfa_macos_app_server "$<TARGET_FILE:server>")
endif()
add_custom_target(scfa_macos_app
  COMMAND "${CMAKE_COMMAND}"
    "-DAPP=${_scfa_macos_app}"
    "-DCLIENT=$<TARGET_FILE:scfa_client>"
    "-DSETUP=$<TARGET_FILE:scfa_re_setup>"
    "-DSERVER=${_scfa_macos_app_server}"
    "-DSOURCE_DIR=${PROJECT_SOURCE_DIR}"
    "-DBUILD_INFO=${CMAKE_BINARY_DIR}/generated/faf/BuildInfoGenerated.h"
    "-DMIN_MACOS=${CMAKE_OSX_DEPLOYMENT_TARGET}"
    "-DIDENTITY=${SCFA_MACOS_SIGN_IDENTITY}"
    -P "${CMAKE_CURRENT_LIST_FILE}"
  COMMENT "Making ${SCFA_MACOS_APP_NAME}.app"
  VERBATIM)
add_dependencies(scfa_macos_app scfa_client scfa_re_setup)
if(SCFA_MACOS_APP_SERVER)
  add_dependencies(scfa_macos_app server)
endif()
set_target_properties(scfa_macos_app PROPERTIES FOLDER "Package")
