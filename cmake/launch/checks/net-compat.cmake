# Our network layer against the original game's, whose library is a Windows program.
scfa_check_needs(SYSTEM windows)
scfa_check_configure(clang-x64-release)
scfa_check_build(clang-x64-release --target scfa_netlink_tests)
scfa_check_run("${SCFA_CHECK_BUILD}/tests/scfa_netlink_tests.exe")
