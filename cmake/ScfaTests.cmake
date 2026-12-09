# scfa_tests: one target that builds every GoogleTest executable below a directory.
#
#   scfa_add_tests_target(<directory>)
#
# A target counts as a test when it links gtest or gtest_main, so a new test needs no list
# entry here. Run them all with `ctest --test-dir <build> --output-on-failure`.

function(_scfa_collect_gtest_targets directory out)
  set(found "")
  get_property(targets DIRECTORY "${directory}" PROPERTY BUILDSYSTEM_TARGETS)
  foreach(target IN LISTS targets)
    get_target_property(type ${target} TYPE)
    if(NOT type STREQUAL "EXECUTABLE")
      continue()
    endif()
    get_target_property(libraries ${target} LINK_LIBRARIES)
    if(libraries AND ("gtest" IN_LIST libraries OR "gtest_main" IN_LIST libraries))
      list(APPEND found ${target})
    endif()
  endforeach()
  get_property(children DIRECTORY "${directory}" PROPERTY SUBDIRECTORIES)
  foreach(child IN LISTS children)
    _scfa_collect_gtest_targets("${child}" child_found)
    list(APPEND found ${child_found})
  endforeach()
  set(${out} "${found}" PARENT_SCOPE)
endfunction()

function(scfa_add_tests_target directory)
  _scfa_collect_gtest_targets("${directory}" targets)
  # Tests ctest runs that aren't GoogleTest programs: the difffuzz golden check (tools/difffuzz/dump.cmake).
  foreach(extra scfa_math_dump)
    if(TARGET ${extra})
      list(APPEND targets ${extra})
    endif()
  endforeach()
  list(REMOVE_DUPLICATES targets)
  # Target dependencies, not DEPENDS: the same build order, and the list stays readable as the target's
  # MANUALLY_ADDED_DEPENDENCIES (cmake/ScfaLegacyTargets.cmake links the old program names from it).
  add_custom_target(scfa_tests)
  add_dependencies(scfa_tests ${targets})
  set_target_properties(scfa_tests PROPERTIES FOLDER "Tests")
  list(LENGTH targets count)
  message(STATUS "scfa_tests: ${count} test executables")
endfunction()
