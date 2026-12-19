// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. Source-available; see LICENSE.
#pragma once

#include <cstdint>
#include <vector>

namespace moho
{
  /**
   * Added in our engine implementation (headless `--tick-times`): while started, `Sim::AdvanceBeat` records how long
   * each beat took on the sim's thread, in nanoseconds of the steady clock.
   */
  void SIM_BeatTimesStart();

  /** Stops recording and returns the times recorded since the start, in beat order. */
  [[nodiscard]] std::vector<std::uint64_t> SIM_BeatTimesTake();

  /** Called by `Sim::AdvanceBeat`: the start of a beat in steady-clock nanoseconds, or 0 when not recording. */
  [[nodiscard]] std::uint64_t SIM_BeatTimeBegin() noexcept;

  /** Called by `Sim::AdvanceBeat` at its end with what `SIM_BeatTimeBegin` returned (nothing happens for 0). */
  void SIM_BeatTimeEnd(std::uint64_t begin);
} // namespace moho
