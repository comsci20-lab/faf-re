#!/usr/bin/env python3
"""Regenerate data/fa-lua: our changes to FAF's UI Lua that FAF hasn't taken yet.

The engine ships them as scfa-lua.nx2 next to the executable (src/moho/misc/ScfaLuaOverrides.cpp).
Each file in it replaces one FAF file, and only when the FAF file a player has mounted is byte for
byte the one the replacement was made from: manifest.txt pairs every replacement with the SHA-256
of that FAF file. A FAF release that changes the file, or takes our change, makes the replacement
step aside on its own, and running this script again makes a new one.

Besides pull requests, sources.txt can name our own changes that never go to FAF:
`patch:<name>` is data/fa-lua/patches/<name>.patch, a unified diff (git diff) of FAF's files whose
first line is `# base: <FAForever/fa commit>`, the commit the diff was made against. It is merged
the same way as a pull request, after every pull request that touches the same file.

For every pull request listed in data/fa-lua/sources.txt and every FAF branch players run
(deploy/faf, deploy/fafbeta, deploy/fafdevelop, develop), the script merges the pull request's
change into the branch's file (git merge-file, three-way from the pull request's merge base) and
writes the result under data/fa-lua/files/<first 12 hex of the FAF file's hash>/<path>. A branch
whose file already has the change, or where the merge conflicts, gets no replacement (a conflict is
printed, and the script ends with exit code 3 after writing everything else; other failures end with 1).

Only UI Lua (lua/ui/, lua/keymap/) may be replaced: nothing the simulation loads, so a game with
players on retail Lua cannot desync. The engine refuses other paths too.

Usage:
  python tools/fa-lua/refresh.py --fa G:/repos/fa            # fetch, then regenerate
  python tools/fa-lua/refresh.py --fa G:/repos/fa --no-fetch # use what the clone has
  python tools/fa-lua/refresh.py --fa G:/repos/fa --no-fetch --extra-ref 3835 --out tmp/fa-lua-3835
                                                             # also FAF's files at tag 3835, written to a test folder
"""

import argparse
import hashlib
import pathlib
import shutil
import subprocess
import sys
import tempfile

REPO = pathlib.Path(__file__).resolve().parents[2]
OUT = REPO / "data" / "fa-lua"
BRANCHES = ["deploy/faf", "deploy/fafbeta", "deploy/fafdevelop", "develop"]
ALLOWED_PREFIXES = ("lua/ui/", "lua/keymap/")
# Files a pull request carries that are not game files.
IGNORED_PREFIXES = ("changelog/",)


def git(fa, *args, check=True):
    result = subprocess.run(["git", "-C", str(fa), *args], capture_output=True, check=False)
    if check and result.returncode != 0:
        raise SystemExit(f"git {' '.join(args)} failed:\n{result.stderr.decode(errors='replace')}")
    return result


def blob(fa, ref, path):
    """The file's bytes at `ref`, or None when the file isn't there."""
    result = git(fa, "show", f"{ref}:{path}", check=False)
    return result.stdout if result.returncode == 0 else None


def merge3(current, base, theirs):
    """git merge-file: `theirs`' change from `base` applied to `current`. None on a conflict."""
    with tempfile.TemporaryDirectory() as tmp:
        tmp = pathlib.Path(tmp)
        (tmp / "current").write_bytes(current)
        (tmp / "base").write_bytes(base)
        (tmp / "theirs").write_bytes(theirs)
        result = subprocess.run(
            ["git", "merge-file", "-q", str(tmp / "current"), str(tmp / "base"), str(tmp / "theirs")],
            capture_output=True,
            check=False,
        )
        if result.returncode != 0:
            return None
        return (tmp / "current").read_bytes()


def read_sources():
    """Pull request numbers and local patch names from sources.txt: one per line, '#' starts a comment."""
    numbers, patches = [], []
    for line in (OUT / "sources.txt").read_text(encoding="utf-8").splitlines():
        text = line.split("#", 1)[0].strip()
        if not text:
            continue
        if text.startswith("patch:"):
            patches.append(text[len("patch:"):])
        else:
            numbers.append(int(text))
    return numbers, patches


