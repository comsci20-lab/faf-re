// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#include "moho/lua/CScrLuaInitForm.h"

namespace
{
  template <moho::CScrLuaInitForm* (*Target)()>
  [[nodiscard]] moho::CScrLuaInitForm* ForwardProjectileLuaThunk() noexcept
  {
    return Target();
  }
} // namespace

namespace moho
{
  CScrLuaInitForm* func_ProjectileGetLauncher_LuaFuncDef();
  CScrLuaInitForm* func_ProjectileGetTrackingTarget_LuaFuncDef();
  CScrLuaInitForm* func_ProjectileGetCurrentTargetPosition_LuaFuncDef();
  CScrLuaInitForm* func_ProjectileSetNewTarget_LuaFuncDef();
  CScrLuaInitForm* func_ProjectileSetNewTargetGround_LuaFuncDef();
  CScrLuaInitForm* func_ProjectileSetLifetime_LuaFuncDef();
  CScrLuaInitForm* func_ProjectileSetDamage_LuaFuncDef();
  CScrLuaInitForm* func_ProjectileSetMaxSpeed_LuaFuncDef();
  CScrLuaInitForm* func_ProjectileSetAcceleration_LuaFuncDef();
  CScrLuaInitForm* func_ProjectileSetBallisticAcceleration_LuaFuncDef();
  CScrLuaInitForm* func_ProjectileSetDestroyOnWater_LuaFuncDef();
  CScrLuaInitForm* func_ProjectileSetTurnRate_LuaFuncDef();
  CScrLuaInitForm* func_ProjectileGetCurrentSpeed_LuaFuncDef();
  CScrLuaInitForm* func_ProjectileGetVelocity_LuaFuncDef();
  CScrLuaInitForm* func_ProjectileSetVelocity_LuaFuncDef();
  CScrLuaInitForm* func_ProjectileSetScaleVelocity_LuaFuncDef();
  CScrLuaInitForm* func_ProjectileSetLocalAngularVelocity_LuaFuncDef();
  CScrLuaInitForm* func_ProjectileSetCollision_LuaFuncDef();
  CScrLuaInitForm* func_ProjectileSetCollideSurface_LuaFuncDef();
  CScrLuaInitForm* func_ProjectileSetCollideEntity_LuaFuncDef();
  CScrLuaInitForm* func_ProjectileStayUnderwater_LuaFuncDef();
  CScrLuaInitForm* func_ProjectileTrackTarget_LuaFuncDef();
  CScrLuaInitForm* func_ProjectileSetStayUpright_LuaFuncDef();
  CScrLuaInitForm* func_ProjectileSetVelocityAlign_LuaFuncDef();
  CScrLuaInitForm* func_ProjectileCreateChildProjectile_LuaFuncDef();
  CScrLuaInitForm* func_ProjectileSetVelocityRandomUpVector_LuaFuncDef();
  CScrLuaInitForm* func_ProjectileChangeMaxZigZag_LuaFuncDef();
  CScrLuaInitForm* func_ProjectileChangeZigZagFrequency_LuaFuncDef();
  CScrLuaInitForm* func_ProjectileChangeDetonateAboveHeight_LuaFuncDef();
  CScrLuaInitForm* func_ProjectileChangeDetonateBelowHeight_LuaFuncDef();

  CScrLuaInitForm* register_ProjectileGetLauncher_LuaFuncDef()
  {
    return ForwardProjectileLuaThunk<&func_ProjectileGetLauncher_LuaFuncDef>();
  }

  CScrLuaInitForm* register_ProjectileGetTrackingTarget_LuaFuncDef()
  {
    return ForwardProjectileLuaThunk<&func_ProjectileGetTrackingTarget_LuaFuncDef>();
  }

  CScrLuaInitForm* register_ProjectileGetCurrentTargetPosition_LuaFuncDef()
  {
    return ForwardProjectileLuaThunk<&func_ProjectileGetCurrentTargetPosition_LuaFuncDef>();
  }

  CScrLuaInitForm* register_ProjectileSetNewTarget_LuaFuncDef()
  {
    return ForwardProjectileLuaThunk<&func_ProjectileSetNewTarget_LuaFuncDef>();
  }

  CScrLuaInitForm* register_ProjectileSetNewTargetGround_LuaFuncDef()
  {
    return ForwardProjectileLuaThunk<&func_ProjectileSetNewTargetGround_LuaFuncDef>();
  }

