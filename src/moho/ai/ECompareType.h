// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. No license is granted; see LEGAL.md.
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

  SCFA_LAYOUT_ASSERT(sizeof(ECompareType) == 0x04, "ECompareType size must be 0x04");
} // namespace moho
