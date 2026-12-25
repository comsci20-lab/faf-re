# The changed C++ lines, and the platform tests (#if) that the change adds, committed or not.
scfa_check_command(format --check FOR "git clang-format")
scfa_check_run(python3 -m unittest discover -s .github/scripts -p test_platform_macros.py)
scfa_change_head(head)
scfa_check_run(python3 .github/scripts/platform_macros.py --diff "${SCFA_CHANGE_BASE}" "${head}")