def read_patch(fa, name):
    """A local patch: (base commit, {path: (base bytes, patched bytes)})."""
    patch_file = OUT / "patches" / f"{name}.patch"
    text = patch_file.read_bytes()
    first = text.split(b"\n", 1)[0].decode("utf-8", errors="replace").strip()
    if not first.startswith("# base:"):
        raise SystemExit(f"{patch_file}: the first line must be '# base: <FAForever/fa commit>'")
    base = first[len("# base:"):].strip()
    if git(fa, "cat-file", "-e", f"{base}^{{commit}}", check=False).returncode != 0:
        git(fa, "fetch", "--quiet", "origin", base, check=False)
    paths = []
    for line in text.decode("utf-8", errors="replace").splitlines():
        if line.startswith("+++ "):
            target = line[4:].strip()
            if target == "/dev/null":
                raise SystemExit(f"{patch_file} deletes a file; a deletion can't ship as a replacement")
            paths.append(target[2:] if target.startswith("b/") else target)
    if not paths:
        raise SystemExit(f"{patch_file} changes no file")
    result = {}
    with tempfile.TemporaryDirectory() as tmp:
        tmp = pathlib.Path(tmp)
        for path in paths:
            original = blob(fa, base, path)
            if original is None:
                raise SystemExit(f"{patch_file}: {path} isn't in FAForever/fa {base}")
            (tmp / path).parent.mkdir(parents=True, exist_ok=True)
            (tmp / path).write_bytes(original)
        applied = subprocess.run(
            ["git", "-c", "core.autocrlf=false", "apply", "--whitespace=nowarn", str(patch_file.resolve())],
            cwd=tmp, capture_output=True, check=False,
        )
        if applied.returncode != 0:
            raise SystemExit(f"{patch_file} doesn't apply to {base}:\n{applied.stderr.decode(errors='replace')}")
        for path in paths:
            result[path] = (blob(fa, base, path), (tmp / path).read_bytes())
    return base, result


