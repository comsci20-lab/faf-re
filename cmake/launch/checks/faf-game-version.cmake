# FAF's game version against FAF's own, which needs a network.
scfa_check_run(python3 -m unittest discover -s .github/scripts -p test_faf_game_version.py)
scfa_check_run(python3 .github/scripts/faf_game_version.py)
