# check [part...] [--body <file>]: runs GitHub's checks here, before you push
#
# Group:     Change the engine
# For:       Before a push or a pull request, in place of the checks one by one.
#            It looks at every commit that upstream's master does not have, and
#            at what is not committed yet.
# Runs:      `test`, and for each workflow of a pull request on GitHub the part
#            of its name, when the change starts that workflow. Parts that build
#            or play recorded games come last. Every part runs, also after one
#            that failed. The last lines name what failed and the command that
#            repeats only that, and what did not run here, with the reason.
# Arguments: The names of parts, to run only those, whatever changed. The
#            command with --dry-run lists them, with the programs each runs.
#            --body <file>  the text of the pull request, which one part reads
#            --kinds        runs nothing and prints the kinds of files that the
#                           change has and script-lint looks at, for GitHub
#            --plan         runs nothing and prints what the change can reach:
#                           the programs and tests in each configuration with
#                           the files that lead to them, the recorded games it
#                           asks for, and the parts above that it starts. It
#                           reads the build folders of this checkout as they are
#                           and says "everything" where they do not bound the
#                           change, with the reason. With it:
#                           --json           the plan as JSON, and nothing else
#                           --base <commit>  the change starts where it left
#                                            that commit's line, not upstream's
#                                            master
#                           --head <commit>  and ends there, not at the files as
#                                            they are now
#                           --graph <configuration>=<build folder>
#                                            plans nothing and writes what that
#                                            folder knows into build/plan/graphs,
#                                            for the commit that the checkout
#                                            holds: a workflow keeps it for the
#                                            plans of later changes
#                           --same <build folder>=<build folder>
#                                            plans nothing and compares what the
#                                            programs that play recorded games
#                                            are made of in two build folders of
#                                            one commit: the objects they link
#                                            and their order, each command, what
#                                            the simulation registers, what the
#                                            program without a window imports.
#                                            For a build option that must change
#                                            none of it (SCFA_SIM_ALONE)
#            --quick        while you work: the short parts, and the tests that
#                           the plan names, in the dev build, without those that
#                           took more than a minute a run here. No proof for a
#                           merge: its last lines name what it left out
#            --full         every part, whatever changed
# Example:   scfa check
# Time:      The first parts take seconds; then as long as `test`, the builds
#            for the other systems that this one can make, and the recorded
#            games.
# Results:   On the screen, in tmp/logs, and where `test` and the recorded games
#            leave theirs. A part that builds uses build/check-<part>, which
#            `clean` deletes.
# Exit:      0 when everything that ran passed, else 1.
# New check: CONTRIBUTING.md, "How to connect a check".

include("${SCFA_ROOT}/cmake/toolchains/ndk.cmake")
include("${SCFA_ROOT}/cmake/launch/change.cmake")
include("${SCFA_ROOT}/cmake/launch/lint.cmake")
include("${SCFA_ROOT}/cmake/launch/plan.cmake")

set(SCFA_NEEDS python3 node)
set(SCFA_CHECKS "${SCFA_ROOT}/cmake/launch/checks")

# ---- What a file in cmake/launch/checks may call ----
# GUARDED(checks): a part says what it needs through scfa_check_needs and runs through scfa_check_run, scfa_check_step,
# scfa_check_command, scfa_check_lint or scfa_check_games, so that nothing is left out without a word.
#   Why: "passed" has to mean that GitHub passes too. A part that skips itself makes that untrue.
#   Evidence: https://github.com/Draiget/scfa-re/issues/610
#   Guard: https://github.com/Draiget/scfa-re/blob/master/cmake/launch/check-files.cmake,
#     which .github/workflows/check-files.yml runs
#   To change it: https://github.com/Draiget/scfa-re/blob/master/CONTRIBUTING.md#how-to-connect-a-check

# Notes that <what> failed in the part that runs, SCFA_CHECK_PART.
function(scfa_check_failed what)
  set_property(GLOBAL APPEND PROPERTY SCFA_CHECK_AGAIN "${SCFA_CHECK_PART}")
  set_property(GLOBAL APPEND_STRING PROPERTY SCFA_CHECK_FAILED "\n  ${SCFA_CHECK_PART}: ${what}")
endfunction()

