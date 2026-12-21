"""The notes for FAF: which notes FAF's players get, the categories of FAF's changelog, the file a maintainer edits and
the faf-notes.json that FAF's changelog generator reads."""

import json
import os
import re
import sys
import tempfile
import unittest

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))

import faf_notes as faf  # noqa: E402

ROOT = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))

MESSAGES = [
    "fix(sim): units stop at the edge\n\nPlayer-Note: Units stop at the map's edge again.",
    "perf(path): faster paths\n\nPlayer-Note: Big games run faster.",
    "feat(launcher): a sound\n\nPlayer-Note: The launcher plays a sound for a found match.",
    "fix(net): a link\n\nPlayer-Note: In games on our servers, units no longer jump.",
    "fix(render): shadows\n\nPlayer-Note: Shadows no longer flicker.",
    "feat(ui): a panel\n\nPlayer-Note: none",
    "feat(ai): a plan\n\nPlayer-Note: The AI builds more engineers.",
    "fix(android): touch\n\nPlayer-Note: Phones keep the zoom.",
    "perf(sim): again\n\nPlayer-Note: Big games run faster.",
]


class WhatFafGets(unittest.TestCase):
    def test_our_launcher_servers_and_other_systems_are_left_out(self):
        notes = [note for _, note in faf.faf_notes(MESSAGES)]
        self.assertEqual(notes, ["Units stop at the map's edge again.", "Big games run faster.",
                                 "Shadows no longer flicker.", "The AI builds more engineers."])

    def test_a_commit_only_to_our_copy_of_fafs_lua_fixes_is_left_out(self):
        commits = [
            ("fix(ui): orders panel patch\n\nPlayer-Note: A tooltip no longer stays.",
             ["data/fa-lua/patches/ui-orders-keep.patch", "data/fa-lua/files/x/lua/ui/game/orders.lua"]),
            ("fix(ui): score panel\n\nPlayer-Note: The score panel stays quiet.",
             ["data/scfa/lua/ui/game/score.lua", "data/fa-lua/patches/score.patch"]),
            ("fix(ui): input box\n\nPlayer-Note: Input boxes follow the UI scale.", ["src/moho/ui/CMauiEdit.cpp"]),
        ]
        self.assertEqual([note for _, note in faf.faf_notes(commits)],
                         ["The score panel stays quiet.", "Input boxes follow the UI scale."])

    def test_categories_are_fafs(self):
        self.assertEqual(faf.category_for("perf(ui): icons"), "Performance")
        self.assertEqual(faf.category_for("fix(render): shadows"), "Graphics")
        self.assertEqual(faf.category_for("feat(ai): a plan"), "AI")
        self.assertEqual(faf.category_for("fix(sim): edge"), "Bug Fixes")
        self.assertEqual(faf.category_for("feat(ui): panel"), "Features")
        self.assertEqual(faf.category_for("docs: words"), "Other Changes")
        for category in ("Bug Fixes", "Features", "Graphics", "AI", "Performance", "Other Changes"):
            self.assertIn(category, faf.CATEGORIES)

    def test_the_categories_are_those_of_fafs_changelog(self):
        # FAForever/fa changelog/template.md, in its order (Performance has its own snippets there)
        self.assertEqual(faf.CATEGORIES, ("Bug Fixes", "Balance", "Features", "Graphics", "AI", "Performance",
                                          "Other Changes"))


class TheFile(unittest.TestCase):
    def test_a_draft_reads_back(self):
        text = faf.render("2026.12.005", "2026.12.004", faf.faf_notes(MESSAGES))
        parts = faf.parse(text)
        self.assertEqual(parts["previous"], "2026.12.004")
        self.assertEqual([title for title, _ in parts["summary"]], ["Bug Fixes", "Graphics", "AI", "Performance"])
        self.assertEqual(dict(parts["details"])["Speed"], ["Big games run faster."])

    def test_a_cut_summary_and_a_wrapped_note(self):
        parts = faf.parse("# Summary\n\n## Bug Fixes\n\n- Units stop\n  at the edge.\n\n## Graphics\n\n"
                          "# All changes since 2026.12.004\n\n## Gameplay\n\n- Units stop at the edge.\n")
        self.assertEqual(parts["summary"], [("Bug Fixes", ["Units stop at the edge."])])
        self.assertEqual(parts["details"], [("Gameplay", ["Units stop at the edge."])])

    def test_a_summary_heading_fafs_changelog_lacks_is_refused(self):
        with self.assertRaisesRegex(ValueError, "not one of FAF's categories"):
            faf.parse("# Summary\n\n## Speed\n\n- Faster.\n")

    def test_a_note_outside_a_section_is_refused(self):
        with self.assertRaisesRegex(ValueError, "outside a section"):
            faf.parse("# Summary\n\n- Faster.\n")
        with self.assertRaisesRegex(ValueError, "neither"):
            faf.parse("# Notes\n")


