# clean all: deletes what `clean` and `clean unused` delete
#
# Group:     Free space
# For:       All the disk space that no checkout needs.
# Runs:      First it shows what goes and how much space that frees, then it
#            deletes the builds, logs and temporary files of this checkout, and
#            the cached versions that no checkout on this computer uses any
#            more. What the next build takes from the shared cache stays; to
#            empty that: scfa help clean cache
# Arguments: None. --dry-run shows all this and deletes nothing.
# Example:   scfa clean all --dry-run
# Time:      Seconds. The next build takes what it can from the shared cache.
# Results:   The list with the sizes, what stays and why, and the free space.
# Exit:      0 when all of it is gone, 1 when something stays.

include("${SCFA_ROOT}/cmake/launch/change.cmake")
include("${SCFA_ROOT}/cmake/launch/disk.cmake")

function(scfa_clean_all)
  if(ARGC GREATER 0)
    scfa_refuse("clean all" "clean all takes no arguments, not ${ARGV0}.")
  endif()
  scfa_list_checkout()
  scfa_list_cache(unused)
  scfa_clean_listed()
endfunction()
