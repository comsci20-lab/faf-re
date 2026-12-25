// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

// Added in our engine implementation: what a request may take along when an answer sends it on to another server.

#include <algorithm>
#include <array>
#include <cctype>
#include <string>
#include <string_view>

namespace platform::http
{
  [[nodiscard]] inline bool EqualNoCase(
    const std::string_view a,
    const std::string_view b
  )
  {
    return std::ranges::equal(a, b, [](const char x, const char y) {
      return std::tolower(static_cast<unsigned char>(x)) == std::tolower(static_cast<unsigned char>(y));
    });
  }

  /**
   * The request headers another server may see. A list of the harmless ones: a sign-in, a cookie or a signed
   * download's own header (FAF names it in its answer) was meant for the first server only.
   */
  [[nodiscard]] inline std::string HeadersForOtherServer(
    const std::string_view headers
  )
  {
    constexpr std::array<std::string_view, 6> kHarmless = {
      "Accept", "Accept-Encoding", "Accept-Language", "Cache-Control", "If-Range", "Range"
    };
    std::string kept;
    for (std::size_t at = 0; at < headers.size();) {
      const std::size_t end = headers.find("\r\n", at);
      const std::string_view line = headers.substr(at, end == std::string_view::npos ? end : end - at);
      const std::string_view name = line.substr(0, line.find(':'));
      if (std::ranges::any_of(kHarmless, [&](const std::string_view one) {
        return EqualNoCase(one, name);
      })) {
        kept += line;
        kept += "\r\n";
      }
      at = end == std::string_view::npos ? headers.size() : end + 2;
    }
    return kept;
  }
} // namespace platform::http