# Notes why the rest of the part does not run here. The caller sets SCFA_CHECK_LACKS.
function(scfa_check_left_out why)
  get_property(runs GLOBAL PROPERTY SCFA_CHECK_RUNS)
  set(rest "")
  if(runs GREATER 0)
    set(rest "the rest ")
  endif()
  set_property(GLOBAL APPEND_STRING PROPERTY SCFA_CHECK_LEFT_OUT "\n  ${SCFA_CHECK_PART}: ${rest}${why}")
endfunction()

# What the commands after it need. Without one of them they do not run, and the end of `check` says why:
#   SYSTEM <system>...    macos, linux or windows: one of these
#   MACHINE <processor>   arm64 or x64
#   PROGRAMS <name>...    each of these
#   ANDROID               an NDK that is new enough
#   TEXT                  the text of the pull request, whose file is SCFA_CHECK_TEXT
#   TOOLCHAIN             a compiler and a C library that are new enough, where the system's file knows them
function(scfa_check_needs)
  if(SCFA_CHECK_LACKS)
    return()
  endif()
  cmake_parse_arguments(needs "ANDROID;TEXT;TOOLCHAIN" "MACHINE" "SYSTEM;PROGRAMS" ${ARGV})
  string(REGEX MATCH "^([a-z]+)-(.*)$" host "${SCFA_HOST}")
  set(system "${CMAKE_MATCH_1}")
  set(machine "${CMAKE_MATCH_2}")
  set(why "")
  if(needs_SYSTEM AND NOT system IN_LIST needs_SYSTEM)
    list(JOIN needs_SYSTEM " or " systems)
    set(why "needs the system ${systems}")
  endif()
  if(needs_MACHINE AND NOT machine STREQUAL needs_MACHINE)
    string(APPEND why "\nneeds a computer with ${needs_MACHINE}")
  endif()
  foreach(program IN LISTS needs_PROGRAMS)
    scfa_program("${program}" name)
    find_program(found "${name}" NO_CACHE)
    if(NOT found)
      scfa_install_command("${program}" install)
      string(APPEND why "\nneeds ${program}. To install it: ${install}")
    elseif(program STREQUAL "python3")
      scfa_install_command(python install)
      scfa_python_lacks(lacks "${found}" "${install}")
      if(lacks)
        string(APPEND why "\nneeds ${lacks}")
      endif()
    endif()
    unset(found)
  endforeach()
  if(needs_ANDROID)
    scfa_find_android_ndk(ndk)
    set(revision "")
    if(ndk)
      scfa_android_ndk_revision(revision "${ndk}")
    endif()
    scfa_too_old(lacks ANDROID ndk "${revision}" "the Android NDK" "${SCFA_ANDROID_INSTALLS}")
    if(lacks)
      string(APPEND why "\nneeds ${lacks}")
    endif()
  endif()
  if(needs_TEXT AND NOT SCFA_CHECK_TEXT)
    string(APPEND why "\nneeds the text of the pull request: ${SCFA_COMMAND} check ${SCFA_CHECK_PART} --body <file>")
  endif()
  if(needs_TOOLCHAIN AND NOT why AND COMMAND scfa_toolchain_lacks)
    scfa_toolchain_lacks(lacks)
    if(lacks)
      string(APPEND why "\nneeds ${lacks}")
    endif()
  endif()
  string(REGEX REPLACE "^\n" "" why "${why}")
  string(REPLACE "\n" ", and it " why "${why}")
  if(why)
    scfa_check_left_out("${why}")
    set(SCFA_CHECK_LACKS ON PARENT_SCOPE)
    return()
  endif()
endfunction()