def main():
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("--fa", required=True, type=pathlib.Path, help="a clone of FAForever/fa")
    parser.add_argument("--remote", default="origin", help="the clone's remote for FAForever/fa (default origin)")
    parser.add_argument("--no-fetch", action="store_true", help="don't fetch the branches and pull requests")
    parser.add_argument("--extra-ref", action="append", default=[],
                        help="also make replacements for this FAF ref (a tag such as 3835), for a test archive")
    parser.add_argument("--without", action="append", default=[],
                        help="leave out one source of sources.txt (a pull request number or patch:<name>), for an A/B "
                        "test archive")
    parser.add_argument("--out", type=pathlib.Path, help="write here instead of data/fa-lua (sources.txt and patches "
                        "are still read from data/fa-lua)")
    args = parser.parse_args()
    fa, remote = args.fa, args.remote
    out = args.out.resolve() if args.out else OUT

    prs, patches = read_sources()
    prs = [n for n in prs if str(n) not in args.without]
    patches = [name for name in patches if f"patch:{name}" not in args.without]
    if not args.no_fetch:
        refspecs = [f"+refs/heads/{b}:refs/remotes/{remote}/{b}" for b in BRANCHES]
        refspecs += [f"+refs/pull/{n}/head:refs/fa-lua/pr/{n}" for n in prs]
        git(fa, "fetch", "--quiet", remote, *refspecs)

    develop = f"{remote}/develop"
    # path -> list of (pr, merge base, pr head)
    changes = {}
    for n in prs:
        head = f"refs/fa-lua/pr/{n}"
        base = git(fa, "merge-base", head, develop).stdout.decode().strip()
        names = git(fa, "diff", "--name-only", "--no-renames", base, head).stdout.decode().split()
        for path in names:
            if path.startswith(IGNORED_PREFIXES):
                continue
            if not path.startswith(ALLOWED_PREFIXES):
                raise SystemExit(f"FAForever/fa#{n} changes {path}: only UI Lua ({', '.join(ALLOWED_PREFIXES)}) can ship")
            if " " in path:
                raise SystemExit(f"FAForever/fa#{n}: {path} has a space, which manifest.txt can't hold")
            changes.setdefault(path, []).append((f"FAForever/fa#{n}", base, head))
    # Local patches go after the pull requests: (label, base bytes, patched bytes) instead of refs.
    for name in patches:
        _, files = read_patch(fa, name)
        for path, (base_bytes, patched) in files.items():
            if not path.startswith(ALLOWED_PREFIXES):
                raise SystemExit(f"patch {name} changes {path}: only UI Lua ({', '.join(ALLOWED_PREFIXES)}) can ship")
            if " " in path:
                raise SystemExit(f"patch {name}: {path} has a space, which manifest.txt can't hold")
            changes.setdefault(path, []).append((f"local:{name}", base_bytes, patched))

    # (path, FAF file hash) -> (replacement bytes, pull requests, branches)
    variants = {}
    problems = 0
    # Pull requests a branch already has: FAF squash-merges them, so the branch has a commit whose subject ends with
    # "(#<number>)". Merging such a pull request again can only conflict with what FAF changed after it.
    merged_into = {}
    refs = {branch: f"{remote}/{branch}" for branch in BRANCHES}
    refs.update({ref: ref for ref in args.extra_ref})
    for branch, ref in refs.items():
        subjects = git(fa, "log", "--format=%s", "-n", "3000", ref).stdout.decode(errors="replace")
        merged_into[branch] = {n for n in prs if f"(#{n})" in subjects}

    for path in sorted(changes):
        for branch, ref in refs.items():
            original = blob(fa, ref, path)
            if original is None:
                print(f"  {branch}: no {path}, nothing to replace")
                continue
            merged, applied = original, []
            for n, base, head in changes[path]:
                if n.startswith("FAForever/fa#") and int(n[len("FAForever/fa#"):]) in merged_into[branch]:
                    continue
                if n.startswith("local:"):
                    base_bytes, head_bytes = base, head
                else:
                    base_bytes, head_bytes = blob(fa, base, path), blob(fa, head, path)
                if head_bytes is None:
                    raise SystemExit(f"{n} deletes {path}; a deletion can't ship as a replacement")
                if base_bytes is None:
                    base_bytes = b""
                result = merge3(merged, base_bytes, head_bytes)
                if result is None:
                    print(f"  CONFLICT {branch}: {n} on {path}; no replacement for this branch")
                    problems += 1
                    merged = None
                    break
                if result != merged:
                    applied.append(n)
                merged = result
            if merged is None or not applied:
                continue
            key = (path, hashlib.sha256(original).hexdigest())
            if key in variants:
                variants[key][2].append(branch)
            else:
                variants[key] = (merged, applied, [branch])

    files = out / "files"
    if files.exists():
        shutil.rmtree(files)
    lines = [
        "# Written by tools/fa-lua/refresh.py; don't edit by hand.",
        "# <SHA-256 of FAF's file> <game path> <replacement in this archive> <pull requests and local patches> <FAF branches>",
    ]
    for (path, digest), (content, applied, branches) in sorted(variants.items()):
        entry = f"files/{digest[:12]}/{path}"
        target = out / entry
        target.parent.mkdir(parents=True, exist_ok=True)
        target.write_bytes(content)
        prs_text = ",".join(applied)
        lines.append(f"{digest} /{path} {entry} {prs_text} {','.join(branches)}")
    out.mkdir(parents=True, exist_ok=True)
    (out / "manifest.txt").write_bytes(("\n".join(lines) + "\n").encode("utf-8"))
    print(f"{len(variants)} replacements for {len(changes)} files from {len(prs)} pull requests and {len(patches)} local patches")
    return 3 if problems else 0


if __name__ == "__main__":
    sys.exit(main())
