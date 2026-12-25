// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include <cstdint>

namespace moho
{
  enum ECompareType : std::int32_t
  {
    COMPARE_Closest = 0,
    COMPARE_Furthest = 1,
    COMPARE_HighestValue = 2,
    COMPARE_LeastDefended = 4,
  };
} // namespace moho