  CScrLuaInitForm* register_ProjectileSetLifetime_LuaFuncDef()
  {
    return ForwardProjectileLuaThunk<&func_ProjectileSetLifetime_LuaFuncDef>();
  }

  CScrLuaInitForm* register_ProjectileSetDamage_LuaFuncDef()
  {
    return ForwardProjectileLuaThunk<&func_ProjectileSetDamage_LuaFuncDef>();
  }

  CScrLuaInitForm* register_ProjectileSetMaxSpeed_LuaFuncDef()
  {
    return ForwardProjectileLuaThunk<&func_ProjectileSetMaxSpeed_LuaFuncDef>();
  }

  CScrLuaInitForm* register_ProjectileSetAcceleration_LuaFuncDef()
  {
    return ForwardProjectileLuaThunk<&func_ProjectileSetAcceleration_LuaFuncDef>();
  }

  CScrLuaInitForm* register_ProjectileSetBallisticAcceleration_LuaFuncDef()
  {
    return ForwardProjectileLuaThunk<&func_ProjectileSetBallisticAcceleration_LuaFuncDef>();
  }

  CScrLuaInitForm* register_ProjectileSetDestroyOnWater_LuaFuncDef()
  {
    return ForwardProjectileLuaThunk<&func_ProjectileSetDestroyOnWater_LuaFuncDef>();
  }

  CScrLuaInitForm* register_ProjectileSetTurnRate_LuaFuncDef()
  {
    return ForwardProjectileLuaThunk<&func_ProjectileSetTurnRate_LuaFuncDef>();
  }

  CScrLuaInitForm* j_func_ProjectileGetCurrentSpeed_LuaFuncDef()
  {
    return ForwardProjectileLuaThunk<&func_ProjectileGetCurrentSpeed_LuaFuncDef>();
  }

  CScrLuaInitForm* register_ProjectileGetVelocity_LuaFuncDef()
  {
    return ForwardProjectileLuaThunk<&func_ProjectileGetVelocity_LuaFuncDef>();
  }

  CScrLuaInitForm* register_ProjectileSetVelocity_LuaFuncDef()
  {
    return ForwardProjectileLuaThunk<&func_ProjectileSetVelocity_LuaFuncDef>();
  }

  CScrLuaInitForm* register_ProjectileSetScaleVelocity_LuaFuncDef()
  {
    return ForwardProjectileLuaThunk<&func_ProjectileSetScaleVelocity_LuaFuncDef>();
  }

  CScrLuaInitForm* j_func_ProjectileSetLocalAngularVelocity_LuaFuncDef()
  {
    return ForwardProjectileLuaThunk<&func_ProjectileSetLocalAngularVelocity_LuaFuncDef>();
  }

  CScrLuaInitForm* j_func_ProjectileSetCollision_LuaFuncDef()
  {
    return ForwardProjectileLuaThunk<&func_ProjectileSetCollision_LuaFuncDef>();
  }

  CScrLuaInitForm* register_ProjectileSetCollideSurface_LuaFuncDef()
  {
    return ForwardProjectileLuaThunk<&func_ProjectileSetCollideSurface_LuaFuncDef>();
  }

  CScrLuaInitForm* register_ProjectileSetCollideEntity_LuaFuncDef()
  {
    return ForwardProjectileLuaThunk<&func_ProjectileSetCollideEntity_LuaFuncDef>();
  }

  CScrLuaInitForm* register_ProjectileStayUnderwater_LuaFuncDef()
  {
    return ForwardProjectileLuaThunk<&func_ProjectileStayUnderwater_LuaFuncDef>();
  }

  CScrLuaInitForm* register_ProjectileTrackTarget_LuaFuncDef()
  {
    return ForwardProjectileLuaThunk<&func_ProjectileTrackTarget_LuaFuncDef>();
  }

  CScrLuaInitForm* register_ProjectileSetStayUpright_LuaFuncDef()
  {
    return ForwardProjectileLuaThunk<&func_ProjectileSetStayUpright_LuaFuncDef>();
  }

  CScrLuaInitForm* register_ProjectileSetVelocityAlign_LuaFuncDef()
  {
    return ForwardProjectileLuaThunk<&func_ProjectileSetVelocityAlign_LuaFuncDef>();
  }

