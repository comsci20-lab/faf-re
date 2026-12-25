# perf [game] [game options]: starts the game and shows where its time goes
#
# Group:     Make it faster
# For:       A game that is slow or stutters, before you change code to speed it
#            up, and after it.
# Runs:      What play does, with the system's sampler beside the game: it looks
#            at every thread, on Windows at the six busiest, many times a second
#            until the game ends, and slows the game down little. The build ends
#            before the game starts; do not run another one beside it.
# Arguments: The game's, as for play. A recorded game makes two runs comparable:
#            /replay <file> /exitattick <tick> plays it and quits there.
# Example:   scfa perf /windowed 1920 1080
# Time:      As play. Ends when the game does; then the report takes a moment.
# Results:   tmp/perf/<date and time>-<letters>.txt, one for each run; the last
#            lines name it. On macOS the calls of each thread as a tree and,
#            under "Sort by top of stack", the functions by the time they took;
#            on Linux only the functions, for all threads of one name together;
#            on Windows those of the main and of the sim thread, and the frames.
# Exit:      The game's own status, or that of the step that failed; 1 when the
#            game ended well and there is no report.

set(SCFA_NEEDS ${SCFA_PROFILER_NEEDS})

function(scfa_perf)
  scfa_read_words(it perf ${ARGV})
  scfa_build_of(profile perf "${it_HOW}")
  string(TIMESTAMP start "%Y-%m-%d_%H-%M-%S")
  string(RANDOM LENGTH 4 letters) # for two that start in the same second
  scfa_own_folder(tmp/perf)
  string(JOIN " " profiler ${SCFA_PROFILER} "tmp/perf/${start}-${letters}.txt")
  scfa_start_game("${profile}" "${SCFA_LAUNCHER}" "${profiler}" ${it_OPTIONS})
endfunction()
