# netlink: peer links compatible with FAF's Java ICE adapter, on libjuice (issue
# #229). Used by the engine. Added in our engine implementation.

add_library(scfa_netlink STATIC
  GameCounters.cpp
  Json.cpp
  Signal.cpp
  Link.cpp
  LinkKeys.cpp
  WebRtc.cpp)
scfa_ours(scfa_netlink)
target_include_directories(scfa_netlink PUBLIC "${PROJECT_SOURCE_DIR}/src")
# The test shaping file is read with plain getenv, fopen and fscanf, as scfa_engine does.
if(WIN32)
  target_compile_definitions(scfa_netlink PRIVATE _CRT_SECURE_NO_WARNINGS)
endif()
target_link_libraries(scfa_netlink PUBLIC scfa_juice PRIVATE scfa_datachannel scfa_netchannel scfa_monocypher scfa_codegen)
# WebRtc.cpp catches libdatachannel's exceptions (issue #239); the root
# CMakeLists.txt leaves exception handling to each target.
if(MSVC)
  set_source_files_properties(WebRtc.cpp PROPERTIES COMPILE_OPTIONS "/EHsc")
endif()
set_target_properties(scfa_netlink PROPERTIES FOLDER "net")
