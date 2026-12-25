# Keeps in the shared cache which of a dependency's configure checks succeed, so that a new build folder does not
# compile them all again: https://github.com/Draiget/scfa-re/blob/master/cmake/ScfaCache.cmake
#
#   enable_language(OBJC)           # if it has checks in Objective-C; else none of its checks is kept
#   scfa_load_checks("${folder}")
#   add_subdirectory("${folder}" ...)
#   scfa_keep_checks("${folder}")
#
# SDL3 has 179 of the 183 checks of the macOS client: a first configure takes 19 s, and 4 s with the kept answers (Apple
# M4, 2026-12-22). It has such a list itself for Emscripten, cmake/PreseedEmscriptenCache.cmake.
#
# No kept answer may be wrong, because every later build folder would believe it:
# - Only a "yes" is kept: the program was compiled and linked. A "no" can also come from a full disk.
# - All that a check reads is in the entry's digest: see _scfa_checks_entry.
# - A check that read a header or a library from elsewhere, such as Homebrew's, is asked again in every folder. CMake's
#   log tells: it has the commands of each check.
# - No check is kept or taken when the compiler reads folders that no digest covers: ones that the environment names, or
#   those of a configuration file of Clang.
# So this is for macOS only, where the system's headers and libraries are in an SDK that has a version.
#
# Without a cache, without CMAKE_OSX_SYSROOT, which the toolchain file sets, with a CMake before 3.26, which writes no
# such log, or when the log looks different, every check runs.
# Guard: https://github.com/Draiget/scfa-re/blob/master/tests/launch/SharedCacheRules.cpp

# Engine addition: https://github.com/Draiget/scfa-re/issues/641
include_guard(GLOBAL)
include("${CMAKE_CURRENT_LIST_DIR}/ScfaGlob.cmake")
include("${CMAKE_CURRENT_LIST_DIR}/ScfaCache.cmake")

# Where Apple's compiler and linker search besides the SDK; the linker only in the folder itself.
set(SCFA_CHECKS_HOST_HEADERS "/usr/local/include")
set(SCFA_CHECKS_HOST_LIBRARIES "/usr/local/lib")

# Sets <out> to what tells one compiler of <language> from another, "" when it reads a configuration file.
function(_scfa_checks_compiler out language)
  set(${out} "" PARENT_SCOPE)
  if(NOT EXISTS "${CMAKE_${language}_COMPILER}")
    return()
  endif()
  separate_arguments(options NATIVE_COMMAND "${CMAKE_${language}_COMPILER_ARG1}")
  # /usr/bin/clang only starts that of the Xcode that is chosen, so the content is not enough.
  execute_process(COMMAND "${CMAKE_${language}_COMPILER}" ${options} --version OUTPUT_VARIABLE version ERROR_QUIET)
  if(NOT version MATCHES "Configuration file:")
    file(SHA256 "${CMAKE_${language}_COMPILER}" sum)
    set(${out} "${sum} ${version}" PARENT_SCOPE)
  endif()
endfunction()

