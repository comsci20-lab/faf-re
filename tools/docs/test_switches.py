"""Tests for switches.py: reading the tables of docs/reference/SWITCHES.md and writing the short pages by area."""

import unittest

import switches

TEXT = """# Switches

| Switch | Default | At startup | Applies | What it does |
|---|---|---|---|---|
| `ren_Water` / `ren_WaterFoam` | 1 / 50 | `/con` | live | Water (see [here](SWITCHES.md)). Costs 4 % (on `a|b`). |
| `sim_Workers` | 4 | `/simworkers N` | live | Sim worker threads; 0 runs every phase serially. |
| `/borderless` | off | command line | startup | Full screen without a mode change |

## Shared cache

| Folder | Holds |
|---|---|
| `built/` | what a build made |

## Server mode

| Switch | Default | What it does |
|---|---|---|
| `/connectserver host:port` | - | Joins a game server. |
| `SCFA_SERVER_TOKEN` | - | The token a server asks for. |
"""


class Parse(unittest.TestCase):
    def setUp(self):
        self.rows = switches.parse(TEXT)

    def test_a_row_keeps_its_names_and_columns_and_a_bar_inside_code_stays_in_its_cell(self):
        water = self.rows[0]
        self.assertEqual(water["names"], ["ren_Water", "ren_WaterFoam"])
        self.assertEqual((water["default"], water["startup"], water["applies"]), ("1 / 50", "`/con`", "live"))
        self.assertTrue(water["text"].endswith("Costs 4 % (on `a|b`)."))

    def test_a_variable_goes_by_its_prefix_and_a_flag_by_its_heading(self):
        areas = {row["names"][0]: (row["kind"], row["area"]) for row in self.rows}
        self.assertEqual(areas["ren_Water"], ("console variable", "Graphics"))
        self.assertEqual(areas["sim_Workers"], ("console variable", "Simulation"))
        self.assertEqual(areas["/borderless"], ("start-up flag", switches.OTHER))
        self.assertEqual(areas["/connectserver host:port"], ("start-up flag", "Server"))
        self.assertEqual(areas["SCFA_SERVER_TOKEN"], ("environment variable", "Server"))

    def test_a_table_of_something_else_is_left_out(self):
        self.assertNotIn("built/", [row["names"][0] for row in self.rows])

    def test_a_graphics_switch_has_its_group(self):
        self.assertEqual(self.rows[0]["group"], "Water")
        self.assertEqual(switches.group_of("ren_GpuUploadRing"), switches.RENDERER)
        self.assertIsNone(switches.group_of("sim_Workers"))


class Pages(unittest.TestCase):
    def test_the_first_sentence_ends_outside_brackets_and_code(self):
        self.assertEqual(
            switches.short("Water (see [here](SWITCHES.md)). Costs 4 % of a frame."),
            "Water (see [here](SWITCHES.md))",
        )
        self.assertEqual(
            switches.short("Sim worker threads in the game; 0 runs it serially."), "Sim worker threads in the game"
        )
        self.assertEqual(switches.short("Short one."), "Short one")

    def test_a_table_is_two_columns_with_the_facts_on_a_small_line_and_keeps_its_links(self):
        lines = switches.table(switches.parse(TEXT)[:1])
        self.assertEqual(lines[0], "| Switch | What it does |")
        self.assertEqual(
            lines[2],
            "| `ren_Water`<br>`ren_WaterFoam` | Water (see [here](SWITCHES.md))"
            "<br><sub>Default: 1 / 50 · At start: `/con` · Applies: live</sub> |",
        )

    def test_a_link_to_a_document_that_is_gone_keeps_its_words(self):
        self.assertEqual(
            switches.relink("see [the old page](NO_SUCH_PAGE.md#part), [this](SWITCHES.md#x) and [below](#y)"),
            "see the old page, [this](SWITCHES.md#x) and [below](SWITCHES.md#y)",
        )

    def test_a_row_without_facts_has_no_small_line(self):
        row = {"names": ["/x"], "default": "-", "startup": "", "applies": "", "text": "Does a thing."}
        self.assertEqual(switches.table([row])[2], "| `/x` | Does a thing |")

    def test_the_index_names_each_area_without_a_count(self):
        text = switches.render_index(switches.parse(TEXT))
        self.assertIn("| [Graphics](switches-graphics.md) | water |", text)
        self.assertIn("| [Server](switches-server.md) | `/connectserver host:port`", text)


if __name__ == "__main__":
    unittest.main()
