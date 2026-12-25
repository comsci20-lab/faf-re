// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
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
