// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#include "moho/unit/CUnitCommand.h"

#include <cstdint>

#include "moho/lua/CScrLuaObjectFactory.h"

namespace moho
{
  class CUnitScriptTask;
  class UnitWeapon;
} // namespace moho

namespace
{
  std::int32_t gRecoveredCScrLuaMetatableFactoryUnitIndex = 0;
  std::int32_t gRecoveredCScrLuaMetatableFactoryCUnitScriptTaskIndex = 0;
  std::int32_t gRecoveredCScrLuaMetatableFactoryUnitWeaponIndex = 0;
  std::int32_t gRecoveredCScrLuaMetatableFactoryCUnitCommandIndex = 0;

  template <std::int32_t* TargetIndex>
  int RegisterRecoveredFactoryIndex() noexcept
  {
    const int index = moho::CScrLuaObjectFactory::AllocateFactoryObjectIndex();
    *TargetIndex = index;
    return index;
  }
} // namespace

namespace moho
{
  /**
   * Allocates the next Lua metatable-factory object index and stores it in the
   * `CScrLuaMetatableFactory<Unit>` startup index lane.
   */
  int register_CScrLuaMetatableFactory_Unit_Index()
  {
    return RegisterRecoveredFactoryIndex<&gRecoveredCScrLuaMetatableFactoryUnitIndex>();
  }

  /**
   * Allocates the next Lua metatable-factory object index and stores it in the
   * `CScrLuaMetatableFactory<CUnitScriptTask>` startup index lane.
   */
  int register_CScrLuaMetatableFactory_CUnitScriptTask_Index()
  {
    return RegisterRecoveredFactoryIndex<&gRecoveredCScrLuaMetatableFactoryCUnitScriptTaskIndex>();
  }

  /**
   * Allocates the next Lua metatable-factory object index and stores it in the
   * `CScrLuaMetatableFactory<UnitWeapon>` startup index lane.
   */
  int register_CScrLuaMetatableFactory_UnitWeapon_Index()
  {
    return RegisterRecoveredFactoryIndex<&gRecoveredCScrLuaMetatableFactoryUnitWeaponIndex>();
  }

  /**
   * Allocates the next Lua metatable-factory object index and stores it in the
   * `CScrLuaMetatableFactory<CUnitCommand>` startup index lane.
   */
  int register_CScrLuaMetatableFactory_CUnitCommand_Index()
  {
    return RegisterRecoveredFactoryIndex<&gRecoveredCScrLuaMetatableFactoryCUnitCommandIndex>();
  }
} // namespace moho

namespace
{
  struct UnitLuaFactoryIndexRegistrationsBootstrap
  {
    UnitLuaFactoryIndexRegistrationsBootstrap()
    {
      (void)moho::register_CScrLuaMetatableFactory_Unit_Index();
      (void)moho::register_CScrLuaMetatableFactory_CUnitScriptTask_Index();
      (void)moho::register_CScrLuaMetatableFactory_UnitWeapon_Index();
      (void)moho::register_CScrLuaMetatableFactory_CUnitCommand_Index();
    }
  };

  UnitLuaFactoryIndexRegistrationsBootstrap gUnitLuaFactoryIndexRegistrationsBootstrap;
} // namespace
