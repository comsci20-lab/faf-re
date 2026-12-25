"""Tests for index.py: the index of docs/ and the page written from it."""

import json
import unittest

import index

DATA = {
    "about": "Every page.",
    "groups": [
        {
            "title": "Start here",
            "folder": "guide",
            "about": "What it is.",
            "pages": [
                {"file": "guide/BUILDING.md", "kind": "guide", "about": "Which command | to use."},
            ],
        },
        {
            "title": "Rules",
            "folder": "rules",
            "about": "What holds.",
            "pages": [
                {"file": "rules/", "kind": "reference", "about": "The rules."},
            ],
        },
    ],
}


class Problems(unittest.TestCase):
    def test_a_whole_index_has_none(self):
        self.assertEqual(index.problems(DATA, ["guide/BUILDING.md", "rules/a.md"], exists=lambda _: True), [])

    def test_a_page_in_no_group_and_a_listed_page_that_is_gone_are_named(self):
        pages = ["guide/BUILDING.md", "guide/NEW.md"]
        found = index.problems(DATA, pages, exists=lambda path: not path.endswith("BUILDING.md"))
        self.assertIn("guide/NEW.md is in no group of docs/index.json", found)
        self.assertIn("guide/BUILDING.md is listed and does not exist", found)

    def test_a_page_outside_the_folders_is_named(self):
        found = index.problems(DATA, ["LOOSE.md", "other/A.md"], exists=lambda _: True)
        self.assertIn("LOOSE.md lies directly in docs/; a page belongs in its subject's folder", found)
        self.assertIn("other/A.md: docs/index.json has no group for the folder other/", found)

    def test_a_page_listed_under_another_folder_is_named(self):
        data = {"groups": [{"folder": "guide", "pages": [{"file": "rules/A.md", "kind": "guide", "about": "x"}]}]}
        found = index.problems(data, [], exists=lambda _: True)
        self.assertEqual(found, ["rules/A.md is in the group of guide/ and lies outside it"])

    def test_a_page_listed_twice_an_unknown_kind_and_a_missing_sentence_are_named(self):
        pages = [
            {"file": "A.md", "kind": "essay", "about": "x"},
            {"file": "A.md", "kind": "guide", "about": " "},
        ]
        found = index.problems({"groups": [{"pages": pages}]}, [], exists=lambda _: True)
        self.assertEqual(len(found), 3)
        self.assertIn("A.md is listed twice", found)
        self.assertTrue(any("has kind 'essay'" in text for text in found))
        self.assertIn("A.md has no sentence about it", found)


class Written(unittest.TestCase):
    def setUp(self):
        self.data = index.with_titles(DATA, title=lambda path: "How to build" if path.endswith(".md") else "rules/")

    def test_each_page_gets_its_title_and_the_file_keeps_one_page_on_a_line(self):
        self.assertEqual(self.data["groups"][0]["pages"][0]["title"], "How to build")
        text = index.dump(self.data)
        self.assertEqual(json.loads(text), self.data)
        self.assertIn('    {"file": "guide/BUILDING.md", "title": "How to build", "kind": "guide", ', text)
        self.assertIn('   "folder": "guide",', text)
        self.assertEqual(
            index.dump(index.with_titles(json.loads(text), title=lambda _: "x")).count("\n"), text.count("\n")
        )

    def test_the_page_lists_each_group_with_its_pages_and_the_data_files(self):
        text = index.render_page(self.data)
        self.assertIn("| [Start here](#start-here) | [`guide/`](guide/) | What it is. |", text)
        self.assertIn("Folder: [`guide/`](guide/). What it is.", text)
        row = "| [How to build](guide/BUILDING.md) | `BUILDING.md` | Which command \\| to use. <sub>guide</sub> |"
        self.assertIn(row, text)
        self.assertIn("| [rules/](rules/) | `rules/` | The rules. <sub>reference</sub> |", text)
        self.assertIn("[index.json](index.json)", text)


if __name__ == "__main__":
    unittest.main()
