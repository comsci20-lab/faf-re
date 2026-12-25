# The licence line at the top of each C and C++ file.
scfa_check_run(python3 -m unittest discover -s .github/scripts -p test_license_header.py)
scfa_check_run(python3 .github/scripts/license_header.py --all)
