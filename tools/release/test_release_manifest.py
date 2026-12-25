"""release.json's channel: a release can be marked for FAF Develop, which FAF's deploy job requires (issue #704)."""

import os
import sys
import unittest
from unittest import mock

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))

import nightly_notes
import release_manifest  # noqa: E402

ROOT = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))


class Channel(unittest.TestCase):
    def test_a_nightly_tag_is_nightly(self):
        self.assertEqual(release_manifest.release_channel("2026.12.010-nightly", ""), "nightly")

    def test_a_release_tag_is_release(self):
        self.assertEqual(release_manifest.release_channel("2026.12.011", ""), "release")

    def test_a_release_can_be_marked_for_faf_develop(self):
        self.assertEqual(release_manifest.release_channel("2026.12.011", "faf-develop"), "faf-develop")

    def test_a_nightly_cannot_be_marked(self):
        with self.assertRaises(SystemExit):
            release_manifest.release_channel("2026.12.010-nightly", "faf-develop")

    def test_an_unknown_mark_is_refused(self):
        with self.assertRaises(SystemExit):
            release_manifest.release_channel("2026.12.011", "faf")

    def test_the_updater_finds_only_the_package_that_every_computer_runs(self):
        everybody = {
            "scfa-engine-1-x64.zip",
            "scfa-engine-1-linux-x64.tar.gz",
            "scfa-engine-1-android-arm64.apk",
            "scfa-engine-1-macos-arm64.zip",
        }
        newer = {"scfa-engine-1-x64-x86-64-v3.zip", "scfa-engine-1-linux-x64-x86-64-v3.tar.gz"}
        sums = dict.fromkeys(everybody | newer, "0" * 64)
        files = release_manifest.build("2026.12.001", "0" * 40, sums, "nowhere", None, None, release_manifest.ROOT)[
            "files"
        ]
        self.assertEqual({name for name, entry in files.items() if "package" in entry}, everybody)
        told = nightly_notes.for_newer_processors(
            "1", "\n".join("%s  %s" % (each, name) for name, each in sums.items())
        )
        self.assertEqual(set(told), {(name, "x86-64-v3") for name in newer})

    def test_no_package_is_published_that_nobody_played(self):
        for name in ("scfa-engine-1-x86-unproved.zip", "scfa-engine-1-linux-x64-x86-64-v3-unproved.tar.gz"):
            with self.subTest(name), self.assertRaisesRegex(SystemExit, name):
                release_manifest.build("1", "0" * 40, {name: "0" * 64}, "nowhere", None, None, release_manifest.ROOT)
            with self.subTest("before anything is signed: " + name), self.assertRaisesRegex(SystemExit, name):
                release_manifest.refuse_unproved(["zips/scfa-engine-1-x64.zip", "zips/" + name])
        release_manifest.refuse_unproved(["zips/scfa-engine-1-x64.zip", "zips/scfa-re-setup.exe"])

    def test_the_notes_open_with_the_name_of_the_game_and_not_of_the_command(self):
        file = mock.mock_open()
        with (
            mock.patch.object(nightly_notes, "player_notes", return_value=["- A note."]),
            mock.patch("builtins.open", file),
        ):
            nightly_notes.write_player_notes("notes.md", "2026.12.011", "2026.12.010", "0" * 40)
        self.assertEqual(file().write.call_args.args[0], "## scfa-re 2026.12.011\n\n- A note.\n")

    def test_the_notes_say_what_a_player_of_the_mac_app_needs(self):
        app = nightly_notes.macos_app("1")
        unchecked = "\n".join(nightly_notes.macos_lines("1", app, False))
        self.assertIn("**Open Anyway**", unchecked)
        self.assertIn("https://support.apple.com/", unchecked)
        for harm in ("spctl", "xattr", "sudo", "quarantine"):  # never tell anybody to switch the protection off
            self.assertNotIn(harm, unchecked)
        self.assertNotIn("Open Anyway", "\n".join(nightly_notes.macos_lines("1", app, True)))
        self.assertIn("no Mac app", "\n".join(nightly_notes.macos_lines("1", "", False)))

    def test_the_manifest_carries_the_mark(self):
        manifest = release_manifest.build("2026.12.011", "0" * 40, {}, ROOT, None, None, ROOT, "faf-develop")
        self.assertEqual(manifest["channel"], "faf-develop")


if __name__ == "__main__":
    unittest.main()
