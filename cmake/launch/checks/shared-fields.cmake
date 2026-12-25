# Who writes the simulation's shared fields.
scfa_check_run(python3 -m unittest discover -s .github/scripts -p test_shared_fields.py)
scfa_check_run(python3 .github/scripts/shared_fields.py --all)
