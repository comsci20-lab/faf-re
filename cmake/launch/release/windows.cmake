# The packages for Windows, x64, x86 and ARM64: a .zip each, and with x64 the installer that fetches any of them.
set(SCFA_RELEASE_HOSTS windows)

# Libraries that a player's Windows may not have: the engine links them into itself, or the package holds them.
set(SCFA_RELEASE_FOREIGN "(vcruntime|msvcp|msvcr|concrt|ucrtbased|clang_rt|libomp|av[a-z]+-|sw[a-z]+-|sdl)[^ \n]*[.]dll")

function(scfa_release_pack package build folder version suffix)
  string(REGEX REPLACE "^windows-" "" machine "${package}")
  set(program main)
  if(NOT machine STREQUAL "x86")
    set(program "main_${machine}")
  endif()
  # The engine's own data is inside the program (cmake/ScfaDataArchive.cmake), so no loose copy lies beside it.
  set(files "${program}.exe" "${program}.pdb" dxcompiler.dll dxil.dll scfa-lua.nx2)
  if(NOT machine STREQUAL "x86")
    list(APPEND files "server_${machine}.exe") # with which a player's game hosts its own server games
  endif()
  foreach(file IN LISTS files)
    scfa_run("" cmake -E copy "${build}/src/${file}" "${folder}/${file}")
  endforeach()
  if(NOT machine STREQUAL "x86")
    set(wrap scfa-faf-wrap.exe) # with which FAF's Java client starts the engine
    scfa_run("" cmake -E copy "${build}/tools/setup/${wrap}" "${folder}/${wrap}")
    list(APPEND files "${wrap}")
  endif()
  scfa_run("" cmake -E copy_directory "${build}/licenses" "${folder}/licenses")
  scfa_release_has_licences("${folder}/licenses" "windows-${machine}")
  if(NOT SCFA_DRY_RUN)
    if(machine STREQUAL "x86")
      file(READ "${SCFA_ROOT}/tools/release/INSTALL_x86.txt" text)
    else() # only the names of the programs and of the folder differ
      file(READ "${SCFA_ROOT}/tools/release/INSTALL_x64.txt" text)
      if(machine STREQUAL "arm64") # two letters more, and the list of the files has columns
        string(REGEX REPLACE "_x64([.][a-z]+)  " "_x64\\1" text "${text}")
      endif()
      string(REPLACE "_x64" "_${machine}" text "${text}")
    endif()
    string(TIMESTAMP date "%Y-%m-%d")
    file(CONFIGURE OUTPUT "${SCFA_ROOT}/${folder}/INSTALL.txt" NEWLINE_STYLE CRLF @ONLY
      CONTENT "FAF engine @version@ (@machine@@suffix@), built @date@\n\n@text@")
  endif()
  list(APPEND files INSTALL.txt licenses)
  scfa_release_has("${folder}" ${files})

  if(NOT SCFA_DRY_RUN)
    scfa_cached("${build}" SCFA_LLVM_ROOT llvm)
  endif()
  foreach(file IN LISTS files)
    if(SCFA_DRY_RUN OR NOT file MATCHES "[.]exe$")
      continue()
    endif()
    execute_process(COMMAND "${llvm}/bin/llvm-readobj.exe" --coff-imports "${SCFA_ROOT}/${folder}/${file}"
      RESULT_VARIABLE status OUTPUT_VARIABLE imports)
    if(NOT status EQUAL 0)
      message("llvm-readobj could not read ${file} (${status})")
      scfa_exit(1)
    endif()
    string(TOLOWER "${imports}" imports)
    if(imports MATCHES "name: (${SCFA_RELEASE_FOREIGN})")
      message("${file} needs ${CMAKE_MATCH_1}, which a player's Windows may not have")
      scfa_exit(1)
    endif()
  endforeach()

  set(name "scfa-engine-${version}-${machine}${suffix}.zip")
  if(machine STREQUAL "arm64") # macOS has one that ends in "-arm64.zip" too
    set(name "scfa-engine-${version}-${package}${suffix}.zip")
  endif()
  # From inside the folder, so that the archive has no folder around the files.
  scfa_run("" cmake -E chdir "${folder}" cmake -E tar cf "../${name}" --format=zip -- ${files})
  scfa_release_made("${name}")
  scfa_run("" cmake -P tools/release/Release.cmake embedded-data "${SCFA_RELEASES}/${name}")
  if(machine STREQUAL "x64" AND suffix STREQUAL "") # the installer runs on every computer
    scfa_run("" cmake -E copy "${build}/tools/setup/scfa-re-setup.exe" "${SCFA_RELEASES}/scfa-re-setup.exe")
    scfa_release_made(scfa-re-setup.exe)
  endif()
endfunction()
