"""What the release's texts share: the heading a commit's note goes under, a note's type, and the next release tag."""

import datetime
import os
import sys
import unittest

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))

import changelog_draft as draft  # noqa: E402


class Headings(unittest.TestCase):
    def test_perf_is_speed_whatever_its_scope(self):
        self.assertEqual(draft.heading_for("perf(ui): icons draw in one call"), "Speed")

    def test_scope_picks_the_heading(self):
        self.assertEqual(draft.heading_for("feat(launcher): a sound for a found match"), "Launcher")
        self.assertEqual(draft.heading_for("fix(sim): units stop at the edge"), "Gameplay")
        self.assertEqual(draft.heading_for("fix(diagnostics,android): a crash leaves where"), "Crash and desync reports")

    def test_unknown_scope_or_no_type_is_other(self):
        self.assertEqual(draft.heading_for("fix(weird): something"), draft.OTHER)
        self.assertEqual(draft.heading_for("Merge pull request #1"), draft.OTHER)


class NoteTypes(unittest.TestCase):
    def test_a_leading_type_in_brackets_names_the_type(self):
        self.assertEqual(draft.split_type("[removed] The old menu.", "new"), ("removed", "The old menu."))
        self.assertEqual(draft.split_type("[Changed]\tIt waits.", "new"), ("changed", "It waits."))

    def test_without_one_the_type_is_the_commits(self):
        self.assertEqual(draft.split_type("Shadows stay sharp.", "fixed"), ("fixed", "Shadows stay sharp."))
        self.assertEqual(draft.split_type("[sic] is no type.", "fixed"), ("fixed", "[sic] is no type."))

    def test_lists_without_badges_drop_it(self):
        self.assertEqual(draft.strip_type("[faster] Big games."), "Big games.")


class NextTag(unittest.TestCase):
    def test_counts_releases_and_nightlies_of_the_month(self):
        today = datetime.datetime(2026, 12, 17, tzinfo=datetime.timezone.utc)
        tags = ["2026.12.003", "2026.12.004-nightly", "2026.11.016", "2026.12.17.001"]
        self.assertEqual(draft.next_tag(tags, today), "2026.12.005")

    def test_first_of_the_month(self):
        today = datetime.datetime(2027, 1, 2, tzinfo=datetime.timezone.utc)
        self.assertEqual(draft.next_tag(["2026.12.005"], today), "2027.01.001")


if __name__ == "__main__":
    unittest.main()
