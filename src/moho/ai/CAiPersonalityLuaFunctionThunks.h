// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

namespace moho
{
  class CScrLuaInitForm;

  // Underlying Lua function-definition publishers referenced by this thunk pack.
  CScrLuaInitForm* func_CAiPersonalityGetPersonalityName_LuaFuncDef();
  CScrLuaInitForm* func_CAiPersonalityGetChatPersonality_LuaFuncDef();
  CScrLuaInitForm* func_CAiPersonalityGetDifficulty_LuaFuncDef();
  CScrLuaInitForm* func_CAiPersonalityAdjustDelay_LuaFuncDef();
  CScrLuaInitForm* func_CAiPersonalityGetArmySize_LuaFuncDef();
  CScrLuaInitForm* func_CAiPersonalityGetPlatoonSize_LuaFuncDef();
  CScrLuaInitForm* func_CAiPersonalityGetAttackFrequency_LuaFuncDef();
  CScrLuaInitForm* func_CAiPersonalityGetRepeatAttackFrequency_LuaFuncDef();
  CScrLuaInitForm* func_CAiPersonalityGetCounterForces_LuaFuncDef();
  CScrLuaInitForm* func_CAiPersonalityGetIntelGathering_LuaFuncDef();
  CScrLuaInitForm* func_CAiPersonalityGetCoordinatedAttacks_LuaFuncDef();
  CScrLuaInitForm* func_CAiPersonalityGetExpansionDriven_LuaFuncDef();
  CScrLuaInitForm* func_CAiPersonalityGetTechAdvancement_LuaFuncDef();
  CScrLuaInitForm* func_CAiPersonalityGetUpgradesDriven_LuaFuncDef();
  CScrLuaInitForm* func_CAiPersonalityGetDefenseDriven_LuaFuncDef();
  CScrLuaInitForm* func_CAiPersonalityGetEconomyDriven_LuaFuncDef();
  CScrLuaInitForm* func_CAiPersonalityGetFactoryTycoon_LuaFuncDef();
  CScrLuaInitForm* func_CAiPersonalityGetIntelBuildingTycoon_LuaFuncDef();
  CScrLuaInitForm* func_CAiPersonalityGetSuperWeaponTendency_LuaFuncDef();
  CScrLuaInitForm* func_CAiPersonalityGetFavouriteStructures_LuaFuncDef();
  CScrLuaInitForm* func_CAiPersonalityGetAirUnitsEmphasis_LuaFuncDef();
  CScrLuaInitForm* func_CAiPersonalityGetTankUnitsEmphasis_LuaFuncDef();
  CScrLuaInitForm* func_CAiPersonalityGetBotUnitsEmphasis_LuaFuncDef();
  CScrLuaInitForm* func_CAiPersonalityGetSeaUnitsEmphasis_LuaFuncDef();
  CScrLuaInitForm* func_CAiPersonalityGetSpecialtyForcesEmphasis_LuaFuncDef();
  CScrLuaInitForm* func_CAiPersonalityGetSupportUnitsEmphasis_LuaFuncDef();
  CScrLuaInitForm* func_CAiPersonalityGetDirectDamageEmphasis_LuaFuncDef();
  CScrLuaInitForm* func_CAiPersonalityGetInDirectDamageEmphasis_LuaFuncDef();
  CScrLuaInitForm* func_CAiPersonalityGetFavouriteUnits_LuaFuncDef();
  CScrLuaInitForm* func_CAiPersonalityGetSurvivalEmphasis_LuaFuncDef();
  CScrLuaInitForm* func_CAiPersonalityGetTeamSupport_LuaFuncDef();
  CScrLuaInitForm* func_CAiPersonalityGetFormationUse_LuaFuncDef();
  CScrLuaInitForm* func_CAiPersonalityGetTargetSpread_LuaFuncDef();
  CScrLuaInitForm* func_CAiPersonalityGetQuittingTendency_LuaFuncDef();
  CScrLuaInitForm* func_CAiPersonalityGetChatFrequency_LuaFuncDef();

  /**
   * Saves current `sim` Lua-init form chain head and relinks it to the
   * AI-personality startup anchor lane.
   */
  CScrLuaInitForm* register_sim_SimInits_mForms_aiPersonalityStartupAnchor();

