# The engine and SDL load the same Vulkan library on a Mac, and what the engine asks of macOS itself is answered right.
scfa_check_needs(SYSTEM macos TOOLCHAIN)
scfa_check_run(cmake -P tools/replays/Build.cmake)
scfa_check_run(build/replays-tool/scfa_replays prewarm buckets
  --corpus tools/parity-data/corpus/3841.tsv.gz)
scfa_check_configure(macos-arm64-test)
scfa_check_build(macos-arm64-test --target scfa_vulkan_library_tests scfa_mac_quit_tests scfa_test_end_tests)
scfa_check_run(ctest --test-dir "${SCFA_CHECK_BUILD}" --output-on-failure --no-tests=error -R ^vulkan_library)
scfa_check_run(ctest --test-dir "${SCFA_CHECK_BUILD}" --output-on-failure --no-tests=error -R ^mac_quit)
scfa_check_run(ctest --test-dir "${SCFA_CHECK_BUILD}" --output-on-failure --no-tests=error -R ^test_end)
