// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include <cstdint>

namespace moho
{
  /**
   * queue-status event domain consumed by command-dispatch listeners.
   *
   * - `0`: command inserted
   * - `1`: queue changed
   * - `2`: queue cleared
   * - `3`: queue needs refresh
   * - `4`: command queue reordered (head/item moved to tail)
   */
  enum EUnitCommandQueueStatus : std::int32_t
  {
    UCQS_CommandInserted = 0,
    UCQS_Changed = 1,
    UCQS_Cleared = 2,
    UCQS_NeedsRefresh = 3,
    UCQS_Reordered = 4,
  };
} // namespace moho
