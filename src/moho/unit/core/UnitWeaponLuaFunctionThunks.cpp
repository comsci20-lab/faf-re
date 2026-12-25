// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#include "moho/lua/CScrLuaInitForm.h"

namespace
{
  template <moho::CScrLuaInitForm* (*Target)()>
  [[nodiscard]] moho::CScrLuaInitForm* ForwardUnitWeaponLuaThunk() noexcept
  {
    return Target();
  }
} // namespace

namespace moho
{
  // Underlying Lua function-definition publishers referenced by this thunk pack.
  CScrLuaInitForm* func_UnitWeaponPlaySound_LuaFuncDef();
  CScrLuaInitForm* func_UnitWeaponSetEnabled_LuaFuncDef();
  CScrLuaInitForm* func_UnitWeaponSetTargetEntity_LuaFuncDef();
  CScrLuaInitForm* func_UnitWeaponSetTargetGround_LuaFuncDef();
  CScrLuaInitForm* func_UnitWeaponResetTarget_LuaFuncDef();
  CScrLuaInitForm* func_UnitWeaponCreateProjectile_LuaFuncDef();
  CScrLuaInitForm* func_UnitWeaponDoInstaHit_LuaFuncDef();
  CScrLuaInitForm* func_UnitWeaponGetBlueprint_LuaFuncDef();
  CScrLuaInitForm* func_UnitWeaponGetProjectileBlueprint_LuaFuncDef();
  CScrLuaInitForm* func_UnitWeaponHasTarget_LuaFuncDef();
  CScrLuaInitForm* func_UnitWeaponFireWeapon_LuaFuncDef();
  CScrLuaInitForm* func_UnitWeaponSetFireControl_LuaFuncDef();
  CScrLuaInitForm* func_UnitWeaponIsFireControl_LuaFuncDef();
  CScrLuaInitForm* func_UnitWeaponGetCurrentTarget_LuaFuncDef();
  CScrLuaInitForm* func_UnitWeaponGetCurrentTargetPos_LuaFuncDef();
  CScrLuaInitForm* func_UnitWeaponCanFire_LuaFuncDef();
  CScrLuaInitForm* func_UnitWeaponChangeFiringTolerance_LuaFuncDef();
  CScrLuaInitForm* func_UnitWeaponChangeRateOfFire_LuaFuncDef();
  CScrLuaInitForm* func_UnitWeaponChangeMinRadius_LuaFuncDef();
  CScrLuaInitForm* func_UnitWeaponChangeMaxRadius_LuaFuncDef();
  CScrLuaInitForm* func_UnitWeaponChangeMaxHeightDiff_LuaFuncDef();
  CScrLuaInitForm* func_UnitWeaponChangeDamageType_LuaFuncDef();
  CScrLuaInitForm* func_UnitWeaponChangeDamageRadius_LuaFuncDef();
  CScrLuaInitForm* func_UnitWeaponChangeDamage_LuaFuncDef();
  CScrLuaInitForm* func_UnitWeaponSetFireTargetLayerCaps_LuaFuncDef();
  CScrLuaInitForm* func_UnitWeaponSetTargetingPriorities_LuaFuncDef();
  CScrLuaInitForm* func_UnitWeaponGetFiringRandomness_LuaFuncDef();
  CScrLuaInitForm* func_UnitWeaponSetFiringRandomness_LuaFuncDef();
  CScrLuaInitForm* func_UnitWeaponGetFireClockPct_LuaFuncDef();
  CScrLuaInitForm* func_UnitWeaponChangeProjectileBlueprint_LuaFuncDef();
  CScrLuaInitForm* func_UnitWeaponTransferTarget_LuaFuncDef();
  CScrLuaInitForm* func_UnitWeaponBeenDestroyed_LuaFuncDef();

  /**
   * Forwards `register_UnitWeaponPlaySound_LuaFuncDef` to `func_UnitWeaponPlaySound_LuaFuncDef`.
   */
  CScrLuaInitForm* register_UnitWeaponPlaySound_LuaFuncDef()
  {
    return ForwardUnitWeaponLuaThunk<&func_UnitWeaponPlaySound_LuaFuncDef>();
  }