  CScrLuaInitForm* j_func_ProjectileCreateChildProjectile_LuaFuncDef()
  {
    return ForwardProjectileLuaThunk<&func_ProjectileCreateChildProjectile_LuaFuncDef>();
  }

  CScrLuaInitForm* register_ProjectileSetVelocityRandomUpVector_LuaFuncDef()
  {
    return ForwardProjectileLuaThunk<&func_ProjectileSetVelocityRandomUpVector_LuaFuncDef>();
  }

  CScrLuaInitForm* j_func_ProjectileChangeMaxZigZag_LuaFuncDef()
  {
    return ForwardProjectileLuaThunk<&func_ProjectileChangeMaxZigZag_LuaFuncDef>();
  }

  CScrLuaInitForm* register_ProjectileChangeZigZagFrequency_LuaFuncDef()
  {
    return ForwardProjectileLuaThunk<&func_ProjectileChangeZigZagFrequency_LuaFuncDef>();
  }

  CScrLuaInitForm* register_ProjectileChangeDetonateAboveHeight_LuaFuncDef()
  {
    return ForwardProjectileLuaThunk<&func_ProjectileChangeDetonateAboveHeight_LuaFuncDef>();
  }

  CScrLuaInitForm* j_func_ProjectileChangeDetonateBelowHeight_LuaFuncDef()
  {
    return ForwardProjectileLuaThunk<&func_ProjectileChangeDetonateBelowHeight_LuaFuncDef>();
  }
} // namespace moho

namespace
{
  struct ProjectileLuaFunctionThunksBootstrap
  {
    ProjectileLuaFunctionThunksBootstrap()
    {
      (void)moho::register_ProjectileGetLauncher_LuaFuncDef();
      (void)moho::register_ProjectileGetTrackingTarget_LuaFuncDef();
      (void)moho::register_ProjectileGetCurrentTargetPosition_LuaFuncDef();
      (void)moho::register_ProjectileSetNewTarget_LuaFuncDef();
      (void)moho::register_ProjectileSetNewTargetGround_LuaFuncDef();
      (void)moho::register_ProjectileSetLifetime_LuaFuncDef();
      (void)moho::register_ProjectileSetDamage_LuaFuncDef();
      (void)moho::register_ProjectileSetMaxSpeed_LuaFuncDef();
      (void)moho::register_ProjectileSetAcceleration_LuaFuncDef();
      (void)moho::register_ProjectileSetBallisticAcceleration_LuaFuncDef();
      (void)moho::register_ProjectileSetDestroyOnWater_LuaFuncDef();
      (void)moho::register_ProjectileSetTurnRate_LuaFuncDef();
      (void)moho::j_func_ProjectileGetCurrentSpeed_LuaFuncDef();
      (void)moho::register_ProjectileGetVelocity_LuaFuncDef();
      (void)moho::register_ProjectileSetVelocity_LuaFuncDef();
      (void)moho::register_ProjectileSetScaleVelocity_LuaFuncDef();
      (void)moho::j_func_ProjectileSetLocalAngularVelocity_LuaFuncDef();
      (void)moho::j_func_ProjectileSetCollision_LuaFuncDef();
      (void)moho::register_ProjectileSetCollideSurface_LuaFuncDef();
      (void)moho::register_ProjectileSetCollideEntity_LuaFuncDef();
      (void)moho::register_ProjectileStayUnderwater_LuaFuncDef();
      (void)moho::register_ProjectileTrackTarget_LuaFuncDef();
      (void)moho::register_ProjectileSetStayUpright_LuaFuncDef();
      (void)moho::register_ProjectileSetVelocityAlign_LuaFuncDef();
      (void)moho::j_func_ProjectileCreateChildProjectile_LuaFuncDef();
      (void)moho::register_ProjectileSetVelocityRandomUpVector_LuaFuncDef();
      (void)moho::j_func_ProjectileChangeMaxZigZag_LuaFuncDef();
      (void)moho::register_ProjectileChangeZigZagFrequency_LuaFuncDef();
      (void)moho::register_ProjectileChangeDetonateAboveHeight_LuaFuncDef();
      (void)moho::j_func_ProjectileChangeDetonateBelowHeight_LuaFuncDef();
    }
  };

  [[maybe_unused]] ProjectileLuaFunctionThunksBootstrap gProjectileLuaFunctionThunksBootstrap;
} // namespace
