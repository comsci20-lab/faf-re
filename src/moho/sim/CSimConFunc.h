// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. Source-available; see LICENSE.
#pragma once

#include <cstddef>

#include "moho/sim/CSimConCommand.h"

namespace moho
{
  class CSimConFunc : public CSimConCommand
  {
  public:
    using Callback = int(__cdecl*)(
      Sim* sim,
      ParsedCommandArgs* commandArgs,
      moho::math::Vector3f* worldPos,
      CArmyImpl* focusArmy,
      EntitySetTemplate<Unit>* selectedUnits
    );

    /**
     * Constructs one console-function command entry and binds its callback lane.
     */
    CSimConFunc(bool allowWithoutCheats, const char* name, Callback handler) noexcept;

    /**
     * Forwards command execution to callback payload stored.
     */
    int Run(
      Sim* sim,
      ParsedCommandArgs* commandArgs,
      moho::math::Vector3f* worldPos,
      CArmyImpl* focusArmy,
      EntitySetTemplate<Unit>* selectedUnits
    ) override;

  public:
    Callback mHandler;
  };
} // namespace moho
