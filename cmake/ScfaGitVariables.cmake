# Takes out of the environment what a git that starts this process tells about its own repository. git finds the
# repository by the folder then, as our calls mean it.
#
# In a worktree of `git worktree add`, a hook, an alias and `git rebase --exec` get GIT_DIR. With it `git -C <folder>`
# works on the repository of that worktree, whatever the folder: the reset of a dependency would put the person's staged
# changes into a stash and fill the dependency with the files of this checkout.
#
# Include this in every script that starts git, before the first call. Every command of scfa-re has it from
# cmake/launch/scfa.cmake, for all programs that it starts.
# Guard: https://github.com/Draiget/scfa-re/blob/master/tests/launch/ScriptRules.cpp

# Engine addition: https://github.com/Draiget/scfa-re/issues/610

# What `git rev-parse --local-env-vars` lists, without GIT_CONFIG*: those are settings, also for a proxy or a sign-in.
foreach(name GIT_ALTERNATE_OBJECT_DIRECTORIES GIT_COMMON_DIR GIT_DIR GIT_GRAFT_FILE GIT_IMPLICIT_WORK_TREE GIT_INDEX_FILE
    GIT_INTERNAL_SUPER_PREFIX GIT_NO_REPLACE_OBJECTS GIT_OBJECT_DIRECTORY GIT_PREFIX GIT_REPLACE_REF_BASE
    GIT_SHALLOW_FILE GIT_WORK_TREE)
  unset(ENV{${name}})
endforeach()