# Sets <out> to the entry for the checks in <folder> with this compiler and these settings, "" when none may be kept.
function(_scfa_checks_entry out folder)
  set(${out} "" PARENT_SCOPE)
  if(NOT IS_DIRECTORY "${CMAKE_OSX_SYSROOT}" OR CMAKE_VERSION VERSION_LESS 3.26)
    return()
  endif()
  foreach(name CPATH C_INCLUDE_PATH OBJC_INCLUDE_PATH CPLUS_INCLUDE_PATH LIBRARY_PATH COMPILER_PATH
      CCC_OVERRIDE_OPTIONS)
    if(NOT "$ENV{${name}}" STREQUAL "")
      return()
    endif()
  endforeach()
  set(text "CMake ${CMAKE_VERSION}, ${CMAKE_GENERATOR}\n")
  foreach(language C OBJC)
    if(DEFINED CMAKE_${language}_COMPILER)
      _scfa_checks_compiler(compiler ${language})
      if(NOT compiler)
        return()
      endif()
      string(APPEND text "${language} ${compiler}")
    endif()
  endforeach()

  # The dependency's own CMake files, and the SDK by its version and build: its folder keeps the name in an update.
  scfa_glob_pattern(pattern "${folder}")
  file(GLOB files "${pattern}/CMakeLists.txt" "${pattern}/cmake/*")
  list(APPEND files "${CMAKE_OSX_SYSROOT}/SDKSettings.json"
    "${CMAKE_OSX_SYSROOT}/System/Library/CoreServices/SystemVersion.plist")
  foreach(file IN LISTS files)
    if(EXISTS "${file}" AND NOT IS_DIRECTORY "${file}")
      file(SHA256 "${file}" sum)
      get_filename_component(name "${file}" NAME)
      string(APPEND text "${sum} ${name}\n")
    endif()
  endforeach()
  execute_process(COMMAND /usr/bin/ld -v OUTPUT_VARIABLE linker ERROR_VARIABLE linker)
  string(APPEND text "${linker}")

  # The flags and settings that CMake hands to a check, and the dependency's options.
  get_cmake_property(names VARIABLES)
  string(CONCAT settings
    ".*_FLAGS.*|.*_STANDARD.*|.*_EXTENSIONS|OSX_.*|TRY_COMPILE_.*|REQUIRED_.*|FIND_.*|.*_PATH|BUILD_TYPE|"
    "POSITION_INDEPENDENT_CODE|INTERPROCEDURAL_OPTIMIZATION|LINKER_TYPE")
  list(FILTER names INCLUDE REGEX "^(CMAKE_(${settings})|SDL_.*)$")
  list(SORT names)
  foreach(name IN LISTS names)
    string(APPEND text "${name}=${${name}}\n")
  endforeach()
  foreach(name CMAKE_C_COMPILER_ARG1 CMAKE_OBJC_COMPILER_ARG1)
    string(APPEND text "${name}=${${name}}\n")
  endforeach()
  foreach(name SDKROOT MACOSX_DEPLOYMENT_TARGET OBJCFLAGS)
    string(APPEND text "${name}=$ENV{${name}}\n")
  endforeach()

  scfa_glob_pattern(pattern "${SCFA_CHECKS_HOST_HEADERS}")
  file(GLOB_RECURSE headers "${pattern}/*")
  scfa_glob_pattern(pattern "${SCFA_CHECKS_HOST_LIBRARIES}")
  file(GLOB libraries LIST_DIRECTORIES OFF "${pattern}/*")
  foreach(file IN LISTS headers libraries)
    file(TIMESTAMP "${file}" time "%s" UTC)
    string(APPEND text "${file} ${time}\n")
  endforeach()

  # Two checkouts differ in where they are, which no check depends on.
  string(REPLACE "${CMAKE_BINARY_DIR}" "<build>" text "${text}")
  string(REPLACE "${CMAKE_SOURCE_DIR}" "<checkout>" text "${text}")
  string(SHA256 digest "${text}")
  string(SUBSTRING "${digest}" 0 32 digest)
  get_filename_component(name "${folder}" NAME)
  set(${out} "built/checks-${name}-${digest}" PARENT_SCOPE)
endfunction()

# Tells CMake the kept answers to the checks in <folder>. Only the first configure of a build folder needs them: later
# ones have every answer in CMakeCache.txt.
function(scfa_load_checks folder)
  get_filename_component(name "${folder}" NAME)
  set(first OFF)
  if(NOT DEFINED CACHE{SCFA_CHECKS_${name}})
    set(first ON)
    _scfa_checks_entry(entry "${folder}")
    set(SCFA_CHECKS_${name} "${entry}" CACHE INTERNAL "The shared cache's entry for the checks of ${name}")
  endif()
  set(entry "$CACHE{SCFA_CHECKS_${name}}")
  if(NOT entry)
    return()
  endif()
  get_filename_component(build "${CMAKE_BINARY_DIR}" NAME)
  scfa_cache_use("checks-${name}-${build}" "${entry}")
  if(first)
    set(own "${CMAKE_BINARY_DIR}/CMakeFiles/known-checks/${name}")
    scfa_cache_lock("${entry}")
    scfa_cache_fetch(found "${entry}" "${own}")
    scfa_cache_unlock("${entry}")
    if(found)
      file(STRINGS "${own}/yes.txt" answers)
      foreach(answer IN LISTS answers)
        if(NOT DEFINED CACHE{${answer}})
          set(${answer} 1 CACHE INTERNAL "Known from another build folder: cmake/ScfaKnownChecks.cmake")
        endif()
      endforeach()
      list(LENGTH answers count)
      message(STATUS "${name}: ${count} checks are known from another build folder")
    else()
      set_property(GLOBAL PROPERTY SCFA_CHECKS_TO_KEEP_${name} "${entry}")
      set_property(GLOBAL PROPERTY SCFA_CHECKS_OBJC_${name} "${CMAKE_OBJC_COMPILER}")
    endif()
  endif()