  /**
   * Forwards the startup thunk to `func_CAiPersonalityGetPersonalityName_LuaFuncDef`.
   */
  CScrLuaInitForm* j_func_CAiPersonalityGetPersonalityName_LuaFuncDef();

  /**
   * Forwards the startup thunk to `func_CAiPersonalityGetChatPersonality_LuaFuncDef`.
   */
  CScrLuaInitForm* register_CAiPersonalityGetChatPersonality_LuaFuncDef();

  /**
   * Forwards the startup thunk to `func_CAiPersonalityGetDifficulty_LuaFuncDef`.
   */
  CScrLuaInitForm* j_func_CAiPersonalityGetDifficulty_LuaFuncDef();

  /**
   * Forwards the startup thunk to `func_CAiPersonalityAdjustDelay_LuaFuncDef`.
   */
  CScrLuaInitForm* register_CAiPersonalityAdjustDelay_LuaFuncDef();

  /**
   * Forwards the startup thunk to `func_CAiPersonalityGetArmySize_LuaFuncDef`.
   */
  CScrLuaInitForm* register_CAiPersonalityGetArmySize_LuaFuncDef();

  /**
   * Forwards the startup thunk to `func_CAiPersonalityGetPlatoonSize_LuaFuncDef`.
   */
  CScrLuaInitForm* j_func_CAiPersonalityGetPlatoonSize_LuaFuncDef();

  /**
   * Forwards the startup thunk to `func_CAiPersonalityGetAttackFrequency_LuaFuncDef`.
   */
  CScrLuaInitForm* j_func_CAiPersonalityGetAttackFrequency_LuaFuncDef();

  /**
   * Forwards the startup thunk to `func_CAiPersonalityGetRepeatAttackFrequency_LuaFuncDef`.
   */
  CScrLuaInitForm* j_func_CAiPersonalityGetRepeatAttackFrequency_LuaFuncDef();

  /**
   * Forwards the startup thunk to `func_CAiPersonalityGetCounterForces_LuaFuncDef`.
   */
  CScrLuaInitForm* j_func_CAiPersonalityGetCounterForces_LuaFuncDef();

  /**
   * Forwards the startup thunk to `func_CAiPersonalityGetIntelGathering_LuaFuncDef`.
   */
  CScrLuaInitForm* register_CAiPersonalityGetIntelGathering_LuaFuncDef();

  /**
   * Forwards the startup thunk to `func_CAiPersonalityGetCoordinatedAttacks_LuaFuncDef`.
   */
  CScrLuaInitForm* register_CAiPersonalityGetCoordinatedAttacks_LuaFuncDef();

  /**
   * Forwards the startup thunk to `func_CAiPersonalityGetExpansionDriven_LuaFuncDef`.
   */
  CScrLuaInitForm* j_func_CAiPersonalityGetExpansionDriven_LuaFuncDef();

  /**
   * Forwards the startup thunk to `func_CAiPersonalityGetTechAdvancement_LuaFuncDef`.
   */
  CScrLuaInitForm* j_func_CAiPersonalityGetTechAdvancement_LuaFuncDef();

  /**
   * Forwards the startup thunk to `func_CAiPersonalityGetUpgradesDriven_LuaFuncDef`.
   */
  CScrLuaInitForm* register_CAiPersonalityGetUpgradesDriven_LuaFuncDef();

  /**
   * Forwards the startup thunk to `func_CAiPersonalityGetDefenseDriven_LuaFuncDef`.
   */
  CScrLuaInitForm* j_func_CAiPersonalityGetDefenseDriven_LuaFuncDef();

  /**
   * Forwards the startup thunk to `func_CAiPersonalityGetEconomyDriven_LuaFuncDef`.
   */
  CScrLuaInitForm* j_func_CAiPersonalityGetEconomyDriven_LuaFuncDef();

  /**
   * Forwards the startup thunk to `func_CAiPersonalityGetFactoryTycoon_LuaFuncDef`.
   */
  CScrLuaInitForm* register_CAiPersonalityGetFactoryTycoon_LuaFuncDef();

  /**
   * Forwards the startup thunk to `func_CAiPersonalityGetIntelBuildingTycoon_LuaFuncDef`.
   */
  CScrLuaInitForm* j_func_CAiPersonalityGetIntelBuildingTycoon_LuaFuncDef();

