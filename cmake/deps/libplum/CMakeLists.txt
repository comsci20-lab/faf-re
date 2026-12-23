# libplum 0.6.0 (MPL-2.0, dependencies/libplum/LICENSE): asks the router to forward a port (PCP, NAT-PMP,
# UPnP-IGD) for a server game the player hosts (issue #802, src/online/PortMapping.cpp). dependencies/libplum is the
# unmodified tag archive, see cmake/ScfaDependencies.cmake. Built here as one static library with the engine's code
# generation; libplum's own CMakeLists.txt is not used.

set(_plum_src "${SCFA_DEPENDENCIES_DIR}/libplum")
if(NOT EXISTS "${_plum_src}/src/plum.c")
  message(FATAL_ERROR "libplum sources not found in ${_plum_src} (cmake -P cmake/ScfaDependencies.cmake)")
endif()

add_library(scfa_plum STATIC
  "${_plum_src}/src/addr.c" "${_plum_src}/src/client.c" "${_plum_src}/src/dummytls.c" "${_plum_src}/src/http.c"
  "${_plum_src}/src/log.c" "${_plum_src}/src/natpmp.c" "${_plum_src}/src/net.c" "${_plum_src}/src/noprotocol.c"
  "${_plum_src}/src/pcp.c" "${_plum_src}/src/plum.c" "${_plum_src}/src/random.c" "${_plum_src}/src/tcp.c"
  "${_plum_src}/src/timestamp.c" "${_plum_src}/src/udp.c" "${_plum_src}/src/upnp.c" "${_plum_src}/src/util.c")
target_include_directories(scfa_plum PUBLIC "${_plum_src}/include")
target_include_directories(scfa_plum PRIVATE "${_plum_src}/include/plum" "${_plum_src}/src")
target_compile_definitions(scfa_plum PUBLIC PLUM_STATIC)
target_compile_definitions(scfa_plum PRIVATE $<$<CONFIG:Release>:RELEASE=1>)
set_target_properties(scfa_plum PROPERTIES C_STANDARD 11 FOLDER "dependencies")
find_package(Threads REQUIRED)
target_link_libraries(scfa_plum PRIVATE Threads::Threads)
# Its own functions get names of their own (scfa_plum_names.h): libjuice shares many of them (addr_*, udp_*).
set(_plum_names "${CMAKE_CURRENT_LIST_DIR}/scfa_plum_names.h")
if(SCFA_PLATFORM_POSIX)
  target_compile_options(scfa_plum PRIVATE -w -include "${_plum_names}")
else()
  target_compile_definitions(scfa_plum PRIVATE WIN32_LEAN_AND_MEAN NOMINMAX _CRT_SECURE_NO_WARNINGS)
  target_compile_options(scfa_plum PRIVATE /W0 "/FI${_plum_names}")
  target_link_libraries(scfa_plum PUBLIC ws2_32 iphlpapi bcrypt)
endif()
target_link_libraries(scfa_plum PRIVATE scfa_codegen)
