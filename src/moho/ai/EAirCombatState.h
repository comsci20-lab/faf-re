// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include <cstdint>

namespace moho
{
  /**
   * Air-unit "dogfighting" combat state, advanced by
   * `CUnitMotion::ComputeAirCombatTactics`.
   *
   * `ACS_None`, `ACS_CombatTurnB`, `ACS_Realign`, `ACS_BreakOff` - these five
   * names are intent-first proposals, not proven binary symbol names.
   */
  enum EAirCombatState : std::int32_t
  {
    ACS_None = 0,
    ACS_Combat = 1,
    ACS_NormalTurn = 2,
    ACS_CombatTurn = 3,
    ACS_CombatTurnB = 4,
    ACS_Realign = 5,
    ACS_BreakOff = 6,
    ACS_ReturnToMap = 7,
  };
} // namespace moho
