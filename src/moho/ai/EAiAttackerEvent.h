// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include <cstdint>

namespace moho
{
  /**
   * AI attacker event flags registered into RTTI enum metadata.
   */
  enum EAiAttackerEvent : std::int32_t
  {
    AIATTACKEVENT_AcquiredDesiredTarget = 1,
    AIATTACKEVENT_OutOfRange = 2,
    AIATTACKEVENT_Success = 4,
  };
} // namespace moho
