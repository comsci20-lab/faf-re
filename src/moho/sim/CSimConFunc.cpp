// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. Source-available; see LICENSE.
#include "moho/sim/CSimConFunc.h"

namespace moho
{
  /**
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

  int CSimConFunc::Run(
    Sim* const sim,
    ParsedCommandArgs* const commandArgs,
    moho::math::Vector3f* const worldPos,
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
