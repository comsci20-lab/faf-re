# play dev|release|debug [game] [--processor <row>] [game options]: builds the game and starts it on FAF's files
#
# Group:     Play
# For:       Playing this checkout's engine, or trying a change in the game.
# Runs:      The search for the game's files (Forged Alliance, FAF's data folder
#            and the vault), the build of the game and of the server that it
#            starts for games on your own computer, and the game.
# Arguments: dev      for daily work, to try a change: optimized, without
#                     optimization across files and without the recorded
#                     profile. Not to judge the speed
#            release  optimized, as players get the game: to play, and to
#                     judge the speed
#            debug    not optimized, so slow: to look for a fault. `debug`
#                     starts the same build in a debugger
#            Behind it the game's. This command adds only what finds the game's files and
#            names the log, no option for the simulation, the network or speed:
#            the game's defaults are the set to play with. Which options are
#            safe with other players, and when to add one:
#            docs/reference/SWITCHES.md, "Options in a network game".
#            --processor <row>, only with release, builds for a row of
#            cmake/settings/processors.cmake, to try one that recorded games
#            have not proved; without it the build takes the highest proved one
#            that this computer has. `any` is the one that starts everywhere.
#            A file's path starts at the checkout's folder, or is complete.
#            Folders in unusual places: the environment variables SCFA_FA_PATH,
#            SCFA_DATA_DIR and SCFA_VAULT_PATH; on Windows only SCFA_DATA_DIR,
#            because FAF's client names the others in its fa_path.lua.
# Example:   scfa play release /windowed 1920 1080
# Time:      Long in a new folder, where everything is built first; later only
#            what changed. Ends when the game does.
# Results:   In build/<os>-<arch>-play, -dev or -debug: the programs of the game and its server,
#            a log for each game, logs/<time of its start>.sclog, and after a
#            crash scfa_crash_latest.txt. The last lines name the files of this game.
# Exit:      The game's own status, or that of the step that failed.

function(scfa_play)
  scfa_read_words(it play ${ARGV})
  scfa_build_of(profile play "${it_HOW}")
  set(options ${it_OPTIONS})
  set(two ${options} "" "")
  list(GET two 0 first)
  list(GET two 1 row)
  if(first STREQUAL "--processor")
    if(NOT it_HOW STREQUAL "release")
      scfa_refuse_words("--processor is for `play release` only." play release "${it_SYSTEM}" game)
    endif()
    scfa_profile_place(system arch _)
    scfa_processors(rows "${system}" "${arch}")
    set(SCFA_PLAY_PROCESSOR "${row}") # scfa_configure reads it
    if(SCFA_PLAY_PROCESSOR STREQUAL "any")
      list(GET rows 0 SCFA_PLAY_PROCESSOR)
    elseif(NOT SCFA_PLAY_PROCESSOR IN_LIST rows)
      list(JOIN rows ", " rows)
      scfa_refuse(play "There is no processor \"${row}\" for ${system} ${arch}, but any, ${rows}.")
    endif()
    list(REMOVE_AT options 0 1)
  endif()
  scfa_start_game("${profile}" "${SCFA_LAUNCHER}" "" ${options})
endfunction()