  /**
   * Forwards `register_UnitWeaponSetEnabled_LuaFuncDef` to `func_UnitWeaponSetEnabled_LuaFuncDef`.
   */
  CScrLuaInitForm* register_UnitWeaponSetEnabled_LuaFuncDef()
  {
    return ForwardUnitWeaponLuaThunk<&func_UnitWeaponSetEnabled_LuaFuncDef>();
  }

  /**
   * Forwards `register_UnitWeaponSetTargetEntity_LuaFuncDef` to `func_UnitWeaponSetTargetEntity_LuaFuncDef`.
   */
  CScrLuaInitForm* register_UnitWeaponSetTargetEntity_LuaFuncDef()
  {
    return ForwardUnitWeaponLuaThunk<&func_UnitWeaponSetTargetEntity_LuaFuncDef>();
  }

  /**
   * Forwards `register_UnitWeaponSetTargetGround_LuaFuncDef` to `func_UnitWeaponSetTargetGround_LuaFuncDef`.
   */
  CScrLuaInitForm* register_UnitWeaponSetTargetGround_LuaFuncDef()
  {
    return ForwardUnitWeaponLuaThunk<&func_UnitWeaponSetTargetGround_LuaFuncDef>();
  }

  /**
   * Forwards `register_UnitWeaponResetTarget_LuaFuncDef` to `func_UnitWeaponResetTarget_LuaFuncDef`.
   */
  CScrLuaInitForm* register_UnitWeaponResetTarget_LuaFuncDef()
  {
    return ForwardUnitWeaponLuaThunk<&func_UnitWeaponResetTarget_LuaFuncDef>();
  }

  /**
   * Forwards `register_UnitWeaponCreateProjectile_LuaFuncDef` to `func_UnitWeaponCreateProjectile_LuaFuncDef`.
   */
  CScrLuaInitForm* register_UnitWeaponCreateProjectile_LuaFuncDef()
  {
    return ForwardUnitWeaponLuaThunk<&func_UnitWeaponCreateProjectile_LuaFuncDef>();
  }

  /**
   * Forwards `register_UnitWeaponDoInstaHit_LuaFuncDef` to `func_UnitWeaponDoInstaHit_LuaFuncDef`.
   */
  CScrLuaInitForm* register_UnitWeaponDoInstaHit_LuaFuncDef()
  {
    return ForwardUnitWeaponLuaThunk<&func_UnitWeaponDoInstaHit_LuaFuncDef>();
  }

  /**
   * Forwards `register_UnitWeaponGetBlueprint_LuaFuncDef` to `func_UnitWeaponGetBlueprint_LuaFuncDef`.
   */
  CScrLuaInitForm* register_UnitWeaponGetBlueprint_LuaFuncDef()
  {
    return ForwardUnitWeaponLuaThunk<&func_UnitWeaponGetBlueprint_LuaFuncDef>();
  }

  /**
   * Forwards `register_UnitWeaponGetProjectileBlueprint_LuaFuncDef` to
   * `func_UnitWeaponGetProjectileBlueprint_LuaFuncDef`.
   */
  CScrLuaInitForm* register_UnitWeaponGetProjectileBlueprint_LuaFuncDef()
  {
    return ForwardUnitWeaponLuaThunk<&func_UnitWeaponGetProjectileBlueprint_LuaFuncDef>();
  }

  /**
   * Forwards `register_UnitWeaponHasTarget_LuaFuncDef` to `func_UnitWeaponHasTarget_LuaFuncDef`.
   */
  CScrLuaInitForm* register_UnitWeaponHasTarget_LuaFuncDef()
  {
    return ForwardUnitWeaponLuaThunk<&func_UnitWeaponHasTarget_LuaFuncDef>();
  }

  /**
   * Forwards `register_UnitWeaponFireWeapon_LuaFuncDef` to `func_UnitWeaponFireWeapon_LuaFuncDef`.
   */
  CScrLuaInitForm* register_UnitWeaponFireWeapon_LuaFuncDef()
  {
    return ForwardUnitWeaponLuaThunk<&func_UnitWeaponFireWeapon_LuaFuncDef>();
  }

