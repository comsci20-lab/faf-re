"""Prints each executable of a build folder that ctest runs, once per line (tools/coverage/report.sh).

Usage: test_executables.py <build folder>
"""
import json
import os
import subprocess
import sys


def main():
    build = sys.argv[1]
    inside = os.path.normcase(os.path.join(os.path.realpath(build), ''))
    listing = subprocess.run(
        ["ctest", "--test-dir", build, "--show-only=json-v1"], capture_output=True, text=True, check=True
    ).stdout
    seen = []
    for test in json.loads(listing).get("tests", []):
        command = test.get("command") or []
        if not command:
            continue
        exe = os.path.normpath(command[0])
        # Some tests start a program that the build did not make, such as python3. It has no counters, and at Apple's,
        # which holds the code for two kinds of processors, llvm-cov ends with an error.
        ours = os.path.normcase(os.path.realpath(exe)).startswith(inside)
        if ours and os.path.isfile(exe) and exe not in seen:
            seen.append(exe)
    for exe in seen:
        print(exe)


if __name__ == "__main__":
    main()
