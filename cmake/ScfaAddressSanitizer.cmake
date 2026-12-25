# AddressSanitizer on Windows: what a build with SCFA_ASAN needs there beside its options (cmake/settings/diagnose.cmake).
# cmake/ScfaApplySettings.cmake reads this file. SCFA_ASAN_LINK is what the linker gets.
#
# LLVM's runtime is a DLL, also for a program with the static C library. clang-cl would link it like this:
# https://github.com/llvm/llvm-project/blob/llvmorg-22.1.7/clang/lib/Driver/ToolChains/MSVC.cpp#L205-L230

string(REGEX REPLACE "-.*$" "" _scfa_processor "${CMAKE_CXX_COMPILER_TARGET}") # as the compiler calls it
scfa_compiler_library(_scfa_asan_import "clang_rt.asan_dynamic-${_scfa_processor}.lib")
scfa_compiler_library(_scfa_asan_dll "clang_rt.asan_dynamic-${_scfa_processor}.dll")
# Its malloc, free and _msize take the place of those of the static C library, so all of it goes in.
scfa_compiler_library(_scfa_asan_thunk "clang_rt.asan_static_runtime_thunk-${_scfa_processor}.lib")
set(SCFA_ASAN_LINK "/WHOLEARCHIVE:${_scfa_asan_thunk}" "${_scfa_asan_import}")
# GUARDED(build): the malloc of the runtime stands before the objects of each program, and its import library after them.
#   Why: the linker takes a function from the first file that has it, and says "duplicate symbol" when an object brings it
#     afterwards (https://github.com/Draiget/scfa-re/issues/903). Ninja gives it the objects and libraries in one file and
#     the options of add_link_options after that. src/CMakeLists.txt names libucrt.lib, so malloc has to come before.
#     The import library has operator new too, and the engine has its own, so that library has to come behind.
#   Guard: https://github.com/Draiget/scfa-re/blob/master/tests/launch/OptimizeRules.cpp, and each link of the build.
#   To change it: link scfa_core_tests of the preset windows-x64-memory, which has both.
foreach(rule IN ITEMS LINK_EXECUTABLE CREATE_SHARED_LIBRARY CREATE_SHARED_MODULE)
  foreach(language IN ITEMS C CXX)
    string(REPLACE "<OBJECTS>" "\"/WHOLEARCHIVE:${_scfa_asan_thunk}\" <OBJECTS>" CMAKE_${language}_${rule}
      "${CMAKE_${language}_${rule}}")
  endforeach()
endforeach()
add_link_options("${_scfa_asan_import}")

# Whoever adds that component later gets it with the next build.
set_property(DIRECTORY "${CMAKE_SOURCE_DIR}" APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS
  "${SCFA_MSVC_TOOLS_DIR}/lib/${SCFA_TARGET_ARCH}")
# Microsoft's library tells AddressSanitizer which part of a vector, string or optional is in use, with the help of
# stl_asan.lib. Visual Studio brings that file as a component of its own. Without it all else is still seen.
if(EXISTS "${SCFA_MSVC_TOOLS_DIR}/lib/${SCFA_TARGET_ARCH}/stl_asan.lib")
  set(SCFA_ASAN_NOT_SEEN "" CACHE INTERNAL "What this build cannot find")
else()
  add_compile_definitions(_DISABLE_STL_ANNOTATION)
  set(SCFA_ASAN_NOT_SEEN "a read or write in the unused part of a std::vector or std::string. Visual Studio's installer \
brings what it needs: \"C++ AddressSanitizer\" (Microsoft.VisualStudio.Component.VC.ASAN)"
    CACHE INTERNAL "What this build cannot find")
  message(STATUS "AddressSanitizer does not see here: ${SCFA_ASAN_NOT_SEEN}")
endif()

# Windows looks for a program's DLL beside it. Tests are not the only programs: the build starts its own tools too, so
# each program, and each DLL that is linked here, waits until the DLL is there.
function(_scfa_asan_programs out directory)
  set(programs "")
  get_property(targets DIRECTORY "${directory}" PROPERTY BUILDSYSTEM_TARGETS)
  foreach(target IN LISTS targets)
    get_target_property(type ${target} TYPE)
    if(type MATCHES "^(EXECUTABLE|SHARED_LIBRARY|MODULE_LIBRARY)$")
      list(APPEND programs ${target})
    endif()
  endforeach()
  get_property(children DIRECTORY "${directory}" PROPERTY SUBDIRECTORIES)
  foreach(child IN LISTS children)
    _scfa_asan_programs(more "${child}")
    list(APPEND programs ${more})
  endforeach()
  set(${out} "${programs}" PARENT_SCOPE)
endfunction()

function(_scfa_asan_dll_beside_programs)
  cmake_path(GET _scfa_asan_dll FILENAME name)
  _scfa_asan_programs(programs "${CMAKE_SOURCE_DIR}")
  set(copies "")
  foreach(program IN LISTS programs)
    get_target_property(folder ${program} RUNTIME_OUTPUT_DIRECTORY)
    if(NOT folder)
      get_target_property(folder ${program} BINARY_DIR)
    endif()
    list(APPEND copies "${folder}/${name}")
  endforeach()
  list(REMOVE_DUPLICATES copies)
  foreach(copy IN LISTS copies)
    add_custom_command(OUTPUT "${copy}" DEPENDS "${_scfa_asan_dll}"
      COMMAND "${CMAKE_COMMAND}" -E copy "${_scfa_asan_dll}" "${copy}" VERBATIM)
  endforeach()
  add_custom_target(scfa_asan_dll DEPENDS ${copies})
  foreach(program IN LISTS programs)
    add_dependencies(${program} scfa_asan_dll)
    # The linker's command names them, which is no reason for Ninja to link anew after an update of the compiler.
    set_property(TARGET ${program} APPEND PROPERTY LINK_DEPENDS "${_scfa_asan_import}" "${_scfa_asan_thunk}")
  endforeach()
endfunction()
cmake_language(DEFER DIRECTORY "${CMAKE_SOURCE_DIR}" CALL _scfa_asan_dll_beside_programs)
