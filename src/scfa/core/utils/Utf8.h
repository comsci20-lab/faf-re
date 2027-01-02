// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

// Added in our engine implementation: where the letters of a UTF-8 text begin.

#include <cstddef>
#include <string_view>

namespace scfa
{
  /**
   * The bytes of the letter that begins with `leadByte`; 1 for a byte that begins none.
   */
  [[nodiscard]] constexpr std::size_t Utf8CharLength(
    const unsigned char leadByte
  ) noexcept
  {
    if (leadByte < 0x80u) {
      return 1uz;
    }
    if ((leadByte & 0xE0u) == 0xC0u) {
      return 2uz;
    }
    if ((leadByte & 0xF0u) == 0xE0u) {
      return 3uz;
    }
    if ((leadByte & 0xF8u) == 0xF0u) {
      return 4uz;
    }
    return 1uz;
  }

  /**
   * `offset`, or the start of the letter that it stands inside of.
   */
  [[nodiscard]] constexpr std::size_t ClampToUtf8Boundary(
    const std::string_view text,
    std::size_t offset
  ) noexcept
  {
    if (offset >= text.size()) {
      return text.size();
    }
    while (offset > 0uz && (static_cast<unsigned char>(text[offset]) & 0xC0u) == 0x80u) {
      --offset;
    }
    return offset;
  }

  /**
   * As many of the whole letters at the start of `text` as `bytes` bytes hold.
   */
  [[nodiscard]] constexpr std::string_view Utf8Prefix(
    const std::string_view text,
    const std::size_t bytes
  ) noexcept
  {
    return text.substr(0, ClampToUtf8Boundary(text, bytes));
  }

  /**
   * Where the letter with the number `count` begins, counted from 0: the end of `text` when it has no more.
   */
  [[nodiscard]] constexpr std::size_t Utf8OffsetOfLetter(
    const std::string_view text,
    std::size_t count
  ) noexcept
  {
    for (std::size_t at = 0; at < text.size(); ++at) {
      const bool begins = (static_cast<unsigned char>(text[at]) & 0xC0u) != 0x80u;
      if (begins && count-- == 0) {
        return at;
      }
    }
    return text.size();
  }
} // namespace scfa
