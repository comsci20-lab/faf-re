# test <how> scripts: looks for faults in scripts and workflows
#
# Group:     Look for faults
# For:       A change to a script, a workflow or Python. A fault there shows
#            on another system, or when something fails that no test makes
#            fail. `test` and `check` run this by themselves after such
#            a change.
# Runs:      The linters and formatters that cmake/launch/linters names for the
#            kinds of the changed files, and only those. The first run fetches
#            them into the shared cache.
# Arguments: --all   every file, not only the changed ones
# Example:   scfa test release scripts
# Time:      Seconds; with --all up to a minute.
# Results:   Each finding, with its file and line. `format` corrects the layout.
# Exit:      0 when nothing was found and every program ran, else 1.

include("${SCFA_ROOT}/cmake/launch/lint.cmake")

# A part of `test`.
list(APPEND SCFA_TEST_PARTS scripts)
set(SCFA_TEST_FINDER_scripts scfa_changed_for_lint)

function(scfa_test_scripts)
  if("${ARGV}" STREQUAL "--all")
    set(all ALL)
  elseif(ARGC GREATER 0)
    scfa_refuse("test scripts" "test scripts takes --all or nothing, not ${ARGV}.")
  endif()
  if(NOT all) # else it could end without a word, as if it had looked at files. The list is looked at in any case
    scfa_lint_kinds(kinds)
    if(kinds STREQUAL "")
      message("No changed script, workflow or Python file to look at. Every one: ${SCFA_COMMAND} test ${it_HOW} scripts --all")
    elseif(kinds STREQUAL "list")
      message("Only the list of files that are not clean yet is changed: that no file is new in it")
    endif()
  endif()
  scfa_lint(right left_out ${all})
  if(left_out)
    message("Not run:\n${left_out}")
  endif()
  if(left_out OR NOT right)
    scfa_exit(1)
  endif()
endfunction()
