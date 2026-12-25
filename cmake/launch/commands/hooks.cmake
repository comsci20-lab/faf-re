# hooks [install|uninstall]: has git check a change before it pushes, when you ask for that
#
# Group:     Change the engine
# For:       Hearing before a push, and not an hour later from GitHub, that a
#            test your change reaches fails. It is local help and no proof:
#            GitHub runs its checks whatever a hook said, and a merge needs
#            those.
# Runs:      Without a word it says whether the hook is there and what it does.
#            `install` writes one file, pre-push, into the folder that git
#            reads hooks from, also when core.hooksPath names another one than
#            .git/hooks. A pre-push hook that is not ours stays as it is: the
#            command then prints the line to add to it. `uninstall` deletes
#            the file that `install` wrote, and no other.
#            The hook reads each branch that git is about to push. For the
#            commit that this folder holds, with nothing uncommitted, it runs
#            `check --quick`, and a failure stops the push. For any other
#            commit it prints `check --plan` of it and stops nothing: it would
#            have to change your files to test it, and it never does. It
#            stashes, resets and checks out nothing.
# Arguments: install    writes the hook
#            uninstall  deletes it
#            SCFA_HOOKS=off in the environment lets one push pass without it.
# Example:   scfa hooks install
# Time:      Seconds; then, at each push, as long as `check --quick`.
# Results:   The name of the file it wrote or deleted.
# Exit:      0; 1 when another hook is in the way, and at a push when
#            `check --quick` failed.

include("${SCFA_ROOT}/cmake/launch/plan.cmake")

set(SCFA_HOOK_MARK "# Made by `scfa hooks install` for git's pre-push, and deleted by `scfa hooks uninstall`.")