# Runs a command of the part, in the checkout's folder.
function(scfa_check_run program)
  if(SCFA_CHECK_LACKS)
    return()
  endif()
  if(NOT program MATCHES "/" AND NOT SCFA_DRY_RUN) # else a file that the part has built
    scfa_program("${program}" name)
    find_program(found "${name}" NO_CACHE)
    if(NOT found)
      scfa_install_command("${program}" install)
      scfa_check_failed("did not run without ${program}. To install it: ${install}")
      set(SCFA_CHECK_LACKS ON PARENT_SCOPE)
      return()
    endif()
    if(program STREQUAL "python3")
      scfa_install_command(python install)
      scfa_python_lacks(lacks "${found}" "${install}")
      if(lacks)
        scfa_check_failed("did not run, as it needs ${lacks}")
        set(SCFA_CHECK_LACKS ON PARENT_SCOPE)
        return()
      endif()
    endif()
  endif()
  get_property(number GLOBAL PROPERTY SCFA_CHECK_RUNS)
  math(EXPR number "0${number} + 1")
  set_property(GLOBAL PROPERTY SCFA_CHECK_RUNS ${number})
  scfa_try_logged(status "check-${SCFA_CHECK_PART}-${number}" "" ${ARGV})
  if(NOT status EQUAL 0)
    scfa_command_line(line ${ARGV})
    string(REGEX REPLACE "\n.*" " ..." line "${line}")
    scfa_check_failed("${line} (${status})")
  endif()
  set(SCFA_CHECK_STATUS "${status}" PARENT_SCOPE)
endfunction()

# The same for a command without which the next ones mean nothing, such as a build before its tests.
function(scfa_check_step)
  set(SCFA_CHECK_STATUS 0)
  scfa_check_run(${ARGV})
  if(SCFA_CHECK_LACKS OR NOT SCFA_CHECK_STATUS EQUAL 0)
    set(SCFA_CHECK_LACKS ON PARENT_SCOPE)
  endif()
endfunction()

# Configures the preset <preset> with the other arguments, as `cmake --preset` does, but in a build folder of the part:
# SCFA_CHECK_BUILD. In the preset's own folder the settings of another part, or yours, would count too. A second preset of
# the part gets a folder of its own beside it, named after the preset: a folder keeps the system that it was made for.
macro(scfa_check_configure preset)
  if(SCFA_CHECK_BUILD)
    set(SCFA_CHECK_BUILD "build/check-${SCFA_CHECK_PART}-${preset}")
  else()
    set(SCFA_CHECK_BUILD "build/check-${SCFA_CHECK_PART}")
  endif()
  scfa_lock("${SCFA_CHECK_BUILD}")
  scfa_check_step(cmake --preset "${preset}" -B "${SCFA_CHECK_BUILD}" ${ARGN})
endmacro()

# Builds there what `cmake --build --preset <preset>` with the other arguments builds.
macro(scfa_check_build preset)
  set(_targets ${ARGN})
  if(NOT _targets)
    scfa_preset_targets(_targets "${preset}")
  endif()
  scfa_check_step(cmake --build "${SCFA_CHECK_BUILD}" ${_targets})
endmacro()

# Sets <out> to "--target" and the targets that the build preset <preset> names, "" when it names none.
function(scfa_preset_targets out preset)
  file(READ "${SCFA_ROOT}/CMakePresets.json" json)
  string(JSON last LENGTH "${json}" buildPresets)
  math(EXPR last "${last} - 1")
  set(targets "")
  foreach(index RANGE ${last})
    string(JSON name GET "${json}" buildPresets ${index} name)
    string(JSON count ERROR_VARIABLE none LENGTH "${json}" buildPresets ${index} targets)
    if(name STREQUAL preset AND NOT none)
      math(EXPR count "${count} - 1")
      foreach(number RANGE ${count})
        string(JSON target GET "${json}" buildPresets ${index} targets ${number})
        list(APPEND targets "${target}")
      endforeach()
    endif()
  endforeach()
  if(targets)
    list(PREPEND targets --target)
  endif()
  set(${out} "${targets}" PARENT_SCOPE)
endfunction()

# Runs another command of scfa-re as the part, in a process of its own: it may end its script. FOR <words> are
# those of the workflow's step that it takes the place of.
function(scfa_check_command)
  if(SCFA_CHECK_LACKS) # what the part needed before it did not run here: the graph of a build that was not made
    return()
  endif()
  cmake_parse_arguments(PARSE_ARGV 0 of "" FOR "")
  set(ARGV ${of_UNPARSED_ARGUMENTS})
  scfa_try(status cmake -P cmake/launch/scfa.cmake -- ${ARGV})
  if(NOT status EQUAL 0)
    string(JOIN " " line ${ARGV})
    scfa_check_failed("${SCFA_COMMAND} ${line} (${status}); its last lines above say what failed")
  endif()
