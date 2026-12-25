// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once
#include "moho/math/Vector3.h"

namespace moho
{
  struct GridPos
  {
    int x;
    int z;

    /**
     * Declaring the world-position converting constructor below suppresses the implicit default constructor and makes
     * `GridPos` a non-aggregate, so a brace-init such as `GridPos p{0, 0}` stops meaning "x = 0.
     */
    GridPos() noexcept = default;

    GridPos(moho::math::Vector3f* wldPos, int gridSize) noexcept;
  };

  /**
   * Multiplies one seconds value by `10.0f`, applies the legacy x87
   * `frndint` floor adjustment lane, and returns the integer tick count.
   */
  [[nodiscard]] int FloorSecondsToTicks(float seconds) noexcept;
} // namespace moho
