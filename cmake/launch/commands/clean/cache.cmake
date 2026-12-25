# clean cache: empties the cache that all your checkouts share
#
# Group:     Free space
# For:       Disk space, or a cache whose content is in doubt.
# Runs:      First it shows what goes and how much space that frees, then it
#            deletes the downloads, the libraries and textures built from them,
#            and this project's compiled code in ccache. Every checkout stays as
#            it is, and so does what ccache keeps for other projects. An entry
#            that a build uses right now stays too.
# Arguments: None. --dry-run shows all this and deletes nothing.
# Example:   scfa clean cache --dry-run
# Time:      Seconds. The next build in a new folder downloads and builds
#            everything again.
# Results:   The list with the sizes, what stays and why, and the free space. A
#            download that a checkout has too takes its space until that is gone.
#            Where the cache is: scfa health
# Exit:      0 when all of it is gone, 1 when something stays.

include("${SCFA_ROOT}/cmake/launch/disk.cmake")

function(scfa_clean_cache)
  if(ARGC GREATER 0)
    scfa_refuse("clean cache" "clean cache takes no arguments, not ${ARGV0}.")
  endif()
  scfa_list_cache(all)
  scfa_list_compiled()
  if(DEFINED SCFA_WSL_BUILD AND EXISTS "${SCFA_ROOT}/${SCFA_WSL_BUILD}")
    scfa_print("The Linux in WSL has a shared cache of its own, which stays. To see it, in this folder: \
wsl ./scfa clean cache --dry-run")
  endif()
  scfa_clean_listed()
endfunction()
