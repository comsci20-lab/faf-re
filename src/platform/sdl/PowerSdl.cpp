// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. Source-available; see LICENSE.
// Engine addition: platform/Power.h on SDL3. SDL_GetPowerInfo needs no SDL_Init; the build turns SDL's power
// subsystem on for it (cmake/deps/sdl3/CMakeLists.txt).

#include "platform/Power.h"

#include <SDL3/SDL_power.h>

namespace platform::power
{
  bool HasBattery() noexcept
  {
    switch (SDL_GetPowerInfo(nullptr, nullptr)) {
    case SDL_POWERSTATE_ON_BATTERY:
    case SDL_POWERSTATE_CHARGING:
    case SDL_POWERSTATE_CHARGED:
      return true;
    default:
      return false;
    }
  }
} // namespace platform::power
