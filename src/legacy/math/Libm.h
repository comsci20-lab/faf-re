// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. Source-available; see LICENSE.
#pragma once

namespace fa::libm
{
  /**
   * Added in our engine implementation (dedicated-server plan WPL.11): the double `exp`, `log` and `asin` the
   * simulation's float lanes (`fa::expf`, `logf`, `asinf`) round to float, in the engine instead of the host's libm.
   */
  [[nodiscard]] double exp(double x) noexcept;
  [[nodiscard]] double log(double x) noexcept;
  [[nodiscard]] double asin(double x) noexcept;
} // namespace fa::libm
