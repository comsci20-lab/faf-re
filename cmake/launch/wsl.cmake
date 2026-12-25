# What Windows cannot do, and the Linux inside it can: Windows Subsystem for Linux, WSL. A command that the system's file
# names in SCFA_IN_WSL_<command> hands itself over to `./scfa` of the same checkout there. All that it does is then
# Linux's: its build, its presets, its rules. Only what is asked here before, and the line that hands over, are Windows'.
#
# WSL is the person's. It ends by itself: a distribution 15 seconds after the last program of Windows that uses it, and
# its machine 60 seconds after the last distribution, unless .wslconfig says otherwise
# (https://learn.microsoft.com/windows/wsl/wsl-config). So nothing here switches it off, sets anything in it or installs
# into it. What we started there and is left over is ended by our mark (cmake/launch/systems/wsl-programs.sh).
include_guard(GLOBAL)

# The mark of this checkout, with which that of each run begins.
# Only the letter of the disk loses its case: Windows can have Repo beside repo.
file(REAL_PATH "${SCFA_ROOT}" SCFA_WSL_MARK)
string(SUBSTRING "${SCFA_WSL_MARK}" 0 1 _scfa_disk)
string(TOLOWER "${_scfa_disk}" _scfa_disk)
string(REGEX REPLACE "^." "${_scfa_disk}" SCFA_WSL_MARK "${SCFA_WSL_MARK}")
string(SHA256 SCFA_WSL_MARK "${SCFA_WSL_MARK}")
string(SUBSTRING "${SCFA_WSL_MARK}" 0 12 SCFA_WSL_MARK)

# Sets <out> to the start of a command line that runs a program in the default distribution, in this checkout. Without a
# shell in between, so that a word arrives as it was typed.
function(scfa_wsl out)
  file(TO_NATIVE_PATH "${SCFA_ROOT}" root)
  set(${out} wsl.exe --cd "${root}" --exec ${ARGN} PARENT_SCOPE)
endfunction()

# Asks WSL, and sets <out> to why it cannot take a command, with what to do, or to "". Sets <root> to the path of the
# checkout there. It starts nothing that changes anything.
function(scfa_wsl_lacks out root)
  set(${root} "" PARENT_SCOPE)
  if("${SCFA_ROOT}" MATCHES "[][;]")
    set(${out} "the path of the checkout has a character that CMake cannot hand on: one of [ ] ;" PARENT_SCOPE)
    return()
  endif()
  # Else wsl.exe writes what it says itself in UTF-16.
  set(ENV{WSL_UTF8} 1)

  scfa_wsl(command uname -r)
  execute_process(COMMAND ${command} RESULT_VARIABLE status OUTPUT_VARIABLE kernel OUTPUT_STRIP_TRAILING_WHITESPACE
    ERROR_QUIET)
  if(NOT status MATCHES "^-?[0-9]+$")
    set(${out} "it needs WSL, which is not installed. As administrator: wsl --install -d ${SCFA_WSL_SYSTEM}, then \
restart Windows"
      PARENT_SCOPE)
    return()
  elseif(NOT status EQUAL 0)
    set(${out} "it needs WSL with a Linux in it. `wsl --install -d ${SCFA_WSL_SYSTEM}` installs one, `wsl --list --verbose` \
shows what is there, and `wsl --set-default <name>` chooses" PARENT_SCOPE)
    return()
  elseif(kernel MATCHES "-Microsoft$") # that of WSL 2 ends with -microsoft-standard-WSL2
    set(${out} "it needs WSL 2, and the default Linux runs in WSL 1, which has no kernel of Linux. `wsl --list \
--verbose` names it, and `wsl --set-version <name> 2` changes it" PARENT_SCOPE)
    return()
  endif()

  scfa_wsl(command pwd)
  execute_process(COMMAND ${command} OUTPUT_VARIABLE there OUTPUT_STRIP_TRAILING_WHITESPACE ERROR_QUIET)
  scfa_wsl_git(git "${there}")
  scfa_wsl(command env ${git} SCFA_INSIDE=1 sh ./scfa health)
  execute_process(COMMAND ${command} RESULT_VARIABLE status OUTPUT_VARIABLE health ERROR_VARIABLE health)
  if(NOT status EQUAL 0)
    string(REPLACE ";" "," health "${health}")
    string(REGEX MATCHALL "  ERROR: [^\n]*(\n      [^\n]*)*" errors "${health}")
    if(NOT errors) # `./scfa` itself did not come so far
      string(STRIP "${health}" errors)
    endif()
    list(JOIN errors "\n" errors)
    set(cure "In this folder: wsl sudo bash ${SCFA_WSL_TOOLCHAIN}")
    scfa_wsl(command cat /etc/os-release)
    execute_process(COMMAND ${command} OUTPUT_VARIABLE system ERROR_QUIET)
    string(REGEX MATCH "\nID=\"?([a-z]+)" _ "\n${system}")
    set(name "${CMAKE_MATCH_1}")
    string(REGEX MATCH "\nVERSION_ID=\"?([0-9.]+)" _ "\n${system}")
    string(TOLOWER "${SCFA_WSL_SYSTEM}" wanted)
    if(NOT "${name}-${CMAKE_MATCH_1}" STREQUAL wanted) # the script refuses every other one
      set(cure "Our tools are for ${SCFA_WSL_SYSTEM}, and the default Linux here is ${name} ${CMAKE_MATCH_1}. \
`wsl --install -d ${SCFA_WSL_SYSTEM}` installs it beside yours, and `wsl --set-default ${SCFA_WSL_SYSTEM}` chooses it")
    endif()
    set(${out} "the Linux in WSL lacks what a build needs:\n${errors}\n${cure}\nTo see all of it, in this folder: \
wsl ./scfa health" PARENT_SCOPE)
    return()
  endif()
  scfa_wsl(command env ${git} git rev-parse --git-dir)
  execute_process(COMMAND ${command} RESULT_VARIABLE status OUTPUT_QUIET ERROR_VARIABLE why)
  if(NOT status EQUAL 0)
    string(STRIP "${why}" why)
    set(${out} "git in WSL cannot read this checkout: ${why}\nOne made by `git worktree add` on Windows names its repository by \
a path that Linux does not know: use the first checkout, or clone the repository inside WSL" PARENT_SCOPE)
    return()
  endif()
  set(${root} "${there}" PARENT_SCOPE)
  set(${out} "" PARENT_SCOPE)
