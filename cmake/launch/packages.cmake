# Packages of Python that a command brings itself: the linters, and what unpacks a recorded game. They go into a folder of
# tmp/, by a list that names the digest of each file, and never into the user's own Python.

# Engine addition: https://github.com/Draiget/scfa-re/issues/610

# Sets <out> to the folder tmp/<place>/<name> with what <maker> puts there, and <lacks> to "" or to why there is none.
# <maker> is called with a variable for its status, the folder and the other arguments. The name holds the digest of
# what decides the content.
function(scfa_made_folder out lacks place name maker)
  set(folder "${SCFA_ROOT}/tmp/${place}/${name}")
  set(${out} "${folder}" PARENT_SCOPE)
  set(${lacks} "" PARENT_SCOPE)
  if(EXISTS "${folder}")
    return()
  endif()
  # Whole at once: what a stopped run left has another name.
  scfa_delete(kept "${SCFA_ROOT}/tmp/${place}" "${folder}.new")
  if(kept)
    set(${lacks} "${kept}" PARENT_SCOPE)
    return()
  endif()
  file(MAKE_DIRECTORY "${folder}.new")
  cmake_language(CALL ${maker} status "${folder}.new" ${ARGN})
  if(NOT status EQUAL 0)
    set(${lacks} "${name} could not be fetched (${status}); the lines above say why" PARENT_SCOPE)
    return()
  endif()
  scfa_move(failed "${folder}.new" "${folder}")
  if(failed)
    set(${lacks} "${failed}" PARENT_SCOPE)
  endif()
endfunction()

# Puts the packages of the list <pins> for <python> into <folder>, and sets <status> to 0 or to what went wrong. uv and
# pip keep what they fetched for the next checkout. With one more argument they are those for that version of Python:
# programs of their own, which any Python can install.
function(scfa_install_packages status folder python pins)
  find_program(uv uv NO_CACHE)
  if(uv)
    set(installer "${uv}" pip install --quiet --python "${python}")
  else()
    execute_process(COMMAND "${python}" -m pip --version RESULT_VARIABLE failed OUTPUT_QUIET ERROR_QUIET)
    if(failed)
      scfa_install_command(uv install)
      message("${python} has no pip, and uv is not installed. To install one of them: ${install}")
      set(${status} "no pip" PARENT_SCOPE)
      return()
    endif()
    set(installer "${python}" -m pip install --quiet --disable-pip-version-check)
    if(ARGN)
      list(APPEND installer --ignore-requires-python)
    endif()
  endif()
  if(ARGN)
    list(APPEND installer --python-version ${ARGN})
  endif()
  execute_process(COMMAND ${installer} --target "${folder}" --require-hashes --only-binary :all: --requirement "${pins}"
    RESULT_VARIABLE result)
  set(${status} "${result}" PARENT_SCOPE)
endfunction()
