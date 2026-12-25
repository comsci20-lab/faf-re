"""Checks that the files of a release report that release's version, before anything is signed or published.

usage: check_version.py --tag 2026.11.017 zips/scfa-engine-*.zip zips/scfa-engine-*.tar.gz zips/scfa-engine-*.apk

Opens each package and reads the game's program in it (main_x64.exe, main.exe, ForgedAlliance, the Mac app's
scfa_client and the Android app's libscfa_client.so), or takes a program given by itself. The version the program
reports (scfa::diag::BuildVersion, cmake/ScfaBuildInfo.cmake) must be the tag itself. Any "-dirty" or "<tag>-<commit>"
in it fails: such an exe counts as a development build, so it never updates itself
(src/moho/app/LauncherUpdates.cpp, issue #525). A package with no program in it fails too, so a renamed exe can't pass
unread.
"""

import argparse
import os
import re
import struct
import sys
import tarfile
import zipfile

PROGRAMS = ("main_x64.exe", "main.exe", "ForgedAlliance", "scfa_client", "libscfa_client.so")
TAG = re.compile(r"\d{4}\.\d{2}\.\d{3,}(-nightly)?")
# The label compiled into every build: "scfa-re, Draiget & contributors, build 2026.11.016 x64" (BuildInfo.cpp).
LABEL = re.compile(rb"Draiget & contributors, build ([^\s\0]+) [^\0]{1,40}\0")


def problems(data, tag):
    """What is wrong with the version a program reports; empty when it is `tag`."""
    found = sorted({match.group(1).decode("utf-8", "replace") for match in LABEL.finditer(data)})
    if not found:
        return ["no version label found"]
    wrong = ["reports %s, not %s" % (version, tag) for version in found if version != tag]
    # git's own description of the commit, and the version resource (UTF-16), say the same.
    base = re.match(r"[\d.]+", tag).group(0)
    plain = re.escape(base).encode() + rb"[0-9A-Za-z.-]*?-dirty"
    wide = re.escape(base.encode("utf-16-le")) + rb"(?:[0-9A-Za-z.-]\0)*?" + re.escape("-dirty".encode("utf-16-le"))
    for pattern, encoding in ((plain, "ascii"), (wide, "utf-16-le")):
        for match in re.finditer(pattern, data):
            note = "holds %s" % match.group(0).decode(encoding)
            if note not in wrong:
                wrong.append(note)
    return wrong


def resource_problems(data, tag):
    """What is wrong with the version resource of a Windows program: ProductVersion, and the numbers 2026.11.17.0."""
    wrong = []
    key = "ProductVersion".encode("utf-16-le")
    at = data.rfind(key)
    if at < 0:
        return ["has no version resource"]
    text = data[at + len(key):at + len(key) + 200].decode("utf-16-le", "replace").lstrip("\0").split("\0")[0]
    if text != tag:
        wrong.append("has ProductVersion %s, not %s" % (text, tag))
    numbers = tuple(int(part) for part in tag.replace("-nightly", "").split(".")) + (0,)
    # VS_FIXEDFILEINFO: signature, structure version 1.0, then the file and the product version.
    fixed = data.rfind(struct.pack("<II", 0xFEEF04BD, 0x00010000), 0, at)
    if fixed < 0:
        return wrong + ["has no numeric version"]
    for name, offset in (("file", 8), ("product", 16)):
        high, low = struct.unpack_from("<II", data, fixed + offset)
        found = (high >> 16, high & 0xFFFF, low >> 16, low & 0xFFFF)
        if found != numbers:
            wrong.append("has the %s version %s, not %s" % (name, ".".join(map(str, found)), ".".join(map(str, numbers))))
    return wrong


def programs(path):
    """(name, bytes) of each game program in a package, or of the program `path` itself is."""
    if path.endswith((".zip", ".apk")):  # an APK is a zip
        with zipfile.ZipFile(path) as package:
            for name in package.namelist():
                if os.path.basename(name) in PROGRAMS:
                    data = package.read(name)
                    if not data.startswith(b"#!"):  # the Mac app starts with a script, ForgedAlliance
                        yield name, data
    elif path.endswith(".tar.gz"):
        with tarfile.open(path) as package:
            for member in package:
                if member.isfile() and os.path.basename(member.name) in PROGRAMS:
                    yield member.name, package.extractfile(member).read()
    else:
        with open(path, "rb") as f:
            yield os.path.basename(path), f.read()


def check(paths, tag):
    """Every problem in the files, and a line for each program that is right."""
    failures, good = [], []
    for path in paths:
        count = 0
        for name, data in programs(path):
            count += 1
            wrong = problems(data, tag) + (resource_problems(data, tag) if name.endswith(".exe") else [])
            where = "%s: %s" % (os.path.basename(path), name)
            failures += ["%s %s" % (where, text) for text in wrong]
            if not wrong:
                good.append("%s reports %s" % (where, tag))
        if count == 0:
            failures.append("%s has no game program (%s)" % (os.path.basename(path), ", ".join(PROGRAMS)))
    return failures, good


def main():
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("--tag", required=True)
    parser.add_argument("files", nargs="+")
    args = parser.parse_args()
    if not TAG.fullmatch(args.tag):
        sys.exit("check_version: %r is not a release tag" % args.tag)
    failures, good = check(args.files, args.tag)
    for line in good:
        print(line)
    for line in failures:
        print("::error::" + line if os.environ.get("GITHUB_ACTIONS") else "FAILED " + line, file=sys.stderr)
    sys.exit(1 if failures else 0)


if __name__ == "__main__":
    main()
