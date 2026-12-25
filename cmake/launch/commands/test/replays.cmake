# test dev|release|debug replays [set|id... [stretch]]: plays recorded games, comparing each beat's checksum
#
# Group:     Look for faults
# For:       A change to the simulation, a container, the network code or the
#            replay code, before its pull request. A game in which this build
#            differs from the players' own machines would desync.
# Runs:      The build of headless, the game without a window. Then the tools of
#            tools/parity-data: they choose the replays, get the game's files
#            from your Forged Alliance and the rest from FAF, play one replay
#            for each hardware thread at a time, and write the report. Forged
#            Alliance is found as by `play`; where FAF's own data is missing,
#            SCFA_FA_PATH names its folder. The tools run with your python3.
#            One that cannot unpack zstd gets the package that can, in
#            tmp/python of this checkout.
# Arguments: dev         the player of the games is optimized, without
#                        optimization across files and without the recorded
#                        profile: while you work
#            release     the player of the games is optimized, as the released
#                        game: what a change has to pass
#            debug       not optimized, so slow. A game that is equal in one
#                        and differs in the other shows a fault that depends
#                        on how the engine is compiled
#            Behind it:
#            core        a few games that differ in length, players and maps;
#                        the default
#            extended    core and more games
#            <id>...     only these replays of extended
#            Behind them a stretch, to look for a fault. It is a search and no
#            proof: only a whole game shows that a build computes the same.
#            --from <point> --to <point>        both are played, and differ
#            --from <point> --for <length>      so much further
#            --to <point> --for <length>        so much before the point
#            --from <point>                     to the end of the game
#            --to <point>                       from the start of the game
#            --around <point>                   100 beats on each side
#            --around <point> --for <length>    half of it on each side
#            A plain number is always beats, never seconds: 1325. A beat is a
#            tick, 0.1 s of game time. Or a time: 2:12, 2:12.5, 1:02:12.5,
#            132.5s, 2m12.5s. Players record a checksum every 50 beats, so the
#            game is played until the first one behind the end. When it
#            starts more than 100 beats before the stretch, the game is saved
#            there, and later runs start from that point. A point is good only
#            for the program that made it. What a run writes for its points, and
#            what the shared cache keeps of them, is a share of the free disk,
#            and the cache keeps only so many; the oldest go first. The
#            environment variables SCFA_POINTS_SHARE and SCFA_POINTS_KEPT set
#            both: cmake/settings/points.cmake. The last lines say what a run
#            took, or why it saved none. `clean unused` and `clean cache`
#            delete points.
# Example:   scfa test release replays core
#            scfa test debug replays 28257003 --around 2:12
# Time:      The build, then at least as long as the longest game. A line every
#            half a minute shows how far each game is. The first run also downloads.
# Results:   In tmp/replays/dev, release or debug: report/report.md, results/results.jsonl, and the log
#            of each replay that failed in results/logs. Those of a
#            stretch are in its folder stretch: stretch.jsonl and logs. The
#            downloads stay in tmp/replays for the next run.
# Exit:      0 when every replay was compared and none failed that is not known
#            to fail; else not 0, and the last lines say how to repeat only the
#            others.

set(SCFA_NEEDS python3)

include("${SCFA_ROOT}/cmake/launch/replays.cmake")

function(scfa_test_replays kind)
  scfa_build_of(profile play "${kind}")
  set(words ${ARGN})
  scfa_read_stretch("test replays" first last games ${words})
  set(set core)
  set(ids "")
  if(games MATCHES "^(core|extended)$")
    set(set "${games}")
  elseif(NOT games STREQUAL "")
    set(set extended)
    set(ids ${games})
    foreach(id IN LISTS ids)
      if(NOT id MATCHES "^[0-9]+$")
        scfa_refuse("test replays" "test replays takes core, extended or the numbers of replays, not ${id}.")
      endif()
    endforeach()
    list(REMOVE_DUPLICATES ids)
  endif()
  if(NOT first STREQUAL "")
    scfa_stretch_text(text "${first}" "${last}")
    scfa_note("Looking at ${text}")
  endif()
  scfa_read_points_settings("test replays")
  scfa_replays_need(forged_alliance version)
  if(NOT first STREQUAL "")
    scfa_stretch_fits("test replays" "${set}" "${ids}" "${version}" "${first}" "${last}")
  endif()
  scfa_build_target("${profile}" headless)
  scfa_build_folder("${profile}" folder)
  scfa_jobs(replays slots)
  scfa_play_replays("${kind}" "${set}" "${ids}" ${slots} "${folder}/${SCFA_HEADLESS}" "" "${forged_alliance}" "${version}"
    "test ${kind} replays" ${first} ${last})
endfunction()