endfunction()

# Runs the linters and formatters that the changed files ask for.
function(scfa_check_lint)
  scfa_lint(right left_out)
  if(NOT right)
    scfa_check_failed("the lines above name each finding; `${SCFA_COMMAND_ALONE} format` corrects the layout")
  endif()
  if(left_out)
    scfa_check_left_out("${left_out}")
  endif()
endfunction()

# Plays the recorded games. A part that does so runs after a change to what they show, not to what its workflow names.
function(scfa_check_games)
  scfa_changed_for_extended_replays(file)
  if(file)
    scfa_print("The extended set, because ${file} changed.")
    scfa_check_command(test release replays extended)
  else()
    scfa_check_command(test release replays)
  endif()
endfunction()

# Names the commands of the workflow that only make GitHub's computer ready, by words of theirs. A contributor's is
# ready, or scfa_check_needs says what it lacks.
function(scfa_check_setup)
endfunction()

# For the commands of the workflow that have <words>... in them, or without words for all of it: they run nowhere else.
function(scfa_check_only_on_github why)
  scfa_check_left_out("runs only on GitHub: ${why}")
endfunction()

# ---- The command ----

# Runs the part <part>.
function(scfa_check_part part)
  set(SCFA_CHECK_PART "${part}")
  set(SCFA_CHECK_LACKS OFF)
  set(SCFA_CHECK_BUILD "")
  set_property(GLOBAL PROPERTY SCFA_CHECK_RUNS 0) # names the logs of the part, the same ones each time
  if(part STREQUAL "test" AND SCFA_CHECK_QUICK)
    scfa_check_command(test dev changed --plan)
  elseif(part STREQUAL "test")
    scfa_check_command(test release changed)
  else()
    include("${SCFA_CHECKS}/${part}.cmake")
  endif()
  scfa_unlock() # or two checks whose parts have another order would wait for each other for good
endfunction()

