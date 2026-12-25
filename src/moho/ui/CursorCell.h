// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include <cstdint>

namespace moho
{
  /**
   * The cell under the cursor, as `Camera_Cursor_OCell` shows it.
   */
  struct CursorCell
  {
    std::int16_t x;
    std::int16_t z;
  };

  /**
   * Rounds `x - 0.5` and `z - 0.5` to the nearest integer (`fistp` in the current rounding mode, ties to even)
   * and keeps the low 16 bits of each, sign-extended (`movsx`).
   */
  [[nodiscard]] CursorCell CursorOccupancyCell(float x, float z) noexcept;
} // namespace moho
