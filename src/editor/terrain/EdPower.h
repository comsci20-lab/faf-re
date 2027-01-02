// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include <cmath>

namespace scfa::editor::field
{
  /**
   * `base` to the power of `exponent`, the same on each computer: Windows' float function has another last bit on ARM64
   * than on x64, and a map's recipe has to give the same ground on both.
   */
  [[nodiscard]] inline float Pow(
    const float base,
    const float exponent
  )
  {
    return static_cast<float>(std::pow(static_cast<double>(base), static_cast<double>(exponent)));
  }
} // namespace scfa::editor::field
