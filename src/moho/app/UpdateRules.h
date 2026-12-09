// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. No license is granted; see LEGAL.md.
#pragma once

// Engine addition: the updater's decisions (moho/app/LauncherUpdates.cpp) as functions of their inputs alone, so
// tests/online/UpdateRulesTests.cpp covers them without a network, a Lua state or an installed game.

#include <expected>
#include <string>
#include <string_view>
#include <utility>

#include "online/Json.h"

namespace moho
{
  /** This engine's releases on GitHub, newest first. Fixed, so nothing outside the game can point it elsewhere. */
  inline constexpr const char* kReleasesUrl = "https://api.github.com/repos/Draiget/scfa-re/releases?per_page=20";

  /** "2026.11.016" and "2026.11.016-nightly": a build of a release itself, which installs others over it. */
  [[nodiscard]] bool IsReleaseVersion(std::string_view version);

  /** Whether release `a` came out before release `b`; a nightly comes before the release of its number. */
  [[nodiscard]] bool IsOlderRelease(std::string_view a, std::string_view b);

  /** Whether the staged release `tag` is of no use to the `running` build: both are releases, and it isn't newer. */
  [[nodiscard]] bool IsStaleStage(std::string_view tag, std::string_view running);

  /** Where release files may come from: this engine's release downloads on GitHub, and nowhere else. */
  [[nodiscard]] bool AllowedReleaseUrl(std::string_view url);

  /** release.json's entry with `field` == `value`: its file name and SHA-256 (lowercase). */
  [[nodiscard]] std::expected<std::pair<std::string, std::string>, std::string>
  ManifestFile(const scfa::online::JsonNode& manifest, const std::string& field, const std::string& value);
} // namespace moho