  /**
   * Forwards `register_UnitWeaponSetFireControl_LuaFuncDef` to `func_UnitWeaponSetFireControl_LuaFuncDef`.
   */
  CScrLuaInitForm* register_UnitWeaponSetFireControl_LuaFuncDef()
  {
    return ForwardUnitWeaponLuaThunk<&func_UnitWeaponSetFireControl_LuaFuncDef>();
  }

  /**
   * Forwards `register_UnitWeaponIsFireControl_LuaFuncDef` to `func_UnitWeaponIsFireControl_LuaFuncDef`.
   */
  CScrLuaInitForm* register_UnitWeaponIsFireControl_LuaFuncDef()
  {
    return ForwardUnitWeaponLuaThunk<&func_UnitWeaponIsFireControl_LuaFuncDef>();
  }

  /**
   * Forwards `register_UnitWeaponGetCurrentTarget_LuaFuncDef` to `func_UnitWeaponGetCurrentTarget_LuaFuncDef`.
   */
  CScrLuaInitForm* register_UnitWeaponGetCurrentTarget_LuaFuncDef()
  {
    return ForwardUnitWeaponLuaThunk<&func_UnitWeaponGetCurrentTarget_LuaFuncDef>();
  }

  /**
   * Forwards `register_UnitWeaponGetCurrentTargetPos_LuaFuncDef` to `func_UnitWeaponGetCurrentTargetPos_LuaFuncDef`.
   */
  CScrLuaInitForm* register_UnitWeaponGetCurrentTargetPos_LuaFuncDef()
  {
    return ForwardUnitWeaponLuaThunk<&func_UnitWeaponGetCurrentTargetPos_LuaFuncDef>();
  }

  /**
   * Forwards `register_UnitWeaponCanFire_LuaFuncDef` to `func_UnitWeaponCanFire_LuaFuncDef`.
   */
  CScrLuaInitForm* register_UnitWeaponCanFire_LuaFuncDef()
  {
    return ForwardUnitWeaponLuaThunk<&func_UnitWeaponCanFire_LuaFuncDef>();
  }

  /**
   * Forwards `register_UnitWeaponChangeFiringTolerance_LuaFuncDef` to
   * `func_UnitWeaponChangeFiringTolerance_LuaFuncDef`.
   */
  CScrLuaInitForm* register_UnitWeaponChangeFiringTolerance_LuaFuncDef()
  {
    return ForwardUnitWeaponLuaThunk<&func_UnitWeaponChangeFiringTolerance_LuaFuncDef>();
  }

  /**
   * Forwards `register_UnitWeaponChangeRateOfFire_LuaFuncDef` to `func_UnitWeaponChangeRateOfFire_LuaFuncDef`.
   */
  CScrLuaInitForm* register_UnitWeaponChangeRateOfFire_LuaFuncDef()
  {
    return ForwardUnitWeaponLuaThunk<&func_UnitWeaponChangeRateOfFire_LuaFuncDef>();
  }

  /**
   * Forwards `register_UnitWeaponChangeMinRadius_LuaFuncDef` to `func_UnitWeaponChangeMinRadius_LuaFuncDef`.
   */
  CScrLuaInitForm* register_UnitWeaponChangeMinRadius_LuaFuncDef()
  {
    return ForwardUnitWeaponLuaThunk<&func_UnitWeaponChangeMinRadius_LuaFuncDef>();
  }

  /**
   * Forwards `register_UnitWeaponChangeMaxRadius_LuaFuncDef` to `func_UnitWeaponChangeMaxRadius_LuaFuncDef`.
   */
  CScrLuaInitForm* register_UnitWeaponChangeMaxRadius_LuaFuncDef()
  {
    return ForwardUnitWeaponLuaThunk<&func_UnitWeaponChangeMaxRadius_LuaFuncDef>();
  }

  /**
   * Forwards `register_UnitWeaponChangeMaxHeightDiff_LuaFuncDef` to `func_UnitWeaponChangeMaxHeightDiff_LuaFuncDef`.
   */
  CScrLuaInitForm* register_UnitWeaponChangeMaxHeightDiff_LuaFuncDef()
  {
    return ForwardUnitWeaponLuaThunk<&func_UnitWeaponChangeMaxHeightDiff_LuaFuncDef>();
  }

