# Which builds need the check of the math functions that the simulation calls (tests/linux/LibmGate.py).
#
# GUARDED(sim-parity): every build but a Debug one and one that records a profile stops when its
#   simulation calls the system's sin, cos and the like.
#   Why: they are not the same on every system, so the players would leave each other's game.
#   Evidence: https://github.com/Draiget/scfa-re/issues/850
#   Guard: Programs.OnlyABuildNobodyPlaysGoesWithoutTheMathCheck and EffectRules.TheSettingsAreTriedAtEachConfigure in
#     https://github.com/Draiget/scfa-re/tree/master/tests/launch
#   To change it: show what else finds such a call before the game is played.

# Lets each program of <...> be built only after the target <check>. Not in a Debug build: without optimization each
# small inline helper stays a function, and the check finds the call in moho::math::Sin and no longer in the function
# that its list names. The helpers do not go into the list: a new call through one of them would pass in every build.
#
# Nor in a build that counts for a profile (`scfa profile`): the counters keep each inline function that
# nothing calls any more, and the check finds the calls in those. That program only plays recorded games, each compared
# beat by beat, and the game that is built with the profile is checked. Only the mode RECORD goes without: a game to play
# in which somebody turns the counters on is checked, and its build stops.
function(scfa_need_math_check check)
  if("${CMAKE_BUILD_TYPE}" STREQUAL "Debug")
    message(STATUS
      "Debug build: the simulation's math calls are not checked. Use it to find faults, not to play with others")
    return()
  endif()
  if(SCFA_PGO_GENERATE AND "${SCFA_MODE}" STREQUAL "RECORD")
    message(STATUS "A build that records a profile: the simulation's math calls are not checked. It is not for playing")
    return()
  endif()
  foreach(program IN LISTS ARGN)
    add_dependencies(${program} ${check})
  endforeach()
endfunction()
