"""refresh.py on a small made-up FAF clone: local patches, merge conflicts, and pull requests a branch already has."""

import contextlib
import difflib
import io
import pathlib
import subprocess
import sys
import tempfile
import unittest

sys.path.insert(0, str(pathlib.Path(__file__).resolve().parent))
import refresh  # noqa: E402

PATH = "lua/ui/game/panel.lua"
BASE = b"".join(b"line %d\n" % n for n in range(1, 31))


def git(repo, *args, data=None):
    result = subprocess.run(
        ["git", "-C", str(repo), "-c", "core.autocrlf=false", *args], input=data, capture_output=True, check=True
    )
    return result.stdout.decode().strip()


def commit(repo, content, message, parent=None):
    """A commit holding PATH with `content`, on top of `parent`; its hash."""
    (repo / PATH).parent.mkdir(parents=True, exist_ok=True)
    (repo / PATH).write_bytes(content)
    git(repo, "add", PATH)
    tree = git(repo, "write-tree")
    args = ["commit-tree", tree, "-m", message] + (["-p", parent] if parent else [])
    return git(repo, *args)


class RefreshTest(unittest.TestCase):
    def setUp(self):
        self.tmp = tempfile.TemporaryDirectory()
        root = pathlib.Path(self.tmp.name)
        self.fa = root / "fa"
        self.fa.mkdir()
        git(self.fa, "init", "-q")
        git(self.fa, "config", "user.email", "test@example.invalid")
        git(self.fa, "config", "user.name", "test")
        self.base = commit(self.fa, BASE, "base")
        # deploy/faf: an older release whose file differs from develop's near the end
        faf = commit(self.fa, BASE.replace(b"line 28\n", b"line 28 release\n"), "release")
        for branch, ref in (("develop", self.base), ("deploy/fafdevelop", self.base), ("deploy/fafbeta", self.base),
                            ("deploy/faf", faf)):
            git(self.fa, "update-ref", f"refs/remotes/origin/{branch}", ref)
        self.out = root / "fa-lua"
        (self.out / "patches").mkdir(parents=True)
        self.saved_out = refresh.OUT
        refresh.OUT = self.out

    def tearDown(self):
        refresh.OUT = self.saved_out
        self.tmp.cleanup()

    def write_patch(self, name, new):
        """data/fa-lua/patches/<name>.patch changing PATH from BASE to `new`."""
        old = BASE.decode().splitlines(keepends=True)
        diff = "".join(difflib.unified_diff(old, new.decode().splitlines(keepends=True), "a/" + PATH, "b/" + PATH))
        text = f"# base: {self.base}\n" + diff
        (self.out / "patches" / f"{name}.patch").write_text(text, encoding="utf-8", newline="\n")

    def run_refresh(self, sources):
        (self.out / "sources.txt").write_text(sources, encoding="utf-8")
        argv = sys.argv
        sys.argv = ["refresh.py", "--fa", str(self.fa), "--no-fetch"]
        try:
            with contextlib.redirect_stdout(io.StringIO()) as printed:
                code = refresh.main()
        finally:
            sys.argv = argv
        return code, printed.getvalue()

    def manifest(self):
        lines = (self.out / "manifest.txt").read_text(encoding="utf-8").splitlines()
        return [line.split() for line in lines if not line.startswith("#")]

    def test_local_patch_is_merged_into_every_branch(self):
        self.write_patch("faster", BASE.replace(b"line 3\n", b"line 3 faster\n"))
        code, _ = self.run_refresh("patch:faster # a comment\n")
        self.assertEqual(code, 0)
        entries = self.manifest()
        # develop's three branches share one file, deploy/faf has its own
        self.assertEqual(len(entries), 2)
        for digest, game_path, entry, sources, branches in entries:
            self.assertEqual(game_path, "/" + PATH)
            self.assertEqual(sources, "local:faster")
            content = (self.out / entry).read_bytes()
            self.assertIn(b"line 3 faster\n", content)
            if "deploy/faf" == branches:
                self.assertIn(b"line 28 release\n", content)

    def test_conflicting_patch_is_left_out_with_exit_3(self):
        self.write_patch("clash", BASE.replace(b"line 28\n", b"line 28 ours\n"))
        code, printed = self.run_refresh("patch:clash\n")
        self.assertEqual(code, 3)
        self.assertIn("CONFLICT deploy/faf: local:clash", printed)
        self.assertEqual([e[4] for e in self.manifest()], ["deploy/fafbeta,deploy/fafdevelop,develop"])

    def test_pull_request_a_branch_has_merged_is_skipped(self):
        # pull request 7 changes line 5; develop has it squash-merged ("(#7)") and changed the line again after
        pr = commit(self.fa, BASE.replace(b"line 5\n", b"line 5 pr\n"), "pr 7", self.base)
        git(self.fa, "update-ref", "refs/fa-lua/pr/7", pr)
        merged = commit(self.fa, BASE.replace(b"line 5\n", b"line 5 pr\n"), "Do the thing (#7)", self.base)
        later = commit(self.fa, BASE.replace(b"line 5\n", b"line 5 later\n"), "Change it again", merged)
        git(self.fa, "update-ref", "refs/remotes/origin/develop", later)
        code, printed = self.run_refresh("7\n")
        self.assertEqual(code, 0, printed)
        branches = {e[4] for e in self.manifest()}
        self.assertNotIn("develop", ",".join(branches).split(","))
        self.assertIn("deploy/faf", ",".join(branches).split(","))

    def test_patch_without_base_line_is_refused(self):
        (self.out / "patches" / "bad.patch").write_text("diff --git a/x b/x\n", encoding="utf-8")
        with self.assertRaises(SystemExit):
            self.run_refresh("patch:bad\n")


if __name__ == "__main__":
    unittest.main()
