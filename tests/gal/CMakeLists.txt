# Unit tests for the graphics layer's code that runs without a device: the effect layer of the
# Direct3D 12 and Vulkan backends (scfa/gal/effects: text helpers, effect parser, HLSL rewrite,
# parameter store, SPIR-V reading, the effect runtime's objects), the Direct3D 11 override layer
# the effects pass through first, the D3D error tables, gal::Math and the small backend helpers.
# The effect sources are written in the tests; no game data is read. Tests named DISABLED_ show
# a suspected bug; their comments name it.
#
# DXC's two DLLs are copied next to the executable, as next to the game's, for the suites that
# compile the generated HLSL (GalShaderCompiler); they skip when DXC cannot be loaded.
#
#   cmake --build --preset clang-x64-release --target scfa_gal_tests
#   ctest --test-dir build/clang-x64-release -L Gal --output-on-failure
add_executable(scfa_gal_tests EXCLUDE_FROM_ALL
  GalTestSupport.cpp
  EffectTextTests.cpp
  EffectDescriptionTests.cpp
  ModernHlslTests.cpp
  EffectParametersTests.cpp
  EffectRuntimeTests.cpp
  EffectSourceD3D11Tests.cpp
  SpirvReflectTests.cpp
  ShaderCompilerTests.cpp
  ShaderJobQueueTests.cpp
  D3DErrorTests.cpp
  GalMathTests.cpp
  BackendHelperTests.cpp
  CopyRegionTests.cpp
  PipelineDeferTests.cpp
  PipelineBuildWatchTests.cpp
  PipelineListTests.cpp
  WindowsCursorTests.cpp
)
target_link_libraries(scfa_gal_tests PRIVATE scfa_engine gtest_main)
set_target_properties(scfa_gal_tests PROPERTIES FOLDER "Tests/Gal")
add_custom_command(TARGET scfa_gal_tests POST_BUILD
  COMMAND "${CMAKE_COMMAND}" -E copy_if_different
          "${SCFA_DEPENDENCIES_DIR}/dxc/bin/${SCFA_TARGET_ARCH}/dxcompiler.dll"
          "${SCFA_DEPENDENCIES_DIR}/dxc/bin/${SCFA_TARGET_ARCH}/dxil.dll"
          "$<TARGET_FILE_DIR:scfa_gal_tests>"
  VERBATIM)
add_test(NAME gal COMMAND scfa_gal_tests)
set_tests_properties(gal PROPERTIES LABELS "Gal")

# A picture of another size than its window (src/scfa/gal/FitPass.h) on real Direct3D 11, Direct3D 12 and Vulkan
# devices, with a window that is never shown. A program of its own: the device is one for the whole process.
add_executable(scfa_fit_pass_tests EXCLUDE_FROM_ALL FitPassTests.cpp)
target_link_libraries(scfa_fit_pass_tests PRIVATE scfa_engine gtest_main)
set_target_properties(scfa_fit_pass_tests PROPERTIES FOLDER "Tests/Gal")
add_custom_command(TARGET scfa_fit_pass_tests POST_BUILD
  COMMAND "${CMAKE_COMMAND}" -E copy_if_different
          "${SCFA_DEPENDENCIES_DIR}/dxc/bin/${SCFA_TARGET_ARCH}/dxcompiler.dll"
          "${SCFA_DEPENDENCIES_DIR}/dxc/bin/${SCFA_TARGET_ARCH}/dxil.dll"
          "$<TARGET_FILE_DIR:scfa_fit_pass_tests>"
  VERBATIM)
add_test(NAME fit_pass COMMAND scfa_fit_pass_tests)
set_tests_properties(fit_pass PROPERTIES LABELS "Gal")