  /**
   * Forwards the startup thunk to `func_CAiPersonalityGetSuperWeaponTendency_LuaFuncDef`.
   */
  CScrLuaInitForm* j_func_CAiPersonalityGetSuperWeaponTendency_LuaFuncDef();

  /**
   * Forwards the startup thunk to `func_CAiPersonalityGetFavouriteStructures_LuaFuncDef`.
   */
  CScrLuaInitForm* j_func_CAiPersonalityGetFavouriteStructures_LuaFuncDef();

  /**
   * Forwards the startup thunk to `func_CAiPersonalityGetAirUnitsEmphasis_LuaFuncDef`.
   */
  CScrLuaInitForm* j_func_CAiPersonalityGetAirUnitsEmphasis_LuaFuncDef();

  /**
   * Forwards the startup thunk to `func_CAiPersonalityGetTankUnitsEmphasis_LuaFuncDef`.
   */
  CScrLuaInitForm* j_func_CAiPersonalityGetTankUnitsEmphasis_LuaFuncDef();

  /**
   * Forwards the startup thunk to `func_CAiPersonalityGetBotUnitsEmphasis_LuaFuncDef`.
   */
  CScrLuaInitForm* register_CAiPersonalityGetBotUnitsEmphasis_LuaFuncDef();

  /**
   * Forwards the startup thunk to `func_CAiPersonalityGetSeaUnitsEmphasis_LuaFuncDef`.
   */
  CScrLuaInitForm* j_func_CAiPersonalityGetSeaUnitsEmphasis_LuaFuncDef();

  /**
   * Forwards the startup thunk to `func_CAiPersonalityGetSpecialtyForcesEmphasis_LuaFuncDef`.
   */
  CScrLuaInitForm* j_func_CAiPersonalityGetSpecialtyForcesEmphasis_LuaFuncDef();

  /**
   * Forwards the startup thunk to `func_CAiPersonalityGetSupportUnitsEmphasis_LuaFuncDef`.
   */
  CScrLuaInitForm* register_CAiPersonalityGetSupportUnitsEmphasis_LuaFuncDef();

  /**
   * Forwards the startup thunk to `func_CAiPersonalityGetDirectDamageEmphasis_LuaFuncDef`.
   */
  CScrLuaInitForm* j_func_CAiPersonalityGetDirectDamageEmphasis_LuaFuncDef();

  /**
   * Forwards the startup thunk to `func_CAiPersonalityGetInDirectDamageEmphasis_LuaFuncDef`.
   */
  CScrLuaInitForm* register_CAiPersonalityGetInDirectDamageEmphasis_LuaFuncDef();

  /**
   * Forwards the startup thunk to `func_CAiPersonalityGetFavouriteUnits_LuaFuncDef`.
   */
  CScrLuaInitForm* register_CAiPersonalityGetFavouriteUnits_LuaFuncDef();

  /**
   * Forwards the startup thunk to `func_CAiPersonalityGetSurvivalEmphasis_LuaFuncDef`.
   */
  CScrLuaInitForm* j_func_CAiPersonalityGetSurvivalEmphasis_LuaFuncDef();

  /**
   * Forwards the startup thunk to `func_CAiPersonalityGetTeamSupport_LuaFuncDef`.
   */
  CScrLuaInitForm* j_func_CAiPersonalityGetTeamSupport_LuaFuncDef();

  /**
   * Forwards the startup thunk to `func_CAiPersonalityGetFormationUse_LuaFuncDef`.
   */
  CScrLuaInitForm* register_CAiPersonalityGetFormationUse_LuaFuncDef();

  /**
   * Forwards the startup thunk to `func_CAiPersonalityGetTargetSpread_LuaFuncDef`.
   */
  CScrLuaInitForm* j_func_CAiPersonalityGetTargetSpread_LuaFuncDef();

  /**
   * Forwards the startup thunk to `func_CAiPersonalityGetQuittingTendency_LuaFuncDef`.
   */
  CScrLuaInitForm* register_CAiPersonalityGetQuittingTendency_LuaFuncDef();

  /**
   * Forwards the startup thunk to `func_CAiPersonalityGetChatFrequency_LuaFuncDef`.
   */
  CScrLuaInitForm* register_CAiPersonalityGetChatFrequency_LuaFuncDef();
} // namespace moho
