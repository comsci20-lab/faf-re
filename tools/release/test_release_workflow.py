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


BUILD_JOBS = ("build", "build-linux", "build-android")


class ReleaseWorkflow(unittest.TestCase):
    def test_the_build_jobs_leave_tracked_files_alone(self):
        for name in BUILD_JOBS:
            self.assertNotIn("data/fa-lua", jobs()[name], name)

    def test_the_build_jobs_say_which_version_they_must_build(self):
        for name in BUILD_JOBS:
            self.assertIn("-DSCFA_EXPECT_VERSION=", jobs()[name], name)
            self.assertIn("-DSCFA_FA_LUA_DIR=", jobs()[name], name)

    def test_the_packages_are_checked_before_they_are_signed(self):
        release = jobs()["release"]
        for script in ("tools/release/check_version.py", "tools/release/check_embedded_data.py"):
            check = release.index(script)
            self.assertLess(check, release.index("release-sign"), script)
            self.assertLess(check, release.index("gh release create"), script)

    def test_the_windows_packages_leave_the_engine_data_to_the_exe(self):
        # Issue #700: the data is in the exe; a release build leaves a loose scfa folder or scfa-ui.nx2 out.
        build = jobs()["build"]
        package = build[build.index("Compress-Archive") - 1500:build.index("Compress-Archive")]
        self.assertNotIn("scfa-ui.nx2", package)
        self.assertNotIn('"$src/scfa"', package)
        self.assertIn("-DSCFA_UI_TEXTURES=ON", build)
        self.assertIn("--data data/scfa zips/scfa-engine-*.zip", jobs()["release"])

    def test_the_release_waits_for_every_build(self):
        needs = re.search(r"needs: \[([^\]]*)\]", jobs()["release"]).group(1)
        for name in BUILD_JOBS:
            self.assertIn(name, [part.strip() for part in needs.split(",")], name)

    def test_the_apk_is_published_signed_with_the_release_key(self):
        android, release = jobs()["build-android"], jobs()["release"]
        self.assertIn("secrets.SCFA_ANDROID_KEYSTORE_BASE64", android)
        self.assertIn("apksigner", android)
        self.assertIn("name: zip-android-arm64", android)
        self.assertIn("scfa-engine-*.apk", release[release.index("sha256sum"):])
        self.assertIn("apk[@]", release[release.index("gh release create"):])


if __name__ == "__main__":
    unittest.main()
