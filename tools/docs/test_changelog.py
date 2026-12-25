"""The changelog: entries from the commits' notes with their types, the pages made from a version's data, and that the
pages in the repository are the ones their data makes."""

import os
import sys
import unittest

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))

import changelog

DATA = {
    "version": "2026.12.005",
    "date": "2026-12-24",
    "previous": "2026.12.004",
    "commit": "0123456789abcdef0123456789abcdef01234567",
    "areas": [
        {
            "name": "Graphics",
            "intro": "On Direct3D 12 and Vulkan.",
            "entries": [
                {"type": "fixed", "text": "Shadows stay sharp.", "commits": ["abc1234"]},
                {"type": "note", "text": "Drawing only."},
                {"type": "new", "text": "**A sky.** With clouds."},
            ],
        },
        {"name": "Speed", "entries": [{"type": "faster", "text": "Big games."}]},
    ],
}


def area(areas, name):
    return next(a["entries"] for a in areas if a["name"] == name)


class FromCommits(unittest.TestCase):
    def test_the_commit_types_the_entry_and_its_scope_picks_the_area(self):
        areas = changelog.entries_from_messages(
            [
                ("a1", "feat(render): sky\n\nPlayer-Note: A sky with clouds."),
                ("b2", "fix(render): shadows\n\nPlayer-Note: Shadows stay sharp."),
                ("c3", "perf(render): fewer draws\n\nPlayer-Note: Big battles draw faster."),
            ]
        )
        self.assertEqual([a["name"] for a in areas], ["Speed", "Graphics"])
        self.assertEqual(
            area(areas, "Graphics"),
            [
                {"type": "new", "text": "A sky with clouds.", "commits": ["a1"]},
                {"type": "fixed", "text": "Shadows stay sharp.", "commits": ["b2"]},
            ],
        )
        self.assertEqual(area(areas, "Speed")[0]["type"], "faster")

    def test_a_type_in_brackets_wins_over_the_commits(self):
        areas = changelog.entries_from_messages([("a1", "feat(ui): menu\n\nPlayer-Note: [removed] The old menu.")])
        self.assertEqual(area(areas, "Interface"), [{"type": "removed", "text": "The old menu.", "commits": ["a1"]}])

    def test_none_is_left_out_and_a_repeated_note_is_listed_once(self):
        areas = changelog.entries_from_messages(
            [
                ("a1", "perf(sim): a\n\nPlayer-Note: Big games run faster."),
                ("b2", "fix(ui): b\n\nPlayer-Note: none"),
                ("c3", "perf(path): c\n\nPlayer-Note: Big games run faster."),
            ]
        )
        self.assertEqual(
            areas,
            [{"name": "Speed", "entries": [{"type": "faster", "text": "Big games run faster.", "commits": ["a1"]}]}],
        )

    def test_an_api_note_goes_under_the_lua_api_whatever_the_scope(self):
        areas = changelog.entries_from_messages(
            [
                ("a1", "feat(render): lights\n\nPlayer-Note: none\nApi-Note: CreateLight takes a colour table."),
            ]
        )
        self.assertEqual(
            areas,
            [
                {
                    "name": changelog.API_AREA,
                    "entries": [{"type": "new", "text": "CreateLight takes a colour table.", "commits": ["a1"]}],
                }
            ],
        )

    def test_a_squash_merge_gives_each_of_its_notes(self):
        message = "feat(ui): panel (#1)\n\n* one\n\nPlayer-Note: One.\n\n* two\n\nPlayer-Note: [fixed] Two."
        self.assertEqual(
            [e["type"] for e in area(changelog.entries_from_messages([("a1", message)]), "Interface")], ["new", "fixed"]
        )


