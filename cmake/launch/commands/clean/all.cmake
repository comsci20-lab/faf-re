# clean all: deletes what `clean` and `clean cache` delete
#
# Group:     Free space
# For:       A start as on a new computer, or all the disk space.
# Runs:      First it shows what goes and how much space that frees, then it
#            deletes the builds, logs and temporary files of this checkout, and
#            what all checkouts on this computer share. What stays is the same as
#            with `clean` and `clean cache`: their texts name it.
# Arguments: None. --dry-run shows all this and deletes nothing.
# Example:   scfa clean all --dry-run
# Time:      Seconds. The next build takes as long as the first one.
# Results:   The list with the sizes, what stays and why, and the free space.
# Exit:      0 when all of it is gone, 1 when something stays.

include("${SCFA_ROOT}/cmake/launch/change.cmake")
include("${SCFA_ROOT}/cmake/launch/disk.cmake")

function(scfa_clean_all)
  if(ARGC GREATER 0)
    scfa_refuse("clean all" "clean all takes no arguments, not ${ARGV0}.")
  endif()
  scfa_list_checkout()
  scfa_list_cache(all)
  scfa_list_compiled()
  scfa_clean_listed()
endfunction()