  /**
   * Forwards `register_UnitWeaponChangeDamageType_LuaFuncDef` to `func_UnitWeaponChangeDamageType_LuaFuncDef`.
   */
  CScrLuaInitForm* register_UnitWeaponChangeDamageType_LuaFuncDef()
  {
    return ForwardUnitWeaponLuaThunk<&func_UnitWeaponChangeDamageType_LuaFuncDef>();
  }

  /**
   * Forwards `register_UnitWeaponChangeDamageRadius_LuaFuncDef` to `func_UnitWeaponChangeDamageRadius_LuaFuncDef`.
   */
  CScrLuaInitForm* register_UnitWeaponChangeDamageRadius_LuaFuncDef()
  {
    return ForwardUnitWeaponLuaThunk<&func_UnitWeaponChangeDamageRadius_LuaFuncDef>();
  }

  /**
   * Forwards `register_UnitWeaponChangeDamage_LuaFuncDef` to `func_UnitWeaponChangeDamage_LuaFuncDef`.
   */
  CScrLuaInitForm* register_UnitWeaponChangeDamage_LuaFuncDef()
  {
    return ForwardUnitWeaponLuaThunk<&func_UnitWeaponChangeDamage_LuaFuncDef>();
  }

  /**
   * Forwards `register_UnitWeaponSetFireTargetLayerCaps_LuaFuncDef` to
   * `func_UnitWeaponSetFireTargetLayerCaps_LuaFuncDef`.
   */
  CScrLuaInitForm* register_UnitWeaponSetFireTargetLayerCaps_LuaFuncDef()
  {
    return ForwardUnitWeaponLuaThunk<&func_UnitWeaponSetFireTargetLayerCaps_LuaFuncDef>();
  }

  /**
   * Forwards `register_UnitWeaponSetTargetingPriorities_LuaFuncDef` to
   * `func_UnitWeaponSetTargetingPriorities_LuaFuncDef`.
   */
  CScrLuaInitForm* register_UnitWeaponSetTargetingPriorities_LuaFuncDef()
  {
    return ForwardUnitWeaponLuaThunk<&func_UnitWeaponSetTargetingPriorities_LuaFuncDef>();
  }

  /**
   * Forwards `register_UnitWeaponGetFiringRandomness_LuaFuncDef` to `func_UnitWeaponGetFiringRandomness_LuaFuncDef`.
   */
  CScrLuaInitForm* register_UnitWeaponGetFiringRandomness_LuaFuncDef()
  {
    return ForwardUnitWeaponLuaThunk<&func_UnitWeaponGetFiringRandomness_LuaFuncDef>();
  }

  /**
   * Forwards `register_UnitWeaponSetFiringRandomness_LuaFuncDef` to `func_UnitWeaponSetFiringRandomness_LuaFuncDef`.
   */
  CScrLuaInitForm* register_UnitWeaponSetFiringRandomness_LuaFuncDef()
  {
    return ForwardUnitWeaponLuaThunk<&func_UnitWeaponSetFiringRandomness_LuaFuncDef>();
  }

  /**
   * Forwards `register_UnitWeaponGetFireClockPct_LuaFuncDef` to `func_UnitWeaponGetFireClockPct_LuaFuncDef`.
   */
  CScrLuaInitForm* register_UnitWeaponGetFireClockPct_LuaFuncDef()
  {
    return ForwardUnitWeaponLuaThunk<&func_UnitWeaponGetFireClockPct_LuaFuncDef>();
  }

  /**
   * Forwards `register_UnitWeaponChangeProjectileBlueprint_LuaFuncDef` to
   * `func_UnitWeaponChangeProjectileBlueprint_LuaFuncDef`.
   */
  CScrLuaInitForm* register_UnitWeaponChangeProjectileBlueprint_LuaFuncDef()
  {
    return ForwardUnitWeaponLuaThunk<&func_UnitWeaponChangeProjectileBlueprint_LuaFuncDef>();
  }

  /**
   * Forwards `register_UnitWeaponTransferTarget_LuaFuncDef` to `func_UnitWeaponTransferTarget_LuaFuncDef`.
   */
  CScrLuaInitForm* register_UnitWeaponTransferTarget_LuaFuncDef()
  {
    return ForwardUnitWeaponLuaThunk<&func_UnitWeaponTransferTarget_LuaFuncDef>();
  }