endfunction()

# Sets <out> to the variables with which git there reads the checkout <there> although Windows' disks give its files
# another owner. They hold for this one command: no setting of the person's is changed.
function(scfa_wsl_git out there)
  set(${out} GIT_CONFIG_COUNT=1 GIT_CONFIG_KEY_0=safe.directory "GIT_CONFIG_VALUE_0=${there}" PARENT_SCOPE)
endfunction()

# Ends the programs of ours that are left over in WSL, and says which after <why>. Sets <still_there> to those that could
# not be ended. The mark is that of this checkout, so only whoever has the lock of the build in WSL may call it.
function(scfa_wsl_end_rest still_there why)
  scfa_wsl(command sh cmake/launch/systems/wsl-programs.sh "${SCFA_WSL_MARK}-")
  execute_process(COMMAND ${command} RESULT_VARIABLE status OUTPUT_VARIABLE ended OUTPUT_STRIP_TRAILING_WHITESPACE
    ERROR_VARIABLE left ERROR_STRIP_TRAILING_WHITESPACE)
  string(REPLACE "\n" ", " ended "${ended}")
  if(ended)
    scfa_print("${why}, and ended: ${ended}")
  endif()
  string(REPLACE "\n" ", " left "${left}")
  if(status EQUAL 0)
    set(left "")
  else()
    if(NOT left)
      set(left "a program that WSL does not name")
    endif()
    scfa_print("${why}, and still there: ${left}")
  endif()
  set(${still_there} "${left}" PARENT_SCOPE)
endfunction()

# Sets <holder> to who uses the build <folder> of WSL from Windows, or to "" and takes its lock: until this command ends
# no other one starts there. The lock has a name of its own, because Linux cannot see one of Windows.
function(scfa_wsl_claim holder folder)
  set(who "")
  if("${folder}" STREQUAL "${SCFA_WSL_BUILD}")
    scfa_lock_file(lock "${folder}.wsl")
    scfa_claim(who "${lock}")
  endif()
  set(${holder} "${who}" PARENT_SCOPE)
endfunction()

