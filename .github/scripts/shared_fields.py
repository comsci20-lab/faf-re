#!/usr/bin/env python3
"""Fields the sim thread writes while sim workers may read them are written through SIM_SharedWrite only.

Path searches that run ahead on the sim workers (sim_ParallelPath, 64-bit) read other units' state bits and
alt-footprint flags while the sim thread changes them. Both sides go through src/moho/sim/SimSharedField.h: a plain
write at the same time as a worker's read is a data race even when the search's answers are checked again later. This
check refuses an assignment (=, |=, &=, ^=, +=, -=, <<=, >>=) or an increment of one of these fields under src/moho
that is not a SIM_SharedWrite call:

  mUnitStates, mUsingAltFootprint, mUsingAltFootprintSecondary

Write `SIM_SharedWrite(unit->mUnitVarDat.mUnitStates, unit->mUnitVarDat.mUnitStates | bit);` instead of
`unit->mUnitVarDat.mUnitStates |= bit;`. A member declaration (`std::uint64_t mUnitStates = 0;`) and SimSharedField.h
itself are not writes. Writes through a pointer or reference to the field are not seen; don't take its address.

Usage:
  shared_fields.py --all              every line under src/moho (pushes to master; exit 1 on any)
  shared_fields.py --diff BASE HEAD   the lines BASE..HEAD adds (GitHub annotations)
  shared_fields.py --file PATH        one file's lines (PATH relative to the repository root)
"""
import argparse
import re
import subprocess
import sys
from pathlib import Path

ROOTS = ("src/moho/",)
EXTENSIONS = (".cpp", ".h", ".inl")
SKIPPED = (re.compile(r"^src/moho/sim/SimSharedField\.h$"),)
FIELDS = ("mUnitStates", "mUsingAltFootprint", "mUsingAltFootprintSecondary")

_FIELD = r"\b(?P<field>" + "|".join(FIELDS) + r")\b"
# The field followed by an assignment operator (`==`, `!=`, `<=`, `>=` can't match: the operator must start right after).
_ASSIGN = re.compile(_FIELD + r"\s*(?P<op>\|=|&=|\^=|\+=|-=|<<=|>>=|=(?!=))")
_PREFIX_STEP = re.compile(r"(?:\+\+|--)\s*[\w>().\-\[\]]*?" + _FIELD)
_POSTFIX_STEP = re.compile(_FIELD + r"\s*(?:\+\+|--)")
_DECLARATION = re.compile(r"^\s*(?:static\s+|inline\s+|constexpr\s+)*[\w:<>]+\s+" + _FIELD + r"\s*(=|\{|;)")


def applies_to(path):
    """True when `path` (relative, forward slashes) is sim code this check covers."""
    path = path.replace("\\", "/")
    if not path.startswith(ROOTS) or not path.endswith(EXTENSIONS):
        return False
    return not any(pattern.search(path) for pattern in SKIPPED)


def _code(line):
    """`line` without a trailing // comment (string literals with // are rare enough here)."""
    cut = line.find("//")
    return line if cut < 0 else line[:cut]


def check_line(line):
    """The reason `line` is refused, or None."""
    code = _code(line)
    if not any(field in code for field in FIELDS) or "SIM_SharedWrite" in code:
        return None
    if _DECLARATION.match(code):
        return None
    match = _ASSIGN.search(code) or _PREFIX_STEP.search(code) or _POSTFIX_STEP.search(code)
    if match is None:
        return None
    field = match.group("field")
    return ("writes %s directly; sim workers read it while path searches run ahead: use "
            "SIM_SharedWrite(field, value) (src/moho/sim/SimSharedField.h)" % field)


def check_text(text):
    """[(line number, reason)] for every refused line of `text`."""
    problems = []
    for number, line in enumerate(text.splitlines(), 1):
        reason = check_line(line)
        if reason:
            problems.append((number, reason))
    return problems


def _git(*args):
    return subprocess.run(("git",) + args, check=True, capture_output=True, text=True, encoding="utf-8",
                          errors="replace").stdout


def added_lines(base, head):
    """{path: [(line number, text)]} for the lines base..head adds."""
    diff = _git("diff", "--unified=0", "--no-color", "--no-ext-diff", base, head, "--", *[r.rstrip("/") for r in ROOTS])
    result = {}
    path = None
    number = 0
    for line in diff.splitlines():
        if line.startswith("+++ "):
            name = line[4:]
            path = name[2:] if name.startswith("b/") else None
            continue
        if line.startswith("@@"):
            hunk = re.search(r"\+(\d+)", line)
            number = int(hunk.group(1)) if hunk else 0
            continue
        if path is None or not applies_to(path):
            continue
        if line.startswith("+"):
            result.setdefault(path, []).append((number, line[1:]))
            number += 1
    return result


def main(argv):
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    group = parser.add_mutually_exclusive_group(required=True)
    group.add_argument("--diff", nargs=2, metavar=("BASE", "HEAD"))
    group.add_argument("--all", action="store_true")
    group.add_argument("--file")
    args = parser.parse_args(argv)

    problems = []
    if args.diff:
        base = _git("merge-base", args.diff[0], args.diff[1]).strip()
        for path, lines in sorted(added_lines(base, args.diff[1]).items()):
            for number, text in lines:
                reason = check_line(text)
                if reason:
                    problems.append((path, number, reason))
    else:
        paths = [args.file] if args.file else [p for p in _git("ls-files", *ROOTS).splitlines() if applies_to(p)]
        for path in paths:
            if not applies_to(path):
                continue
            text = Path(path).read_text(encoding="utf-8", errors="replace")
            problems.extend((path, number, reason) for number, reason in check_text(text))

    for path, number, reason in problems:
        if args.diff or args.all:
            print("::error file=%s,line=%d::%s" % (path, number, reason))
        else:
            print("%s:%d: %s" % (path, number, reason))
    if problems:
        print("%d direct write(s) of a field path searches read ahead." % len(problems), file=sys.stderr)
        return 1
    print("Shared fields: every write goes through SIM_SharedWrite.")
    return 0


if __name__ == "__main__":
    sys.exit(main(sys.argv[1:]))