class TheJson(unittest.TestCase):
    def test_json_and_markdown(self):
        with tempfile.TemporaryDirectory() as folder:
            source = os.path.join(folder, "2026.12.005.md")
            with open(source, "w", encoding="utf-8") as f:
                f.write("# Summary\n\n## Performance\n\n- Big games run faster.\n\n# All changes since 2026.12.004\n\n"
                        "## Speed\n\n- Big games run faster.\n- Replays load sooner.\n")
            out, markdown = os.path.join(folder, "faf-notes.json"), os.path.join(folder, "faf-notes.md")
            self.assertEqual(faf.main(["json", "--tag", "2026.12.005", "--in", source, "--out", out,
                                       "--markdown", markdown]), 0)
            with open(out, encoding="utf-8") as f:
                data = json.load(f)
            self.assertEqual(data["tag"], "2026.12.005")
            self.assertEqual(data["previous"], "2026.12.004")
            self.assertEqual(data["release_url"], "https://github.com/Draiget/scfa-re/releases/tag/2026.12.005")
            self.assertEqual(data["summary"], [{"category": "Performance", "notes": ["Big games run faster."]}])
            self.assertEqual(data["details"][0]["notes"], ["Big games run faster.", "Replays load sooner."])
            with open(markdown, encoding="utf-8") as f:
                text = f.read()
            self.assertIn("### Performance\n\n- Big games run faster.\n", text)
            self.assertIn("<details><summary>All changes since 2026.12.004</summary>", text)


class TheDraft(unittest.TestCase):
    def test_a_draft_to_a_bare_file_name_as_the_release_job_writes_it(self):
        # The release job drafts into its working folder: `--out faf-draft.md`
        with tempfile.TemporaryDirectory() as folder:
            here = os.getcwd()
            os.chdir(folder)
            try:
                self.assertEqual(faf.main(["draft", "--sha", "HEAD", "--previous", "HEAD", "--tag", "2026.12.999",
                                           "--out", "faf-draft.md"]), 0)
                with open("faf-draft.md", encoding="utf-8") as f:
                    parts = faf.parse(f.read())
            finally:
                os.chdir(here)
        self.assertEqual(parts["previous"], "HEAD")


class PreviousRelease(unittest.TestCase):
    def test_a_release_published_with_faf_notes_counts_without_a_committed_file(self):
        # auto_changelog sends the draft without committing tools/release/faf/<tag>.md
        tags = [t for t in faf.changelog.git("tag", "--merged", "HEAD", "--sort=-creatordate").split()
                if faf.changelog.RELEASE_TAG_RE.match(t)]
        if len(tags) < 2:
            self.skipTest("needs two release tags in this clone")
        asked = []
        found = faf.previous_faf_release("HEAD", published=lambda tag: asked.append(tag) or tag == tags[1])
        self.assertEqual(found, tags[1])
        self.assertEqual(asked[:2], tags[:2])
        self.assertIsNone(faf.previous_faf_release("HEAD", published=lambda tag: False)
                          if not any(faf.changelog.git_ok("cat-file", "-e", "HEAD:tools/release/faf/%s.md" % t)
                                     for t in tags) else None)


class TheWorkflow(unittest.TestCase):
    def setUp(self):
        with open(os.path.join(ROOT, ".github", "workflows", "nightly-release.yml"), encoding="utf-8") as f:
            self.text = f.read()

    def test_a_faf_develop_release_needs_its_notes_for_faf(self):
        plan = self.text[self.text.index("\n  plan:"):self.text.index("\n  build:")]
        self.assertIn('git cat-file -e "$sha:tools/release/faf/$tag.md"', plan)
        self.assertIn('FAF_DEVELOP: ${{ inputs.faf_develop', plan)

    def test_the_release_attaches_and_lists_them(self):
        release = self.text[self.text.index("\n  release:"):self.text.index("\n  retry:")]
        notes = release.index("tools/release/faf_notes.py json")
        self.assertLess(notes, release.index("sha256sum"))
        self.assertRegex(release, r"sha256sum [^\n]*faf-notes\.\*")
        self.assertRegex(release[release.index("gh release create"):], r"zips/faf-notes\.\*")


if __name__ == "__main__":
    unittest.main()