class Pages(unittest.TestCase):
    def test_the_page_lists_each_area_with_new_first_and_remarks_last(self):
        text = changelog.render_page(DATA)
        graphics = text[text.index("## Graphics") : text.index("## Speed")]
        self.assertIn("On Direct3D 12 and Vulkan.", graphics)
        self.assertLess(graphics.index("**A sky.**"), graphics.index("Shadows stay sharp."))
        self.assertLess(graphics.index("Shadows stay sharp."), graphics.index("- Drawing only."))
        fixed = '<img src="badges/fixed.svg" alt="Fixed" height="18" align="absmiddle">'
        link = '<a href="https://github.com/Draiget/scfa-re/commit/abc1234" title="Commit abc1234">'
        self.assertIn("- %s Shadows stay sharp. %s<img src=\"badges/commit.svg\"" % (fixed, link), graphics)

    def test_an_entry_of_several_commits_links_each_by_its_hash(self):
        entry = {"type": "new", "text": "A sky.", "commits": ["abc1234def", "0123456789"]}
        text = changelog.render_page(dict(DATA, areas=[{"name": "Graphics", "entries": [entry]}]))
        both = "[`abc1234`](https://github.com/Draiget/scfa-re/commit/abc1234def), [`0123456`]("
        self.assertIn(
            'A sky. <img src="badges/commit.svg" alt="commit list" height="14" align="absmiddle"> ' + both, text
        )

    def test_a_commit_that_is_no_hash_is_a_problem(self):
        entry = {"type": "new", "text": "A sky.", "commits": ["see the log"]}
        found = changelog.problems(dict(DATA, areas=[{"name": "Graphics", "entries": [entry]}]))
        self.assertEqual(found, ["commit 'see the log' in Graphics is not a hash"])

    def test_the_page_counts_each_type(self):
        self.assertEqual(changelog.counts(DATA), {"new": 1, "faster": 1, "fixed": 1})
        self.assertIn(
            'alt="New" height="18" align="absmiddle"> 1 &nbsp; <img src="badges/faster.svg"',
            changelog.render_page(DATA),
        )

    def test_the_list_of_versions_has_the_summary_or_the_bold_sentences(self):
        self.assertIn("| A sky. |", changelog.render_index([DATA]))
        self.assertIn("| Sky and speed. |", changelog.render_index([dict(DATA, summary="Sky and speed.")]))

    def test_the_release_page_needs_no_file_of_the_repository(self):
        text = changelog.render_body(DATA)
        self.assertTrue(text.startswith("## What changed since 2026.12.004\n"))
        self.assertIn("- ![New](https://img.shields.io/badge/New-1a7f37) **A sky.** With clouds.", text)
        self.assertNotIn("badges/", text)
        self.assertNotIn("abc1234", text)

    def test_a_long_list_stops_and_links_its_page(self):
        text = changelog.render_body(DATA, 150)
        self.assertLess(len(text), 400)
        self.assertRegex(text, r"\d more in \[the changelog\]\(.*/docs/changelog/2026\.12\.005\.md\)")

    def test_a_version_without_notes_says_so(self):
        self.assertIn("No player-facing changes.", changelog.render_body(dict(DATA, areas=[])))


class PullRequestOfACommit(unittest.TestCase):
    def test_a_title_that_ends_with_a_number_gives_the_entry_its_pull_request(self):
        areas = changelog.entries_from_messages(
            [
                ("a1", "feat(ui): a new panel (#722)\n\nPlayer-Note: A new panel."),
                ("b2", "fix(ui): x\n\nPlayer-Note: Fixed."),
            ]
        )
        entries = [entry for area in areas for entry in area["entries"]]
        self.assertEqual([entry.get("pulls") for entry in entries], [[722], None])

    def test_the_page_links_it_once(self):
        self.assertEqual(
            changelog.pull_links({"text": "A new panel.", "pulls": [722]}),
            " [#722](https://github.com/Draiget/scfa-re/pull/722)",
        )
        self.assertEqual(changelog.pull_links({"text": "A new panel (#722).", "pulls": [722]}), "")

    def test_a_pull_request_that_is_no_number_is_named(self):
        data = {
            "version": "next",
            "date": "2026-12-24",
            "commit": "a1",
            "areas": [{"name": "Interface", "entries": [{"type": "new", "text": "A panel.", "pulls": ["722"]}]}],
        }
        self.assertIn("pull request '722' in Interface is not a number", changelog.problems(data))


