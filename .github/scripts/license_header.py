#!/usr/bin/env python3
"""Every C and C++ file of the project carries the project's license line.

The line, among the file's first five lines:

  // Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later

A new file starts with it, after the `// scfa-re: ...` line. Only dependencies/ is skipped. A file that came from
someone else's work and carries our changes (the Lua and LuaPlus headers under src/lua/luaplus, the math functions
ported from musl in src/legacy/math/Libm.cpp) has the line too, above its own notice, which stays. A generated file
gets the line from its generator.

Usage:
  license_header.py --all          every tracked C and C++ file (GitHub annotations)
  license_header.py --file PATH    one file (PATH relative to the repository root)

Exit status 1 when a file lacks the line.
"""

import argparse
import re
import subprocess
import sys
from pathlib import Path

LINE = "// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later"
EXTENSIONS = (".c", ".cc", ".cpp", ".cxx", ".h", ".hh", ".hpp", ".hxx", ".inl", ".inc", ".m", ".mm")
SKIPPED = (re.compile(r"^dependencies/"),)
HEAD_LINES = 5


def is_checked(path):
    """Whether `path` (repository-relative, forward slashes) is a C or C++ file of the project's own."""
    return path.endswith(EXTENSIONS) and not any(skip.search(path) for skip in SKIPPED)


def has_line(text):
    """Whether the license line is among the text's first lines, whatever its line ends."""
    head = text.lstrip("\ufeff").split("\n", HEAD_LINES)[:HEAD_LINES]
    return any(line.rstrip("\r") == LINE for line in head)


def tracked_files(root):
    listed = subprocess.run(["git", "-C", str(root), "ls-files", "-z"], capture_output=True, check=True).stdout
    return [name for name in listed.decode("utf-8").split("\0") if name]


def main(argv=None):
    parser = argparse.ArgumentParser(description=__doc__.split("\n", 1)[0])
    mode = parser.add_mutually_exclusive_group(required=True)
    mode.add_argument("--all", action="store_true")
    mode.add_argument("--file")
    args = parser.parse_args(argv)

    root = Path(__file__).resolve().parents[2]
    paths = tracked_files(root) if args.all else [args.file.replace("\\", "/")]
    missing = []
    for path in paths:
        if not is_checked(path):
            continue
        with open(root / path, encoding="utf-8", errors="replace", newline="") as source:
            if not has_line(source.read(4096)):
                missing.append(path)
    for path in missing:
        print(f"::error file={path},line=1::the license line is missing: {LINE}")
    if missing:
        print(f"{len(missing)} file(s) lack the license line; see .github/scripts/license_header.py")
        return 1
    return 0


if __name__ == "__main__":
    sys.exit(main())
