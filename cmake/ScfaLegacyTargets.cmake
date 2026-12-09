# scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
# Build targets were named faf_<name> before 2026-12-08 and are scfa_<name> now. The old name still builds the new
# target (cmake --build <dir> --target faf_main builds scfa_main), and for a program named after its target it also
# leaves a hard link under the old file name next to it (faf_server_probe beside scfa_server_probe; faf_tests does so
# for every test program it builds), for scripts that start faf_<name> from a build folder.
set(_scfa_renamed_targets
  allocator_bounds_tests
  ao_tests
  audio_tests
  block_compression_tests
  build_info
  client
  client_dxc
  client_imaging
  client_objs
  codegen
  container_tests
  core_tests
  coroutine_tests
  damage_callback_stack_tests
  datachannel
  datachannel_test
  directxtex
  directxtex_linux
  dxc_pack
  dxgi_tests
  editor
  editor_bake_tests
  editor_brush_tests
  editor_field_tests
  effect_op_encoder_tests
  effect_scan_tests
  engine
  fa_lua_archive
  fa_lua_tests
  fast_retransmit_tests
  ffmpeg
  ffmpeg_
  fontfuzz
  formation_iunit_tests
  frame_sampler_tests
  freetype
  gal_tests
  game_channel_tests
  gamelink_tests
  image_codec_tests
  imgui
  imgui_core
  imgui_sdl
  interp_buffer_tests
  juice
  juice_gather
  light_tests
  lobby_wire_tests
  lua_tests
  main
  math_dump
  mbedtls
  monocypher
  msdf_cook_tests
  msdf_safety_tests
  msdfgen
  net_tests
  netbench
  netchannel
  netchannel_tests
  netcore_tests
  netlink
  netlink_tests
  occupation_manager_tests
  online
  online_probe
  online_tests
  pack_zip
  particle_tests
  peer_transport_tests
  planned_factory_preorders_tests
  platform_net_tests
  postprocess_tests
  prefs_thread_tests
  profiler_tests
  queue_reorder_tests
  recon_scroll_packet_tests
  reflection_tests
  registration_dump
  registration_dump_sim
  remote_tests
  render_math_tests
  renderscale_tests
  replay_playback_tests
  replay_scan_tests
  river_flow_tests
  scripted_decal_tests
  seat_tests
  server_control
  server_probe
  server_tests
  sfd_parser_tests
  shadow_fit_tests
  shadow_tests
  shell_mouse_tests
  sim
  sim_libm_gate
  sim_math_tests
  sim_settings
  skeleton_build_thread_tests
  slab_tests
  spirv_reflect_tests
  splat_budget_tests
  startup_tests
  stratum_mask_tests
  tcp_stream_tests
  terrain_check
  terrain_water_tests
  tests
  texture_quality_tests
  transport_preorder_tests
  tread_rotation_tests
  udp_connector_lifetime_tests
  ui_art_tests
  ui_cursor_tests
  usrsctp
  vulkan_allocator_tests
  vulkan_attachment_tests
  vulkan_cache_tests
  vulkan_frame_failure_tests
  vulkan_limits_tests
  vulkan_surface_lifecycle_tests
  vulkan_swapchain_tests
  water_bank_tests
  water_bodies_map_tests
  water_bodies_tests
  water_body_tracker_tests
  water_domain_tests
  water_rivers_tests
  water_tests
  waterfall_tests
  win32_shim_tests
  x87_oracle
  x87_soft_digest
  x87_soft_tests
  zip_offset_tests
  zstd
)
foreach(_name IN LISTS _scfa_renamed_targets)
  if(NOT TARGET scfa_${_name} OR TARGET faf_${_name})
    continue()
  endif()
  get_target_property(_type scfa_${_name} TYPE)
  if(_type STREQUAL "INTERFACE_LIBRARY")
    continue()
  endif()
  set(_programs)
  if(_type STREQUAL "EXECUTABLE")
    set(_programs scfa_${_name})
  elseif(_type STREQUAL "UTILITY")
    get_target_property(_deps scfa_${_name} MANUALLY_ADDED_DEPENDENCIES)
    foreach(_dep IN LISTS _deps)
      if(_dep MATCHES "^scfa_" AND TARGET ${_dep})
        get_target_property(_dep_type ${_dep} TYPE)
        if(_dep_type STREQUAL "EXECUTABLE")
          list(APPEND _programs ${_dep})
        endif()
      endif()
    endforeach()
  endif()
  set(_links)
  foreach(_program IN LISTS _programs)
    get_target_property(_output ${_program} OUTPUT_NAME)
    if(NOT _output)
      string(REGEX REPLACE "^scfa_" "faf_" _old "${_program}")
      set(_link "$<TARGET_FILE_DIR:${_program}>/${_old}${CMAKE_EXECUTABLE_SUFFIX}")
      list(APPEND _links COMMAND "${CMAKE_COMMAND}" -E rm -f "${_link}"
                         COMMAND "${CMAKE_COMMAND}" -E create_hardlink "$<TARGET_FILE:${_program}>" "${_link}")
    endif()
  endforeach()
  add_custom_target(faf_${_name} ${_links} VERBATIM)
  add_dependencies(faf_${_name} scfa_${_name})
  set_target_properties(faf_${_name} PROPERTIES FOLDER "Old names")
endforeach()
unset(_scfa_renamed_targets)
