// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. Source-available; see LICENSE.
#pragma once
#include "moho/unit/core/Unit.h"

namespace moho
{
  struct SDebugLine
  {
    moho::math::Vector3f p0;
    moho::math::Vector3f p1;
    int32_t depth0;
    int32_t depth1;
  };
} // namespace moho