function(scfa_check)
  scfa_glob_pattern(pattern "${SCFA_CHECKS}")
  file(GLOB parts RELATIVE "${SCFA_CHECKS}" "${pattern}/*.cmake")
  if(NOT parts) # "passed" would be about nothing
    message("No check was found in ${SCFA_CHECKS}.")
    scfa_exit(1)
  endif()
  string(REPLACE ".cmake" "" parts "${parts}")
  set(long "")
  set(games "")
  set(linting "")
  foreach(part IN LISTS parts)
    file(READ "${SCFA_CHECKS}/${part}.cmake" text)
    if(text MATCHES "scfa_check_lint")
      list(APPEND linting "${part}")
    endif()
    if(text MATCHES "scfa_check_games")
      list(APPEND games "${part}")
    elseif(text MATCHES "scfa_check_step")
      list(APPEND long "${part}")
    endif()
  endforeach()
  list(REMOVE_ITEM parts ${long} ${games} "")
  set(all ${parts} test ${long} ${games})

  set(asked "")
  set(SCFA_CHECK_TEXT "")
  set(plan OFF)
  set(json OFF)
  set(quick OFF)
  set(full OFF)
  set(of_change "")
  set(graph "")
  set(same "")
  set(arguments ${ARGV})
  while(NOT "${arguments}" STREQUAL "") # `while(arguments)` ends at a word like OFF
    list(POP_FRONT arguments word)
    if(word STREQUAL "--body")
      list(POP_FRONT arguments file)
      scfa_unpack(file "${file}")
      cmake_path(ABSOLUTE_PATH file BASE_DIRECTORY "${SCFA_ROOT}" NORMALIZE OUTPUT_VARIABLE SCFA_CHECK_TEXT)
      if(NOT EXISTS "${SCFA_CHECK_TEXT}" OR IS_DIRECTORY "${SCFA_CHECK_TEXT}")
        scfa_refuse(check "There is no file ${SCFA_CHECK_TEXT} for --body. Its path starts at the checkout's folder, \
or is complete.")
      endif()
    elseif(word STREQUAL "--kinds")
      scfa_lint_kinds(kinds)
      scfa_print("${kinds}")
      return()
    elseif(word MATCHES "^--(plan|json|quick|full)$")
      set(${CMAKE_MATCH_1} ON)
    elseif(word MATCHES "^--(base|head)$")
      string(TOUPPER "${CMAKE_MATCH_1}" name)
      list(POP_FRONT arguments commit)
      scfa_unpack(SCFA_PLAN_${name} "${commit}") # scfa_plan_make reads them; a commit may be named HEAD
      set(of_change ON)
    elseif(word MATCHES "^--(graph|same)$")
      list(POP_FRONT arguments ${CMAKE_MATCH_1})
    elseif(word IN_LIST all)
      list(APPEND asked "${word}")
    else()
      string(JOIN ", " all ${all})
      scfa_refuse(check "check has no part ${word}. Its parts: ${all}.")
    endif()
  endwhile()
  if(plan)
    if(asked OR quick OR full)
      scfa_refuse(check "--plan prints what the change asks for and runs nothing, so it takes no part, --quick or --full.")
    endif()
    if(graph OR same)
      if(json OR of_change OR (graph AND same))
        scfa_refuse(check "--graph writes a snapshot and --same compares two build folders. Neither plans, so each \
stands alone behind --plan.")
      endif()
      if(graph)
        scfa_plan_keep("${graph}")
      else()
        scfa_plan_same("${same}")
      endif()
      return()
    endif()
    scfa_plan_show("${json}")
    return()
  elseif(json OR of_change OR graph OR same)
    scfa_refuse(check "--json, --base, --head, --graph and --same belong to --plan.")
  elseif(quick AND (full OR asked))
    scfa_refuse(check "--quick chooses by itself, so it takes no part and no --full.")
  endif()
  scfa_change_base(SCFA_CHANGE_BASE)
  scfa_jobs(build SCFA_CHECK_JOBS)
  set(ENV{CMAKE_BUILD_PARALLEL_LEVEL} "${SCFA_CHECK_JOBS}")

  if(asked)
    set(all ${asked})
  endif()
  foreach(part IN LISTS linting)
    if(part IN_LIST all)
      set(ENV{SCFA_PARTS_FOLLOW} scripts) # `test` leaves this part to it
    endif()
  endforeach()
  set(SCFA_CHECK_QUICK "${quick}")
  set(not_quick "")
  if(quick)
    set(ENV{SCFA_TEST_QUICK} 1) # `test` leaves the runs for memory errors and races to the whole check
  endif()
  foreach(part IN LISTS all)
    set(asks ON)
    if(quick AND (part IN_LIST long OR part IN_LIST games))
      list(APPEND not_quick "${part}")
      continue()
    elseif(asked OR part STREQUAL "test")
      scfa_print("${part}:")
    elseif(full)
      scfa_print("${part}: runs, because --full runs every part")
    else()
      scfa_check_finder(finder "${part}")
      scfa_asks_for("${part}" asks ${finder})
    endif()
    if(asks)
      scfa_check_part("${part}")
    endif()
  endforeach()

  get_property(left_out GLOBAL PROPERTY SCFA_CHECK_LEFT_OUT)
  if(left_out)
    scfa_print("\nNot run here, GitHub will:${left_out}")
  endif()
  get_property(failed GLOBAL PROPERTY SCFA_CHECK_FAILED)
  if(failed)
    get_property(again GLOBAL PROPERTY SCFA_CHECK_AGAIN)
    list(REMOVE_DUPLICATES again)
    if(SCFA_CHECK_TEXT)
      list(APPEND again --body "${SCFA_CHECK_TEXT}")
    endif()
    scfa_command_line(again ${again})
    message("\nFailed:${failed}\nOnly these again: ${SCFA_COMMAND} check ${again}")
    scfa_exit(1)
  endif()
  if(quick AND NOT SCFA_DRY_RUN)
    list(JOIN not_quick ", " not_quick)
    scfa_print("\nWhat ran passed. --quick ran the tests that the plan names, in the dev build, and left out: \
${not_quick}, the tests for memory errors and races, and the recorded games. Before a push: ${SCFA_COMMAND} check")
  elseif(left_out AND NOT SCFA_DRY_RUN)
    scfa_print("\nWhat ran passed. The parts above did not run.")
  elseif(NOT SCFA_DRY_RUN)
    scfa_print("\nPassed. GitHub also builds for the other systems and plays the recorded games on them.")
  endif()
endfunction()
