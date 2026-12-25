# format [--check]: formats what you changed, as GitHub wants
#
# Group:     Change the engine
# For:       Before a commit. GitHub refuses changed lines that are formatted
#            in another way.
# Runs:      git-clang-format with .clang-format, for the C and C++ files that
#            .github/workflows/format-check.yml checks. It changes only lines
#            that upstream's master does not have, committed or not. A new file
#            counts after `git add`. Then the formatters that
#            cmake/launch/linters names, for scripts and Python: a whole file, or
#            only your lines in one that not-clean.txt names.
# Arguments: --check   changes nothing and shows what it would change
# Example:   scfa format --check
# Time:      Seconds.
# Results:   The changed files; `git diff` shows them. Nothing is committed.
# Exit:      0 when the lines are formatted, by this run or before; with --check
#            1 when some are not.

include("${SCFA_ROOT}/cmake/launch/change.cmake")
include("${SCFA_ROOT}/cmake/launch/lint.cmake")
include("${SCFA_ROOT}/cmake/ScfaTools.cmake")

function(_scfa_format_fetch status folder python)
  scfa_print("Fetching clang-format")
  scfa_tools_for_pip("${folder}/pins.txt" "clang-format")
  scfa_install_packages(result "${folder}" "${python}" "${folder}/pins.txt")
  set(${status} "${result}" PARENT_SCOPE)
endfunction()

# Sets <binary> to clang-format and <git> to the command that formats changed lines with it. It is the one of the
# workflow, fetched once by its digest: each release formats some lines in another way, so one of this computer would
# undo what the check asks for.
function(scfa_get_clang_format binary git)
  if(SCFA_DRY_RUN)
    set(${binary} clang-format PARENT_SCOPE)
    set(${git} git-clang-format PARENT_SCOPE)
    return()
  endif()
  scfa_program(python3 python)
  find_program(python_path "${python}" NO_CACHE)
  if(NOT python_path)
    scfa_install_command(python3 install)
    message("format needs python3. To install it: ${install}")
    scfa_exit(1)
  endif()
  scfa_install_command(python install)
  scfa_python_lacks(lacks "${python_path}" "${install}")
  if(lacks)
    message("format needs ${lacks}")
    scfa_exit(1)
  endif()
  scfa_tool_of(release ALL clang-format RELEASE)
  scfa_lock(tmp/linters)
  scfa_made_folder(folder missing linters "clang-format-${release}-${SCFA_HOST}" _scfa_format_fetch "${python_path}")
  scfa_unlock(tmp/linters)
  if(missing)
    message("${missing}")
    scfa_exit(1)
  endif()
  set(program "${folder}/clang_format/data/bin/clang-format")
  if(EXISTS "${program}.exe")
    string(APPEND program ".exe")
  endif()
  set(${binary} "${program}" PARENT_SCOPE)
  set(${git} "${python_path}" "${folder}/clang_format/git_clang_format.py" PARENT_SCOPE)
endfunction()

function(scfa_format)
  if(ARGC GREATER 1 OR (ARGC EQUAL 1 AND NOT ARGV0 STREQUAL "--check"))
    scfa_refuse(format "format takes --check or nothing, not ${ARGV}.")
  endif()
  # The kinds of files and the folders are the workflow's.
  scfa_read_workflow(workflow format-check)
  foreach(part "extensions:--extensions ([a-z,]+)" "folders: -- ([a-z ]*[a-z]) *>")
    string(REGEX MATCH "^[a-z]+" name "${part}")
    string(REGEX REPLACE "^[a-z]+:" "" pattern "${part}")
    if(NOT workflow MATCHES "${pattern}")
      message(FATAL_ERROR "${SCFA_WORKFLOWS}/format-check does not name the ${name} as `${pattern}`.")
    endif()
    string(REPLACE " " ";" ${name} "${CMAKE_MATCH_1}")
  endforeach()
  scfa_get_clang_format(clang_format git_clang_format)

  scfa_change_base(base)
  set(command ${git_clang_format} --binary "${clang_format}" --style file --extensions "${extensions}")
  if(ARGC EQUAL 1)
    set(show --diff)
    if(SCFA_SHORT)
      set(show --diffstat) # which files: `scfa format` writes the lines
    endif()
    scfa_try(status ${command} ${show} "${base}" -- ${folders})
  else()
    # --force: files with changes that are not staged too. It ends with 1 when it formatted something.
    scfa_try(status ${command} --force "${base}" -- ${folders})
    if(NOT status MATCHES "^[01]$")
      scfa_failed("${status}" "" ${command} --force "${base}" -- ${folders})
    endif()
    set(status 0)
  endif()

  string(REPLACE "," "|" extensions "${extensions}")
  string(REPLACE ";" "|" folders "${folders}")
  scfa_new_files(new)
  list(FILTER new INCLUDE REGEX "^(${folders})/.*\\.(${extensions})$")
  if(new)
    string(REPLACE ";" " " new "${new}")
    scfa_unpack(new "${new}")
    scfa_print("Not looked at, because git does not know these files yet: ${new}\nTo add one: git add <file>")
  endif()

  set(fix FIX)
  if(ARGC EQUAL 1)
    set(fix "")
  endif()
  scfa_lint(right left_out FORMATS ${fix})
  if(left_out)
    message("Not run:\n${left_out}")
  endif()
  if(left_out OR NOT right OR NOT status EQUAL 0)
    if(ARGC EQUAL 1 AND NOT (right AND status EQUAL 0)) # not when only a program is missing
      message("To format them: ${SCFA_COMMAND} format")
    endif()
    scfa_exit(1)
  endif()
endfunction()
