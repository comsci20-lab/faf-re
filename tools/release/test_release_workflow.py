"""The release workflow builds from a checkout without edits: 2026.11.016 went out "-dirty" because its build jobs put
the refreshed FAF Lua over the tracked data/fa-lua (issue #525)."""

import os
import re
import unittest

ROOT = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))


def jobs():
    """Each job's lines without comments, by name."""
    with open(os.path.join(ROOT, ".github", "workflows", "nightly-release.yml"), encoding="utf-8") as f:
        text = f.read()
    found, name = {}, None
    for line in text[text.index("\njobs:"):].splitlines():
        match = re.fullmatch(r"  ([a-z-]+):", line)
        if match:
            name = match.group(1)
            found[name] = []
        elif name and not line.lstrip().startswith("#"):
            found[name].append(line)
    return {name: "\n".join(lines) for name, lines in found.items()}


BUILD_JOBS = ("build", "build-linux", "build-android", "build-macos")


class ReleaseWorkflow(unittest.TestCase):
    def test_the_build_jobs_leave_tracked_files_alone(self):
        for name in BUILD_JOBS:
            self.assertNotIn("data/fa-lua", jobs()[name], name)

    def test_the_build_jobs_say_which_version_they_must_build(self):
        for name in BUILD_JOBS:
            self.assertRegex(
                jobs()[name],
                # The words, such as `game --target linux-x64 --processor x86-64`, come from the commit that is built.
                r"""./scfa(\.cmd)? package (\$env:WORDS\.Split\(" "\)|"\$\{words\[@\]\}") """
                r"--version .*TAG.* --fa-lua build/",
                name,
            )
        self.assertIn(".words", jobs()["plan"])

    def test_the_packages_are_checked_before_they_are_signed(self):
        release = jobs()["release"]
        for script in ("tools/release/check_version.py", "tools/release/check_embedded_data.py"):
            check = release.index(script)
            self.assertLess(check, release.index("release-sign"), script)
            self.assertLess(check, release.index("gh release create"), script)

    def test_the_windows_packages_are_compared_with_the_engine_data(self):
        # Issue #700: the data is in the exe, so no loose copy that could differ lies beside it.
        self.assertIn("--data data/scfa zips/scfa-engine-*-x64*.zip zips/scfa-engine-*-x86*.zip", jobs()["release"])

    def test_only_the_mac_job_may_fail(self):
        # Without its app a release is still one for everybody else; without another package it is none.
        condition = jobs()["release"].split("    needs:")[0]
        for name in ("plan", "build", "build-linux", "check-linux", "build-android"):
            self.assertIn("needs.%s.result == 'success'" % name, condition)
        self.assertNotIn("build-macos", condition)
        self.assertNotIn("continue-on-error", jobs()["build-macos"])  # the run must show that it failed
        self.assertNotIn("build-macos", jobs()["retry"])  # a second attempt would publish the release again

    def test_the_exes_on_their_own_run_on_every_computer(self):
        # FAF takes main_x64.exe: one out of a package for newer processors would not start for the other players.
        release = jobs()["release"]
        unzip = next(line for line in release.splitlines() if "unzip" in line)
        self.assertIn('for z in "scfa-engine-$TAG-x64.zip" "scfa-engine-$TAG-x86.zip"; do', unzip)

    def test_what_the_command_made_is_what_goes_out(self):
        for name in BUILD_JOBS:
            paths = r"^ +(?:path: |apk=\")?(\S*(?:scfa-engine-|scfa-re-setup|scfa-release-sign)\S*)$"
            for path in re.findall(paths, jobs()[name], re.MULTILINE):
                self.assertTrue(path.startswith("tmp/release/"), path)

    def test_the_release_waits_for_every_build(self):
        needs = re.search(r"needs: \[([^\]]*)\]", jobs()["release"]).group(1)
        for name in BUILD_JOBS:
            self.assertIn(name, [part.strip() for part in needs.split(",")], name)

    def test_the_apk_is_published_signed_with_the_release_key(self):
        android, release = jobs()["build-android"], jobs()["release"]
        self.assertIn("secrets.SCFA_ANDROID_KEYSTORE_BASE64", android)
        self.assertIn("apksigner", android)
        self.assertIn("name: zip-${{ matrix.name }}", android)
        self.assertIn("scfa-engine-*.apk", release[release.index("sha256sum"):])
        self.assertIn("apk[@]", release[release.index("gh release create"):])


if __name__ == "__main__":
    unittest.main()
