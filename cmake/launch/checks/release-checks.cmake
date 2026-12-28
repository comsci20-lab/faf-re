# The version a build reports, the release scripts, and on Windows the tests of the setup.
scfa_check_only_on_github("the tests of tools/fa-lua call what came with Python 3.10, and Apple's is older"
  "discover -s tools/fa-lua")
scfa_lock(tmp/build-info)
scfa_check_run(cmake "-DSCFA_ROOT=${SCFA_ROOT}" "-DWORK=${SCFA_ROOT}/tmp/build-info"
  -P tests/release/BuildInfoTests.cmake)
scfa_unlock(tmp/build-info)
scfa_check_run(python3 -m unittest discover -s tools/release -p test_*.py)
scfa_check_run(python3 -m unittest discover -s tools/docs -p test_*.py)
scfa_check_run(python3 -m unittest discover -s tools/ui-vec -p test_*.py)
scfa_check_run(python3 -m unittest discover -s tools/ui-textures -p test_*.py)
scfa_check_run(python3 -m unittest discover -s tools/neural-bot -p test_*.py)
scfa_check_needs(SYSTEM windows)
scfa_check_configure(clang-x64-release)
scfa_check_build(clang-x64-release --target scfa_setup_tests scfa_re_setup scfa_release_sign)
scfa_check_run("${SCFA_CHECK_BUILD}/tests/setup/scfa_setup_tests.exe")
