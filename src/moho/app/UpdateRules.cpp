// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. No license is granted; see LEGAL.md.
#include "moho/app/UpdateRules.h"

#include <algorithm>
#include <cctype>

namespace moho
{
  namespace
  {
    constexpr std::string_view kNightly = "-nightly";
    constexpr std::size_t kNumberStart = 8; ///< after "2026.11."

    bool IsDigits(
      const std::string_view text
    )
    {
      return !text.empty() && std::ranges::all_of(text, [](const unsigned char c) {
        return std::isdigit(c) != 0;
      });
    }

    std::string_view WithoutNightly(
      const std::string_view version
    )
    {
      return version.ends_with(kNightly) ? version.substr(0, version.size() - kNightly.size()) : version;
    }
  } // namespace

  bool IsReleaseVersion(
    const std::string_view version
  )
  {
    const std::string_view number = WithoutNightly(version);
    return number.size() >= kNumberStart + 3 && IsDigits(number.substr(0, 4)) && number[4] == '.' &&
      IsDigits(number.substr(5, 2)) && number[7] == '.' && IsDigits(number.substr(kNumberStart));
  }

  bool IsOlderRelease(
    const std::string_view a,
    const std::string_view b
  )
  {
    const std::string_view numberA = WithoutNightly(a);
    const std::string_view numberB = WithoutNightly(b);
    if (const int month = numberA.substr(0, kNumberStart).compare(numberB.substr(0, kNumberStart)); month != 0) {
      return month < 0;
    }
    // At least three digits with leading zeros, so the longer number is the larger one.
    if (numberA.size() != numberB.size()) {
      return numberA.size() < numberB.size();
    }
    if (const int number = numberA.compare(numberB); number != 0) {
      return number < 0;
    }
    return a.ends_with(kNightly) && !b.ends_with(kNightly);
  }

  bool IsStaleStage(
    const std::string_view tag,
    const std::string_view running
  )
  {
    return IsReleaseVersion(tag) && IsReleaseVersion(running) && !IsOlderRelease(running, tag);
  }

  bool AllowedReleaseUrl(
    const std::string_view url
  )
  {
    // No "..": it could lead out of the folder the address starts with.
    return url.starts_with("https://github.com/Draiget/scfa-re/releases/download/") && !url.contains("..");
  }

  std::expected<std::pair<std::string, std::string>, std::string> ManifestFile(
    const scfa::online::JsonNode& manifest,
    const std::string& field,
    const std::string& value
  )
  {
    const scfa::online::JsonNode* const files = manifest.Get("files");
    if (files != nullptr && files->kind == scfa::online::JsonNode::Kind::Object) {
      for (const auto& [name, entry] : files->members) {
        std::string sha = entry.String("sha256");
        if (entry.String(field) == value && sha.size() == 64) {
          std::ranges::transform(sha, sha.begin(), [](const unsigned char c) {
            return static_cast<char>(std::tolower(c));
          });
          return std::make_pair(name, sha);
        }
      }
    }
    return std::unexpected("the release has no " + field + " for " + value);
  }
} // namespace moho
