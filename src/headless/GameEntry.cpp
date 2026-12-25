// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#include "headless/HeadlessMain.h"
#include "headless/LiveLockstep.h"
#include "moho/app/SimulateStart.h"

namespace
{
  // An x86 game is carried for now: no game was played yet with a 32-bit simulating copy among 64-bit ones.
  [[nodiscard]] bool OwnExeSimulates() noexcept
  {
    return sizeof(void*) == 8 && scfa::headless::LIVE_Available();
  }

  // The game hands over to the replay player, and to the live lockstep player when this exe has it.
  const bool sRegistered =
    (gGameReplayPlayerMain = &HEADLESS_Main, moho::SIMULATE_SetOwnExeSimulates(OwnExeSimulates()), true);
} // namespace
