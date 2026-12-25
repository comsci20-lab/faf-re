// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>

#include "moho/math/Vector3.h"

namespace moho
{
  class Sim;
  class CArmyImpl;
  template <class T>
  class EntitySetTemplate;
  class Unit;

  class CSimConCommand
  {
  public:
    using ParsedCommandArgs = std::vector<std::string>;

    /**
     * Initializes command metadata and registers this command in the case-insensitive global sim-command registry by
     * name. A true flag permits execution without the simulation's cheat check.
     */
    CSimConCommand(bool allowWithoutCheats, const char* name);

    /**
     * Unregisters this command name from the global sim-command registry. The vtables are direct evidence and they are
     * consistent across the whole family, while both derived tables put their own Func1 there.
     */
    ~CSimConCommand();

    /**
     * Executes one parsed sim-console command payload.
     */
    virtual int Run(
      Sim* sim,
      ParsedCommandArgs* commandArgs,
      moho::math::Vector3f* worldPos,
      CArmyImpl* focusArmy,
      EntitySetTemplate<Unit>* selectedUnits
    ) = 0;

    /**
     * Base identity virtual for CSimConCommand-family objects.
     */
    virtual CSimConCommand* Identity();

  public:
    const char* mName;
    std::uint8_t mAllowWithoutCheats; // nonzero bypasses CheatsEnabled()
  };

  /**
   * Resolves one registered sim command by case-insensitive name. , is
   * `Sim::SimAssert` (a bare `ret`).
   */
  [[nodiscard]] CSimConCommand* FindRegisteredSimConCommand(const std::string& commandName);
} // namespace moho
