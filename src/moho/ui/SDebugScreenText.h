// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include <cstddef>
#include <cstdint>

#include "legacy/containers/String.h"
#include "moho/math/Vector3.h"

namespace moho
{
  /**
   * Carries one oriented world-space text draw command for debug rendering.
   */
  struct SDebugScreenText
  {
    moho::math::Vector3f origin;
    moho::math::Vector3f xAxis;
    moho::math::Vector3f yAxis;
    fa::string text;
    std::int32_t pointSize;
    std::uint32_t color;
  };
} // namespace moho
