# A server that accepts a connection and then says nothing would hold a download for good, and with it the lock of its
# entry in the shared cache, for which other checkouts wait. So each call to a server ends after a long silence. This is
# no limit on its duration: a slow one goes on for as long as anything arrives.
#
#   file(DOWNLOAD "${url}" ... INACTIVITY_TIMEOUT ${SCFA_SILENCE} STATUS status)
#   scfa_download_error(text "${status}")
#   execute_process(COMMAND git ${SCFA_GIT_SILENCE} fetch ...)
#
# tests/launch/ScriptRules.cpp fails when a call goes without it, and when anything else gets a limit.

# Engine addition: https://github.com/Draiget/scfa-re/issues/610
include_guard(GLOBAL)
cmake_policy(VERSION 3.25) # `cmake -P` has no project that says so, and functions keep the policies of their file

# In seconds. Only tests/launch/programs.cmake sets it to less.
if(NOT DEFINED SCFA_SILENCE)
  set(SCFA_SILENCE 300)
endif()
# Less than a byte in a second, over that time. For these calls only; nobody's configuration of git changes.
set(SCFA_GIT_SILENCE -c http.lowSpeedLimit=1 -c http.lowSpeedTime=${SCFA_SILENCE})

# Sets <out> to what went wrong, from the STATUS of file(DOWNLOAD).
function(scfa_download_error out status)
  list(GET status 0 number)
  list(GET status 1 text)
  if(number EQUAL 28) # curl's "Timeout was reached", and nothing here has another one
    set(text "the server sent nothing for ${SCFA_SILENCE} seconds")
  endif()
  set(${out} "${text}" PARENT_SCOPE)
endfunction()