  /**
   * Forwards `register_UnitWeaponBeenDestroyed_LuaFuncDef` to `func_UnitWeaponBeenDestroyed_LuaFuncDef`.
   */
  CScrLuaInitForm* register_UnitWeaponBeenDestroyed_LuaFuncDef()
  {
    return ForwardUnitWeaponLuaThunk<&func_UnitWeaponBeenDestroyed_LuaFuncDef>();
  }
} // namespace moho

namespace
{
  /**
   * Drives this file's Lua binder registrations.
   *
   * Nothing in this tree reproduces that array, so a thunk that no source line
   * names is simply never run - the binder is never constructed, the form never
   * joins its init-form set, and the global it publishes is missing at runtime
   * with no diagnostic beyond FAF's own "access to nonexistent global
   * variable".
   *
   * This object is that call, and it is also the source-level invocation
   * that keeps the thunks out of the linker's dead-strip.
   */
  struct UnitWeaponLuaFunctionThunksLuaBinderBootstrap
  {
    UnitWeaponLuaFunctionThunksLuaBinderBootstrap()
    {
      (void)::moho::register_UnitWeaponPlaySound_LuaFuncDef();
      (void)::moho::register_UnitWeaponSetEnabled_LuaFuncDef();
      (void)::moho::register_UnitWeaponSetTargetEntity_LuaFuncDef();
      (void)::moho::register_UnitWeaponSetTargetGround_LuaFuncDef();
      (void)::moho::register_UnitWeaponResetTarget_LuaFuncDef();
      (void)::moho::register_UnitWeaponCreateProjectile_LuaFuncDef();
      (void)::moho::register_UnitWeaponDoInstaHit_LuaFuncDef();
      (void)::moho::register_UnitWeaponGetBlueprint_LuaFuncDef();
      (void)::moho::register_UnitWeaponGetProjectileBlueprint_LuaFuncDef();
      (void)::moho::register_UnitWeaponHasTarget_LuaFuncDef();
      (void)::moho::register_UnitWeaponFireWeapon_LuaFuncDef();
      (void)::moho::register_UnitWeaponSetFireControl_LuaFuncDef();
      (void)::moho::register_UnitWeaponIsFireControl_LuaFuncDef();
      (void)::moho::register_UnitWeaponGetCurrentTarget_LuaFuncDef();
      (void)::moho::register_UnitWeaponGetCurrentTargetPos_LuaFuncDef();
      (void)::moho::register_UnitWeaponCanFire_LuaFuncDef();
      (void)::moho::register_UnitWeaponChangeFiringTolerance_LuaFuncDef();
      (void)::moho::register_UnitWeaponChangeRateOfFire_LuaFuncDef();
      (void)::moho::register_UnitWeaponChangeMinRadius_LuaFuncDef();
      (void)::moho::register_UnitWeaponChangeMaxRadius_LuaFuncDef();
      (void)::moho::register_UnitWeaponChangeMaxHeightDiff_LuaFuncDef();
      (void)::moho::register_UnitWeaponChangeDamageType_LuaFuncDef();
      (void)::moho::register_UnitWeaponChangeDamageRadius_LuaFuncDef();
      (void)::moho::register_UnitWeaponChangeDamage_LuaFuncDef();
      (void)::moho::register_UnitWeaponSetFireTargetLayerCaps_LuaFuncDef();
      (void)::moho::register_UnitWeaponSetTargetingPriorities_LuaFuncDef();
      (void)::moho::register_UnitWeaponGetFiringRandomness_LuaFuncDef();
      (void)::moho::register_UnitWeaponSetFiringRandomness_LuaFuncDef();
      (void)::moho::register_UnitWeaponGetFireClockPct_LuaFuncDef();
      (void)::moho::register_UnitWeaponChangeProjectileBlueprint_LuaFuncDef();
      (void)::moho::register_UnitWeaponTransferTarget_LuaFuncDef();
      (void)::moho::register_UnitWeaponBeenDestroyed_LuaFuncDef();
    }
  };

  const UnitWeaponLuaFunctionThunksLuaBinderBootstrap gUnitWeaponLuaFunctionThunksLuaBinderBootstrap{};
} // namespace
