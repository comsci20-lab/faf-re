// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. No license is granted; see LEGAL.md.
#pragma once

#include <cstdint>

namespace moho
{
  /**
   * Address: 0x005D5A60 (FUN_005D5A60)
   *
   * What it does:
   * AI attacker event flags registered into RTTI enum metadata.
   */
  enum EAiAttackerEvent : std::int32_t
  {
    AIATTACKEVENT_AcquiredDesiredTarget = 1,
    AIATTACKEVENT_OutOfRange = 2,
    AIATTACKEVENT_Success = 4,
  };

  SCFA_LAYOUT_ASSERT(sizeof(EAiAttackerEvent) == 0x4, "EAiAttackerEvent size must be 4 bytes");
} // namespace moho
