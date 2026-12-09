"""Writes a release's release.json: what the game's updater and scfa-re-setup read to pick, check and install a release.

usage: TAG=... SHA=... [PARITY_RUN=...] release_manifest.py --out zips/release.json

Reads zips/SHA256SUMS.txt (every file of the release with its SHA-256), the parity run's report when it was downloaded
(report/report.json), the parity corpora in tools/parity-data/corpus (the FAF game versions this commit's replay checks
play, as the exe has them: cmake/ScfaBuildInfo.cmake) and src/moho/sim/FafGameVersion.h (the range of FAF game versions
whose engine patches the engine carries).

The release workflow signs the file it writes (release.json.sig, Ed25519 over its bytes); the game and setup install a
release by themselves only when that signature checks against the key compiled into them (tools/release/README.md).
"""

import argparse
import datetime
import glob
import json
import os
import re

ROOT = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))

# A package's name says which build it holds; the updater takes the one for its own system.
PACKAGES = (
    (re.compile(r"^scfa-engine-.+-x64\.zip$"), "windows-x64"),
    (re.compile(r"^scfa-engine-.+-x86\.zip$"), "windows-x86"),
    (re.compile(r"^scfa-engine-.+-linux-x64\.tar\.gz$"), "linux-x64"),
)
SETUPS = {"scfa-re-setup.exe": "windows", "scfa-re-setup-linux": "linux"}


def read_sums(path):
    files = {}
    with open(path, encoding="utf-8") as f:
        for line in f:
            parts = line.split()
            if len(parts) == 2 and re.fullmatch(r"[0-9a-f]{64}", parts[0]):
                files[parts[1].lstrip("*")] = parts[0]
    return files


def corpus_versions(root):
    versions = []
    for path in glob.glob(os.path.join(root, "tools", "parity-data", "corpus", "*.tsv.gz")):
        match = re.fullmatch(r"(\d+)\.tsv\.gz", os.path.basename(path))
        if match:
            versions.append(int(match.group(1)))
    return sorted(versions)


def patched_range(root):
    with open(os.path.join(root, "src", "moho", "sim", "FafGameVersion.h"), encoding="utf-8") as f:
        text = f.read()
    oldest = re.search(r"kFafGameVersionOldestSupported\s*=\s*(\d+)", text)
    latest = re.search(r"kFafGameVersionLatest\s*=\s*(\d+)", text)
    return int(oldest.group(1)), int(latest.group(1))


def build(tag, sha, sums, folder, report, run, root):
    files = {}
    for name, digest in sorted(sums.items()):
        entry = {"sha256": digest}
        path = os.path.join(folder, name)
        if os.path.isfile(path):
            entry["size"] = os.path.getsize(path)
        for pattern, system in PACKAGES:
            if pattern.match(name):
                entry["package"] = system
        if name in SETUPS:
            entry["setup"] = SETUPS[name]
        files[name] = entry
    oldest, latest = patched_range(root)
    tested, parity = [], {}
    if report:
        version = report.get("settings", {}).get("game_version")
        if version and str(version).isdigit():
            tested = [int(version)]
            parity[str(version)] = {"run": run or "", "counts": report.get("counts", {}),
                                    "new_failures": report.get("regressions", [])}
    return {
        "schema": 1,
        "tag": tag,
        "commit": sha,
        "channel": "nightly" if "-nightly" in tag else "release",
        "written": datetime.datetime.now(datetime.timezone.utc).strftime("%Y-%m-%dT%H:%M:%SZ"),
        "faf_game_versions": {
            # The versions this release's own parity run played, with its counts.
            "tested": tested,
            "parity": parity,
            # The versions this commit's replay checks cover (one corpus each), as the exe reports them.
            "replay_checked": corpus_versions(root),
            # The versions whose engine patches the engine carries (src/moho/sim/FafGameVersion.h).
            "oldest": oldest,
            "latest": latest,
        },
        "files": files,
    }



def main():
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("--out", required=True)
    parser.add_argument("--sums", default="zips/SHA256SUMS.txt")
    parser.add_argument("--report", default="report/report.json")
    parser.add_argument("--root", default=ROOT, help="the source tree (default: this checkout)")
    args = parser.parse_args()
    report = None
    if os.path.isfile(args.report):
        with open(args.report, encoding="utf-8") as f:
            report = json.load(f)
    manifest = build(os.environ["TAG"], os.environ["SHA"], read_sums(args.sums),
                     os.path.dirname(os.path.abspath(args.sums)), report, os.environ.get("PARITY_RUN"),
                     args.root)
    with open(args.out, "w", encoding="utf-8", newline="\n") as f:
        json.dump(manifest, f, indent=1, sort_keys=True)
        f.write("\n")
    versions = manifest["faf_game_versions"]
    print("release.json: %s, %d files, tested on %s, replay checks %s, patches %d-%d" % (
        manifest["tag"], len(manifest["files"]), versions["tested"] or "none", versions["replay_checked"],
        versions["oldest"], versions["latest"]))


if __name__ == "__main__":
    main()
