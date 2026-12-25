// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
// Added in our engine implementation: the line box of the interface's own faces (scfa-ui.nx2). FAF's layouts place
// text for Arial, so these faces take Arial's box at the same size, their capitals on the rows Arial's take.
#pragma once

#include <cmath>

namespace moho
{
  struct SLineBox
  {
    float mAscent = 0.0f;
    float mDescent = 0.0f;
  };

  /**
   * Arial's box at this size (its ascent and descent as the system gives them), the ascent moved by how much shorter
   * or taller the face's capitals are than Arial's; heights in pixels.
   */
  [[nodiscard]] inline SLineBox InterfaceLineBox(
    const SLineBox arial,
    const float arialCapHeight,
    const float capHeight
  )
  {
    return SLineBox{std::round(arial.mAscent - arialCapHeight + capHeight), arial.mDescent};
  }
} // namespace moho
