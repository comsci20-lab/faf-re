// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. Source-available; see LICENSE.
#pragma once

/**
 * Engine addition: the computer's power supply, on every platform (src/platform/sdl/PowerSdl.cpp, SDL3's power
 * information). Client only: the server and headless programs don't build src/platform/sdl.
 */

namespace platform::power
{
  /**
   * Whether the computer has a system battery, running on it or charging: a laptop or a tablet. False for a computer
   * without one and when the system can't say.
   */
  [[nodiscard]] bool HasBattery() noexcept;
} // namespace platform::power
