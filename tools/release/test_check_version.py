"""Tests of check_version.py: python -m unittest discover -s tools/release -p "test_*.py" """

import io
import os
import struct
import sys
import tarfile
import tempfile
import unittest
import zipfile
from unittest import mock

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))

import check_version  # noqa: E402

TAG = "2026.11.017"


def program(version, describe=None, resource=None, numbers=None):
    """Bytes of a game program as far as the check reads them: label, git description, version resource."""
    return (b"MZ\0\0" + b"scfa-re, Draiget & contributors, build " + version.encode() + b" x64\0" +
            (describe or version).encode() + b"\0" + b"-dirty\0" +  # the engine's own text, not part of a version
            struct.pack("<II8H", 0xFEEF04BD, 0x00010000, *(order(numbers or (2026, 11, 17, 0)) * 2)) +
            "ProductVersion".encode("utf-16-le") + b"\0\0\0\0" + (resource or version).encode("utf-16-le") + b"\0\0\0")


def order(numbers):
    """The four numbers as the resource stores them: two words of 32 bits, low half first."""
    return [numbers[1], numbers[0], numbers[3], numbers[2]]


class Problems(unittest.TestCase):
    def test_the_tag_itself_is_right(self):
        self.assertEqual(check_version.problems(program(TAG), TAG), [])
        self.assertEqual(check_version.problems(program(TAG + "-nightly"), TAG + "-nightly"), [])

    def test_a_dirty_build_is_refused(self):
        wrong = check_version.problems(program(TAG + "-51b37d2-dirty"), TAG)
        self.assertIn("reports 2026.11.017-51b37d2-dirty, not 2026.11.017", wrong)

    def test_a_development_build_is_refused(self):
        self.assertTrue(check_version.problems(program("2026.11.016-a48d131"), TAG))

    def test_another_release_is_refused(self):
        self.assertTrue(check_version.problems(program("2026.11.016"), TAG))

    def test_a_nightly_is_not_its_release(self):
        self.assertTrue(check_version.problems(program(TAG + "-nightly"), TAG))
        self.assertTrue(check_version.problems(program(TAG), TAG + "-nightly"))

    def test_dirty_only_in_the_git_description(self):
        self.assertTrue(check_version.problems(program(TAG, describe=TAG + "-dirty"), TAG))

    def test_dirty_only_in_the_version_resource(self):
        self.assertTrue(check_version.problems(program(TAG, resource=TAG + "-51b37d2-dirty"), TAG))

    def test_a_file_without_a_label_is_refused(self):
        self.assertEqual(check_version.problems(b"MZ nothing here", TAG), ["no version label found"])


class VersionResource(unittest.TestCase):
    def test_the_tag_and_its_numbers_are_right(self):
        self.assertEqual(check_version.resource_problems(program(TAG), TAG), [])
        nightly = TAG + "-nightly"
        self.assertEqual(check_version.resource_problems(program(nightly), nightly), [])

    def test_another_text_or_other_numbers_are_refused(self):
        self.assertTrue(check_version.resource_problems(program(TAG, resource="2026.11.016"), TAG))
        self.assertEqual(len(check_version.resource_problems(program(TAG, numbers=(0, 0, 0, 0)), TAG)), 2)

    def test_no_resource_is_refused(self):
        self.assertEqual(check_version.resource_problems(b"MZ", TAG), ["has no version resource"])


class Packages(unittest.TestCase):
    def setUp(self):
        self.folder = tempfile.TemporaryDirectory()
        self.addCleanup(self.folder.cleanup)

    def zip(self, name, entries):
        path = os.path.join(self.folder.name, name)
        with zipfile.ZipFile(path, "w") as package:
            for entry, data in entries.items():
                package.writestr(entry, data)
        return path

    def tar(self, name, entries):
        path = os.path.join(self.folder.name, name)
        with tarfile.open(path, "w:gz") as package:
            for entry, data in entries.items():
                info = tarfile.TarInfo(entry)
                info.size = len(data)
                package.addfile(info, io.BytesIO(data))
        return path

    def test_every_package_is_read(self):
        paths = [self.zip("x64.zip", {"main_x64.exe": program(TAG), "dxil.dll": b"x"}),
                 self.zip("x86.zip", {"main.exe": program(TAG)}),
                 self.tar("linux.tar.gz", {"./ForgedAlliance": program(TAG)})]
        failures, good = check_version.check(paths, TAG)
        self.assertEqual(failures, [])
        self.assertEqual(len(good), 3)

    def test_the_android_app_is_read(self):
        apk = self.zip("android.apk", {"lib/arm64-v8a/libscfa_client.so": program(TAG),
                                       "lib/arm64-v8a/libdxcompiler.so": b"x", "classes.dex": b"x"})
        self.assertEqual(check_version.check([apk], TAG), ([], ["android.apk: lib/arm64-v8a/libscfa_client.so reports " + TAG]))
        dirty = self.zip("dirty.apk", {"lib/arm64-v8a/libscfa_client.so": program(TAG + "-51b37d2-dirty")})
        self.assertTrue(check_version.check([dirty], TAG)[0])
        self.assertTrue(check_version.check([self.zip("empty.apk", {"classes.dex": b"x"})], TAG)[0])

    def test_the_mac_app_is_read(self):
        folder = "Forged Alliance.app/Contents/MacOS/"
        for version, good in ((TAG, True), (TAG + "-51b37d2-dirty", False)):
            data = io.BytesIO()
            with zipfile.ZipFile(data, "w") as app:
                app.writestr(folder + "ForgedAlliance", "#!/bin/bash\n")  # the script that starts the game
                app.writestr(folder + "scfa_client", program(version))
            with mock.patch.object(check_version.zipfile, "ZipFile", return_value=zipfile.ZipFile(data)):
                failures, right = check_version.check(["macos.zip"], TAG)
            self.assertEqual((bool(right), not failures), (good, good), failures)

    def test_one_dirty_package_fails_the_release(self):
        paths = [self.zip("x64.zip", {"main_x64.exe": program(TAG)}),
                 self.tar("linux.tar.gz", {"./ForgedAlliance": program(TAG + "-51b37d2-dirty")})]
        failures, good = check_version.check(paths, TAG)
        self.assertTrue(failures and failures[0].startswith("linux.tar.gz"))
        self.assertEqual(len(good), 1)

    def test_a_package_without_the_game_fails(self):
        failures, _ = check_version.check([self.zip("x64.zip", {"renamed.exe": program(TAG)})], TAG)
        self.assertEqual(len(failures), 1)


if __name__ == "__main__":
    unittest.main()
