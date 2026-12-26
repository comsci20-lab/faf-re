# clean cache: empties the cache that all your checkouts share, or a part of it
#
# Group:     Free space
# For:       Disk space, or a cache whose content is in doubt. For room alone
#            `clean unused` is enough: it slows down no build.
# Runs:      It shows what would go, how much space that frees and what it costs
#            to fill it again, and deletes nothing yet. The line that deletes it
#            stands below the list: it repeats the size, so that nobody empties
#            the cache of all checkouts by habit, and no script does. After a
#            double click it waits for Return instead. Every checkout stays as
#            it is, and so does what ccache keeps for other projects. An entry
#            that a build uses right now stays too.
# Arguments: part...   only these: objects, this project's compiled code in
#                      ccache; linker, what the linker keeps; libraries, with
#                      textures and answers of the compiler; downloads; points,
#                      from which recorded games go on; profiles, recorded on
#                      this computer. Without a part all of them but the
#                      profiles, which take hours to record again.
#            --delete <size>, as the last list showed it, deletes. When the
#                      size is another one by now, it shows the new list.
#            --dry-run shows all this and names no line that deletes.
# Example:   scfa clean cache linker
# Time:      Seconds. The next build in a new folder downloads and builds
#            again what is gone.
# Results:   The list with the sizes, what stays and why, and the free space. A
#            download that a checkout has too takes its space until that is gone.
#            Where the cache is: scfa health
# Exit:      0 when all of it is gone, when nothing was there and with
#            --dry-run, 1 when something stays, 2 when it only showed the list
#            or an argument is wrong.

include("${SCFA_ROOT}/cmake/launch/disk.cmake")

function(scfa_clean_cache)
  set(known objects linker libraries downloads points profiles)
  set(parts "")
  set(given "")
  set(arguments "${ARGN}")
  while(NOT "${arguments}" STREQUAL "")
    list(POP_FRONT arguments argument)
    if(argument STREQUAL "--delete")
      list(POP_FRONT arguments given)
      scfa_unpack(given "${given}")
      if("${given}" STREQUAL "")
        scfa_refuse("clean cache" "--delete needs the size that `clean cache` showed.")
      endif()
    elseif(argument IN_LIST known)
      list(APPEND parts "${argument}")
    else()
      list(JOIN known ", " text)
      scfa_refuse("clean cache" "clean cache knows no ${argument}. The parts of the cache: ${text}.")
    endif()
  endwhile()
  list(REMOVE_DUPLICATES parts)
  set(line clean cache ${parts})
  if(NOT parts)
    set(parts ${known})
    list(REMOVE_ITEM parts profiles)
  endif()

  set(entries ${parts})
  list(REMOVE_ITEM entries objects)
  if(entries)
    scfa_list_cache(all ${entries})
  endif()
  if("objects" IN_LIST parts)
    scfa_list_compiled()
  endif()
  if(DEFINED SCFA_WSL_BUILD AND EXISTS "${SCFA_ROOT}/${SCFA_WSL_BUILD}")
    scfa_print("The Linux in WSL has a shared cache of its own, which stays. To see it, in this folder: \
wsl ./scfa clean cache --dry-run")
  endif()
  set(price "")
  if(NOT parts STREQUAL "profiles")
    set(price "All checkouts on this computer share this: their next builds download and compile again what is gone.")
  endif()
  if("profiles" IN_LIST parts)
    string(APPEND price " A profile comes back only when `${SCFA_COMMAND} profile` records it anew.")
  endif()
  string(STRIP "${price}" price)
  scfa_only_on_purpose("${price}" "${given}" ${line})
  scfa_clean_listed()
endfunction()