endfunction()

# Keeps the answers that this configure got to the checks in <folder>, if scfa_load_checks had none.
function(scfa_keep_checks folder)
  get_filename_component(name "${folder}" NAME)
  get_property(entry GLOBAL PROPERTY SCFA_CHECKS_TO_KEEP_${name})
  set(log "${CMAKE_BINARY_DIR}/CMakeFiles/CMakeConfigureLog.yaml")
  get_property(objective GLOBAL PROPERTY SCFA_CHECKS_OBJC_${name})
  if(NOT entry OR NOT EXISTS "${log}" OR NOT objective STREQUAL "${CMAKE_OBJC_COMPILER}")
    return()
  endif()
  # CMake holds back the last few KB of its log. This pushes the last checks out into the file; if CMake held back more,
  # they would only run again in the next folder.
  string(REPEAT "-" 16384 line)
  message(CONFIGURE_LOG "${line}")
  file(READ "${log}" events)
  string(REGEX REPLACE "[][;]" " " events "${events}") # they would join or cut the parts of a list
  string(REPLACE "\n  -\n" ";" events "${events}")

  # Where a check may read from: its own folder, the SDK and the compiler. The other two paths only start programs.
  get_filename_component(compiler "${CMAKE_C_COMPILER}" DIRECTORY)
  get_filename_component(objective "${CMAKE_OBJC_COMPILER}" DIRECTORY)
  file(REAL_PATH "${CMAKE_BINARY_DIR}" build)
  set(known "${CMAKE_BINARY_DIR}/CMakeFiles/" "${build}/CMakeFiles/" "${CMAKE_OSX_SYSROOT}" "${compiler}/"
    "${objective}/" "${CMAKE_MAKE_PROGRAM}" "--ld-path=/usr/bin/ld")
  set(answers "")
  foreach(event IN LISTS events)
    # The last part of an event is the output of the build, with its commands, and the exit status.
    if(event MATCHES "kind: \"try_compile" AND event MATCHES "\n      - \"[^\n]*/?${name}/[^\n]*\"\n"
        AND event MATCHES "\n    buildResult:\n      variable: \"([A-Za-z0-9_]+)\"\n(.*)\n      exitCode: 0")
      set(answer "${CMAKE_MATCH_1}")
      set(commands "${CMAKE_MATCH_2}")
      foreach(path IN LISTS known)
        string(REPLACE "${path}" "" commands "${commands}")
      endforeach()
      if("$CACHE{${answer}}" STREQUAL "1" AND commands MATCHES "Run Build Command"
          AND NOT commands MATCHES "([ \n=,:'\"]|[ \n]-[A-Za-z]+)/[^ ]")
        string(APPEND answers "${answer}\n")
      endif()
    endif()
  endforeach()
  if(NOT answers)
    return()
  endif()

  set(own "${CMAKE_BINARY_DIR}/CMakeFiles/known-checks/${name}")
  file(WRITE "${own}/yes.txt" "${answers}")
  scfa_cache_lock("${entry}")
  scfa_cache_path(path "${entry}")
  if(NOT EXISTS "${path}")
    scfa_cache_store("${entry}" "${own}" yes.txt)
  endif()
  scfa_cache_unlock("${entry}")
endfunction()