# Sets <out> to the hook's text. It hands each branch that git names to the command, which decides; in a commit before
# the command, or in another repository that shares the folder of hooks, it does nothing.
function(scfa_hook_text out)
  set(${out} "#!/bin/sh
${SCFA_HOOK_MARK}
# Local help before a push, no proof for a merge. One push without it: SCFA_HOOKS=off git push
[ \"$SCFA_HOOKS\" = off ] && exit 0
root=$(git rev-parse --show-toplevel 2> /dev/null) || exit 0
[ -f \"$root/cmake/launch/commands/hooks.cmake\" ] || exit 0
if ! command -v cmake > /dev/null; then
  echo \"scfa hooks: no cmake on the PATH, so nothing was checked before this push\" >&2
  exit 0
fi
while read -r local_ref local_commit remote_ref remote_commit; do
  set -- \"$@\" \"$local_ref,$local_commit,$remote_ref,$remote_commit\"
done
export SCFA_INSIDE=1 # git started it, no person: no hint about `scfa path`
exec cmake -P \"$root/cmake/launch/scfa.cmake\" -- hooks pre-push \"$@\" < /dev/null
" PARENT_SCOPE)
endfunction()

# Sets <out> to the file of the pre-push hook in the folder that git reads hooks from.
function(scfa_hook_file out)
  scfa_git(folder "" rev-parse --git-path hooks)
  cmake_path(ABSOLUTE_PATH folder BASE_DIRECTORY "${SCFA_ROOT}" NORMALIZE)
  set(${out} "${folder}/pre-push" PARENT_SCOPE)
endfunction()

# Sets <out> to `ours` when the file is the hook of `install`, `other` for another hook, `none` without one.
function(scfa_hook_state out file)
  set(${out} none PARENT_SCOPE)
  if(EXISTS "${file}")
    set(${out} other PARENT_SCOPE)
    file(READ "${file}" start LIMIT 400)
    string(FIND "${start}" "\n${SCFA_HOOK_MARK}\n" at)
    if(at GREATER 0)
      set(${out} ours PARENT_SCOPE)
    endif()
  endif()
endfunction()

function(scfa_hooks_install)
  scfa_hook_file(file)
  scfa_hook_state(state "${file}")
  if(state STREQUAL "other")
    message("${file} is a hook of yours, and stays as it is. To have it run this one too, add to it:\n\
  while read -r a b c d; do set -- \"$@\" \"$a,$b,$c,$d\"; done\n\
  \"$(git rev-parse --show-toplevel)/scfa\" hooks pre-push \"$@\" < /dev/null || exit 1")
    scfa_exit(1)
  endif()
  scfa_hook_text(text)
  scfa_print("> write ${file}")
  if(NOT SCFA_DRY_RUN)
    get_filename_component(folder "${file}" DIRECTORY)
    file(MAKE_DIRECTORY "${folder}")
    file(WRITE "${file}" "${text}")
    file(CHMOD "${file}" PERMISSIONS OWNER_READ OWNER_WRITE OWNER_EXECUTE GROUP_READ GROUP_EXECUTE WORLD_READ
      WORLD_EXECUTE)
    scfa_print("git runs it before each push: `${SCFA_COMMAND} check --quick` for the commit that this folder holds. \
It is no proof for a merge. `${SCFA_COMMAND_ALONE} hooks uninstall` deletes it; SCFA_HOOKS=off lets one push pass.")
  endif()
endfunction()

function(scfa_hooks_uninstall)
  scfa_hook_file(file)
  scfa_hook_state(state "${file}")
  if(state STREQUAL "other")
    scfa_print("${file} is a hook of yours and no file of `hooks install`, so it stays.")
  elseif(state STREQUAL "none")
    scfa_print("There is no hook at ${file}.")
  else()
    scfa_print("> delete ${file}")
    if(NOT SCFA_DRY_RUN)
      # The helper deletes only a file whose first lines say that a command of ours made it.
      get_filename_component(folder "${file}" DIRECTORY)
      scfa_delete(kept "${folder}" "${file}")
      if(kept)
        message("${kept}")
        scfa_exit(1)
      endif()
    endif()
  endif()
endfunction()

# What git is about to push: for each branch "<local ref>,<its commit>,<remote ref>,<the commit there>". Each is read.
function(scfa_hooks_pre_push)
  scfa_git(here "" rev-parse HEAD)
  scfa_git(uncommitted "" status --porcelain --untracked-files=no)
  # A new source that nobody added to git is in the files here and not in the push. Notes at the top do not count.
  scfa_git(forgotten "" ls-files --others --exclude-standard -- src tests cmake tools data)
  string(APPEND uncommitted "${forgotten}")
  set(run OFF)
  set(seen "")
  foreach(record IN LISTS ARGN)
    scfa_unpack(record "${record}")
    string(REPLACE "," ";" fields "${record}")
    list(LENGTH fields count)
    if(NOT count EQUAL 4)
      continue() # the name of the remote and its address, which git puts in front
    endif()
    list(GET fields 0 branch)
    list(GET fields 1 commit)
    if(commit MATCHES "^0+$")
      scfa_print("${branch}: is deleted there, so there is nothing to check")
      continue()
    elseif(commit IN_LIST seen)
      continue()
    endif()
    list(APPEND seen "${commit}")
    if(commit STREQUAL here AND uncommitted STREQUAL "")
      set(run ON)
      continue()
    endif()
    set(why "it is not the commit that this folder holds")
    if(commit STREQUAL here)
      set(why "this folder has changes that are not committed, which the push does not have")
    endif()
    scfa_print("${branch}: only the plan, and no test, because ${why}:")
    scfa_upstream_master(master)
    execute_process(COMMAND git merge-base "${master}" "${commit}" WORKING_DIRECTORY "${SCFA_ROOT}"
      RESULT_VARIABLE status OUTPUT_VARIABLE base OUTPUT_STRIP_TRAILING_WHITESPACE ERROR_QUIET)
    if(NOT status EQUAL 0)
      scfa_print("  upstream's master is not in this checkout, so nothing says where the change starts")
      continue()
    endif()
    scfa_try(status cmake -P cmake/launch/scfa.cmake -- check --plan --base "${base}" --head "${commit}")
  endforeach()
  if(run)
    scfa_git(untracked "" ls-files --others --exclude-standard)
    if(NOT untracked STREQUAL "")
      string(REGEX MATCHALL "[^\n]+" untracked "${untracked}")
      list(LENGTH untracked count)
      scfa_print("Files here that are not in git: ${count}. The check has them, and the push has not.")
    endif()
    # No limit on its time, as for every command: Ctrl+C ends the check and the push with it, and SCFA_HOOKS=off
    # pushes without one.
    scfa_try(status cmake -P cmake/launch/scfa.cmake -- check --quick)
    if(NOT status EQUAL 0)
      message("\nThe push stops here. Once without the hook: SCFA_HOOKS=off git push")
      scfa_exit(1)
    endif()
  endif()
endfunction()

function(scfa_hooks)
  if(ARGC EQUAL 0)
    scfa_hook_file(file)
    scfa_hook_state(state "${file}")
    if(state STREQUAL "ours")
      scfa_print("Installed: ${file}. Before each push it runs `${SCFA_COMMAND} check --quick` for the commit that \
this folder holds, and prints the plan of any other. To delete it: ${SCFA_COMMAND_ALONE} hooks uninstall")
    elseif(state STREQUAL "other")
      scfa_print("Not installed. ${file} is a hook of yours; `${SCFA_COMMAND_ALONE} hooks install` says how it can run \
this one too.")
    else()
      scfa_print("Not installed. `${SCFA_COMMAND_ALONE} hooks install` has git run `${SCFA_COMMAND} check --quick` before \
each push; it is local help and no proof for a merge.")
    endif()
  elseif(ARGC EQUAL 1 AND ARGV0 STREQUAL "install")
    scfa_hooks_install()
  elseif(ARGC EQUAL 1 AND ARGV0 STREQUAL "uninstall")
    scfa_hooks_uninstall()
  elseif(ARGV0 STREQUAL "pre-push") # from the hook
    list(POP_FRONT ARGV)
    scfa_hooks_pre_push(${ARGV})
  else()
    string(JOIN " " arguments ${ARGV})
    scfa_refuse(hooks "hooks takes install, uninstall or nothing, not ${arguments}.")
  endif()
endfunction()