class AfterARebase(unittest.TestCase):
    def test_words_written_by_hand_stay_and_commits_that_are_gone_leave(self):
        kept = [
            {
                "name": "Speed",
                "entries": [
                    {"type": "faster", "text": "Reworded by hand.", "commits": ["a1b2c3d4e"]},
                    {"type": "faster", "text": "Of a commit that was rebased.", "commits": ["0ld0ld0ld"]},
                    {"type": "note", "text": "Written by hand."},
                ],
            }
        ]
        fresh = [
            {
                "name": "Speed",
                "entries": [
                    {"type": "faster", "text": "As the commit says.", "commits": ["a1b2c3d4e5"]},
                    {"type": "faster", "text": "Of a commit that was rebased.", "commits": ["new1new1n"]},
                ],
            },
            {"name": "Interface", "entries": [{"type": "new", "text": "A panel.", "commits": ["f00f00f00"]}]},
        ]
        made = changelog.carried(kept, fresh)
        self.assertEqual(
            [(area["name"], [(entry["text"], entry.get("commits")) for entry in area["entries"]]) for area in made],
            [
                (
                    "Speed",
                    [
                        ("Reworded by hand.", ["a1b2c3d4e"]),
                        ("Written by hand.", None),
                        ("Of a commit that was rebased.", ["new1new1n"]),
                    ],
                ),
                ("Interface", [("A panel.", ["f00f00f00"])]),
            ],
        )


class NotReleasedYet(unittest.TestCase):
    def test_a_number_links_its_pull_request_and_code_and_links_stay(self):
        made = changelog.linked("Fixed (#479), see [#12](x), `#5` and <a href=\"y#1\">this</a>.")
        self.assertIn("([#479](%s/issues/479))" % changelog.REPO, made)
        self.assertIn("[#12](x), `#5` and <a href=\"y#1\">this</a>", made)

    def test_the_page_of_a_version_links_the_numbers_and_the_release_page_keeps_them(self):
        data = dict(DATA, areas=[{"name": "Speed", "entries": [{"type": "faster", "text": "Big games (#7)."}]}])
        self.assertIn("[#7](%s/issues/7)" % changelog.REPO, changelog.render_page(data))
        self.assertIn("Big games (#7).", changelog.render_body(data))

    def test_new_notes_are_added_to_their_areas_and_a_reworded_entry_is_kept(self):
        kept = [{"name": "Speed", "entries": [{"type": "faster", "text": "Reworded by hand.", "commits": ["a1"]}]}]
        more = [
            {"name": "Graphics", "entries": [{"type": "new", "text": "A sky."}]},
            {
                "name": "Speed",
                "entries": [{"type": "faster", "text": "Reworded by hand."}, {"type": "fixed", "text": "B"}],
            },
        ]
        made = changelog.merged(kept, more)
        self.assertEqual(sorted(a["name"] for a in made), ["Graphics", "Speed"])
        self.assertEqual([e["text"] for e in area(made, "Speed")], ["Reworded by hand.", "B"])
        self.assertEqual(kept[0]["entries"][0]["commits"], ["a1"])
        self.assertEqual(len(kept[0]["entries"]), 1)

    def test_the_list_of_new_lua_functions_is_written_again(self):
        areas = [{"name": "Lua API and mods", "entries": [{"type": "new", "text": "2 new", "made": "lua"}]}]
        self.assertEqual(changelog.without_lua_list(areas), [])

    def test_its_page_and_row_say_so_in_words(self):
        data = dict(DATA, version=changelog.NEXT)
        self.assertEqual(changelog.problems(data), [])
        page = changelog.render_page(data)
        self.assertIn("# scfa-re: not released yet", page)
        self.assertIn("compare/2026.12.004...master", page)
        self.assertNotIn("releases/tag", page)
        self.assertIn("| [**Not released yet**](next.md) |", changelog.render_index([data]))


class Data(unittest.TestCase):
    def test_a_sound_file_has_no_problems(self):
        self.assertEqual(changelog.problems(DATA), [])

    def test_an_unknown_type_an_empty_text_and_a_bad_version_are_named(self):
        broken = dict(DATA, version="soon", areas=[{"name": "Speed", "entries": [{"type": "quicker", "text": " "}]}])
        found = "; ".join(changelog.problems(broken))
        for part in ("version 'soon'", "type 'quicker'", "without text"):
            self.assertIn(part, found)

    def test_the_pages_in_the_repository_are_the_ones_their_data_makes(self):
        for path, text in changelog.pages(changelog.versions()).items():
            with open(path, encoding="utf-8") as f:  # as text: a Windows checkout has its own line ends
                self.assertEqual(f.read(), text, "%s: run `python tools/docs/changelog.py render`" % path)


if __name__ == "__main__":
    unittest.main()