# Sets <out> to a program in WSL that works in <folder>, a path below the checkout, or to "": what Linux itself asks
# before it deletes a build. When the default distribution does not run nobody works there, and it is not started for the
# question. Docker's, or another, may run beside it.
function(scfa_wsl_program_in folder out)
  set(${out} "" PARENT_SCOPE)
  set(ENV{WSL_UTF8} 1)
  # With --quiet a list has only names, the default one first, and is empty when there is none.
  execute_process(COMMAND wsl.exe --list --quiet RESULT_VARIABLE all OUTPUT_VARIABLE default ERROR_QUIET)
  execute_process(COMMAND wsl.exe --list --running --quiet RESULT_VARIABLE some OUTPUT_VARIABLE running ERROR_QUIET)
  if("${all},${some}" MATCHES "^-?[0-9]+,-?[0-9]+$" AND NOT "${all},${some}" STREQUAL "0,0")
    # It does not answer, or it was removed and only Windows' own wsl.exe is left, which says how to install it. No Linux
    # runs without the service, https://learn.microsoft.com/windows/wsl/wsl-config at vmIdleTimeout: 1060 means that
    # there is none, and the state 1 that it is stopped.
    foreach(service IN ITEMS WSLService LxssManager)
      execute_process(COMMAND sc.exe query ${service} RESULT_VARIABLE status OUTPUT_VARIABLE text ERROR_QUIET)
      if(NOT status EQUAL 1060 AND NOT (status EQUAL 0 AND text MATCHES ": +1 +[A-Z]"))
        set(${out} "a program that nobody can name, as WSL does not answer" PARENT_SCOPE)
        return()
      endif()
    endforeach()
    return()
  endif()
  string(REGEX REPLACE "[\r\n].*" "" default "${default}")
  string(REGEX REPLACE "[\r\n]+" ";" running "${running}")
  if(NOT default OR NOT default IN_LIST running)
    return()
  endif()
  # As root, who sees the programs of every user. It needs no password there, and this only looks.
  scfa_wsl(command sh -c "exec sh ${SCFA_WSL_ASKS} \"$(pwd -P)/$1\"" - "${folder}")
  list(INSERT command 1 --user root)
  execute_process(COMMAND ${command} RESULT_VARIABLE status OUTPUT_VARIABLE program OUTPUT_STRIP_TRAILING_WHITESPACE
    ERROR_QUIET)
  if(NOT status EQUAL 0)
    set(program "a program that WSL does not name")
  elseif(program)
    string(APPEND program " in WSL")
  endif()
  set(${out} "${program}" PARENT_SCOPE)
endfunction()

# Runs the command <...> of scfa in WSL and ends as it ended. What it needs is asked first; without it nothing starts.
function(scfa_in_wsl)
  scfa_print("In WSL, so with the build of Linux: this finds races in the code that the systems share, and none in what \
only Windows compiles.")
  set(there "<this checkout>")
  if(NOT SCFA_DRY_RUN)
    scfa_wsl_lacks(lacks there)
    if(lacks)
      message("${SCFA_COMMAND_LINE} did not run: ${lacks}")
      scfa_exit(1)
    endif()
    if(there MATCHES "^/mnt/")
      scfa_print("Linux reads this checkout from a disk of Windows, which is slow. A clone inside WSL, used from there, is faster.")
    endif()
    # The locks of the two systems do not see each other. This one keeps `clean` on Windows from the folder.
    scfa_lock("${SCFA_WSL_BUILD}.wsl")
    # The command of an earlier run is gone, or it had the lock.
    scfa_wsl_end_rest(rest "Left in WSL by an earlier run that was cut off")
    if(rest)
      message("${SCFA_COMMAND_LINE} did not run: these programs work in the same build folder")
      scfa_exit(1)
    endif()
  endif()
  string(RANDOM LENGTH 8 ALPHABET 0123456789abcdef run)
  scfa_wsl_git(git "${there}")
  set(output "$ENV{SCFA_OUTPUT}")
  scfa_wsl(command env ${git} SCFA_INSIDE=1 "SCFA_OUTPUT=${output}" "SCFA_WSL_RUN=${SCFA_WSL_MARK}-${run}"
    sh ./scfa ${ARGN})
  scfa_try(status ${command})
  if(NOT SCFA_DRY_RUN)
    scfa_wsl_end_rest(_ "Left over in WSL")
  endif()
  if(NOT status EQUAL 0)
    scfa_exit("${status}")
  endif()
endfunction()
