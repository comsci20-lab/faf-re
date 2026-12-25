# clean unused: deletes cached versions that no checkout uses
#
# Group:     Free space
# For:       Disk space, without making the next build slower: after a library
#            got a new version, or when a worktree is gone.
# Runs:      Every checkout notes in the shared cache what it uses. This command
#            shows the downloads, libraries and textures that no checkout on this
#            computer uses any more, each with its size, and deletes them.
#            Compiled code needs no command: ccache deletes what was used least
#            when it reaches its limit.
# Arguments: None. --dry-run shows all this and deletes nothing.
# Example:   scfa clean unused --dry-run
# Time:      Seconds.
# Results:   The list with the sizes, what stays and why, and the free space.
# Exit:      0 when all of it is gone, 1 when something stays.

include("${SCFA_ROOT}/cmake/launch/disk.cmake")

function(scfa_clean_unused)
  if(ARGC GREATER 0)
    scfa_refuse("clean unused" "clean unused takes no arguments, not ${ARGV0}.")
  endif()
  scfa_list_cache(unused)
  scfa_clean_listed()
endfunction()
