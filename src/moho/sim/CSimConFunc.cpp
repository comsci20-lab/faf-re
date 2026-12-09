// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. No license is granted; see LEGAL.md.
#include "moho/sim/CSimConFunc.h"

namespace moho
{
  /**
   * Address: 0x005BE360 (FUN_005BE360)
   *
   * What it does:
   * Constructs one console-function command entry and binds its callback lane.
   */
  CSimConFunc::CSimConFunc(
    const bool allowWithoutCheats,
    const char* const name,
    Callback const handler
  ) noexcept
    : CSimConCommand(allowWithoutCheats, name)
    , mHandler(handler)
  {}

  /**
   * Address: 0x007347F0 (FUN_007347F0, sub_7347F0)
   */
  int CSimConFunc::Run(
    Sim* const sim,
    ParsedCommandArgs* const commandArgs,
    Wm3::Vector3f* const worldPos,
    CArmyImpl* const focusArmy,
    EntitySetTemplate<Unit>* const selectedUnits
  )
  {
    if (!mHandler) {
      return 0;
    }

    return mHandler(sim, commandArgs, worldPos, focusArmy, selectedUnits);
  }
} // namespace moho
