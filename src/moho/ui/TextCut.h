// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

// Added in our engine implementation: how a text is shortened that its place has no room for.

#include <concepts>
#include <cstddef>
#include <string>
#include <string_view>

#include "scfa/core/utils/Utf8.h"

namespace moho
{
  /**
   * `text`, or as many of its whole letters as `room` holds with three dots behind them. `widthOf` measures a text.
   */
  template <std::invocable<const std::string&> WidthOf>
  [[nodiscard]] std::string CutToFit(
    std::string text,
    const float room,
    const WidthOf& widthOf
  )
  {
    if (widthOf(text) <= room) {
      return text;
    }
    constexpr std::string_view kDots = "...";
    std::size_t kept = text.size();
    text += kDots;
    while (kept > 0 && widthOf(text) > room) {
      // The dots are out of the way first: a cut text must not end inside a letter.
      text.resize(kept);
      kept = scfa::ClampToUtf8Boundary(text, kept - 1);
      text.resize(kept);
      text += kDots;
    }
    return text;
  }
} // namespace moho
