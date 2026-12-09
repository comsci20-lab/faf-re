// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. No license is granted; see LEGAL.md.
// Engine addition (issue #525): what the updater decides from a version, a download address and release.json
// (moho/app/UpdateRules.h). 2026.11.016 went out as "2026.11.016-51b37d2-dirty", and such a build never updates itself.

#include <gtest/gtest.h>

#include <string>

#include "moho/app/UpdateRules.h"
#include "online/Json.h"

namespace
{
  const std::string kSha(64, 'A');
  const std::string kShaLower(64, 'a');

  scfa::online::JsonNode Json(
    const std::string& text
  )
  {
    const auto node = scfa::online::ParseJson(text);
    EXPECT_TRUE(node.has_value()) << text;
    return node ? *node : scfa::online::JsonNode{};
  }
} // namespace

TEST(
  UpdateRules,
  OnlyAReleasesOwnBuildUpdatesItself
)
{
  for (const char* const version : {"2026.11.016", "2026.11.016-nightly", "2026.12.001", "2026.11.1000"}) {
    EXPECT_TRUE(moho::IsReleaseVersion(version)) << version;
  }
  for (const char* const version :
       {"",
        "unknown",
        "51b37d2",
        "51b37d2-dirty",
        "2026.11.016-51b37d2",
        "2026.11.016-51b37d2-dirty", // what 016's exes report
        "2026.11.016-dirty",
        "2026.11.016-nightly-dirty",
        "2026.11.16",
        "2026.11.",
        "2026.11.016 ",
        " 2026.11.016",
        "v1.1.2",
        "2026.05.11.001-nightly",
        "2026.11.016-nightly-nightly",
        "-nightly"}) {
    EXPECT_FALSE(moho::IsReleaseVersion(version)) << version;
  }
}

TEST(
  UpdateRules,
  ReleasesAreOrderedAsTheyCameOut
)
{
  const char* const order[] = {
    "2025.12.030", "2026.01.001", "2026.11.016-nightly", "2026.11.016", "2026.11.999", "2026.11.1000", "2026.12.001"
  };
  for (std::size_t a = 0; a < std::size(order); ++a) {
    for (std::size_t b = 0; b < std::size(order); ++b) {
      EXPECT_EQ(moho::IsOlderRelease(order[a], order[b]), a < b) << order[a] << " before " << order[b];
    }
  }
}

TEST(
  UpdateRules,
  AStagedReleaseGoesOnceItIsOfNoUse
)
{
  EXPECT_TRUE(moho::IsStaleStage("2026.11.016", "2026.11.016"));
  EXPECT_TRUE(moho::IsStaleStage("2026.11.015", "2026.11.016"));
  EXPECT_TRUE(moho::IsStaleStage("2026.11.016-nightly", "2026.11.016"));
  EXPECT_FALSE(moho::IsStaleStage("2026.11.017", "2026.11.016"));
  EXPECT_FALSE(moho::IsStaleStage("2026.11.1000", "2026.11.999"));
  // A nightly takes the release of its own number, so the download stays.
  EXPECT_FALSE(moho::IsStaleStage("2026.11.016", "2026.11.016-nightly"));
  // Not a release's folder, or not a release's build: left alone.
  EXPECT_FALSE(moho::IsStaleStage("result", "2026.11.016"));
  EXPECT_FALSE(moho::IsStaleStage("2026.11.015", "2026.11.016-51b37d2-dirty"));
}

TEST(
  UpdateRules,
  FilesComeFromThisProjectsReleasesOnly
)
{
  const std::string good = "https://github.com/Draiget/scfa-re/releases/download/2026.11.016/release.json";
  EXPECT_TRUE(moho::AllowedReleaseUrl(good));
  for (const char* const url :
       {"",
        "http://github.com/Draiget/scfa-re/releases/download/2026.11.016/release.json",
        "https://github.com/Other/scfa-re/releases/download/2026.11.016/release.json",
        "https://github.com.example.com/Draiget/scfa-re/releases/download/x",
        "https://github.com/Draiget/scfa-re/releases/download/../../../Other/x/releases/download/a.zip",
        "http://127.0.0.1:8080/a.zip",
        "https://example.com/?https://github.com/Draiget/scfa-re/releases/download/x"}) {
    EXPECT_FALSE(moho::AllowedReleaseUrl(url)) << url;
  }
}

TEST(
  UpdateRules,
  ReleaseJsonNamesTheFileForASystem
)
{
  const auto manifest = Json(
    R"({"files": {"a.zip": {"package": "windows-x64", "sha256": ")" + kSha +
    R"("}, "b.zip": {"package": "windows-x86", "sha256": "short"}, "setup.exe": {"setup": "windows", "sha256": ")" +
    kShaLower + R"("}}})"
  );
  const auto package = moho::ManifestFile(manifest, "package", "windows-x64");
  ASSERT_TRUE(package.has_value());
  EXPECT_EQ(package->first, "a.zip");
  EXPECT_EQ(package->second, kShaLower);
  EXPECT_TRUE(moho::ManifestFile(manifest, "setup", "windows").has_value());
  EXPECT_FALSE(moho::ManifestFile(manifest, "package", "windows-x86").has_value()); // no whole SHA-256
  EXPECT_FALSE(moho::ManifestFile(manifest, "package", "linux-x64").has_value());
  EXPECT_FALSE(moho::ManifestFile(Json("{}"), "package", "windows-x64").has_value());
  EXPECT_FALSE(moho::ManifestFile(Json(R"({"files": []})"), "package", "windows-x64").has_value());
}
