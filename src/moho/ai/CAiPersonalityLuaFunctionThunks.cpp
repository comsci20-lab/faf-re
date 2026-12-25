// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#include "moho/ai/CAiPersonalityLuaFunctionThunks.h"

#include <cstring>

#include "moho/lua/CScrLuaClassBinder.h"
#include "moho/ai/CAiPersonality.h"
#include "moho/lua/CScrLuaInitForm.h"
#include "moho/lua/CScrLuaObjectFactory.h"

namespace
{
  template <moho::CScrLuaInitForm* (*Target)()>
  [[nodiscard]] moho::CScrLuaInitForm* ForwardAiPersonalityLuaThunk() noexcept
  {
    return Target();
  }

  struct CAiPersonalityLuaFunctionThunksBootstrap
  {
    CAiPersonalityLuaFunctionThunksBootstrap()
    {
      (void)moho::register_sim_SimInits_mForms_aiPersonalityStartupAnchor();
      (void)moho::j_func_CAiPersonalityGetPersonalityName_LuaFuncDef();
      (void)moho::register_CAiPersonalityGetChatPersonality_LuaFuncDef();
      (void)moho::j_func_CAiPersonalityGetDifficulty_LuaFuncDef();
      (void)moho::register_CAiPersonalityAdjustDelay_LuaFuncDef();
      (void)moho::register_CAiPersonalityGetArmySize_LuaFuncDef();
      (void)moho::j_func_CAiPersonalityGetPlatoonSize_LuaFuncDef();
      (void)moho::j_func_CAiPersonalityGetAttackFrequency_LuaFuncDef();
      (void)moho::j_func_CAiPersonalityGetRepeatAttackFrequency_LuaFuncDef();
      (void)moho::j_func_CAiPersonalityGetCounterForces_LuaFuncDef();
      (void)moho::register_CAiPersonalityGetIntelGathering_LuaFuncDef();
      (void)moho::register_CAiPersonalityGetCoordinatedAttacks_LuaFuncDef();
      (void)moho::j_func_CAiPersonalityGetExpansionDriven_LuaFuncDef();
      (void)moho::j_func_CAiPersonalityGetTechAdvancement_LuaFuncDef();
      (void)moho::register_CAiPersonalityGetUpgradesDriven_LuaFuncDef();
      (void)moho::j_func_CAiPersonalityGetDefenseDriven_LuaFuncDef();
      (void)moho::j_func_CAiPersonalityGetEconomyDriven_LuaFuncDef();
      (void)moho::register_CAiPersonalityGetFactoryTycoon_LuaFuncDef();
      (void)moho::j_func_CAiPersonalityGetIntelBuildingTycoon_LuaFuncDef();
      (void)moho::j_func_CAiPersonalityGetSuperWeaponTendency_LuaFuncDef();
      (void)moho::j_func_CAiPersonalityGetFavouriteStructures_LuaFuncDef();
      (void)moho::j_func_CAiPersonalityGetAirUnitsEmphasis_LuaFuncDef();
      (void)moho::j_func_CAiPersonalityGetTankUnitsEmphasis_LuaFuncDef();
      (void)moho::register_CAiPersonalityGetBotUnitsEmphasis_LuaFuncDef();
      (void)moho::j_func_CAiPersonalityGetSeaUnitsEmphasis_LuaFuncDef();
      (void)moho::j_func_CAiPersonalityGetSpecialtyForcesEmphasis_LuaFuncDef();
      (void)moho::register_CAiPersonalityGetSupportUnitsEmphasis_LuaFuncDef();
      (void)moho::j_func_CAiPersonalityGetDirectDamageEmphasis_LuaFuncDef();
      (void)moho::register_CAiPersonalityGetInDirectDamageEmphasis_LuaFuncDef();
      (void)moho::register_CAiPersonalityGetFavouriteUnits_LuaFuncDef();
      (void)moho::j_func_CAiPersonalityGetSurvivalEmphasis_LuaFuncDef();
      (void)moho::j_func_CAiPersonalityGetTeamSupport_LuaFuncDef();
      (void)moho::register_CAiPersonalityGetFormationUse_LuaFuncDef();
      (void)moho::j_func_CAiPersonalityGetTargetSpread_LuaFuncDef();
      (void)moho::register_CAiPersonalityGetQuittingTendency_LuaFuncDef();
      (void)moho::register_CAiPersonalityGetChatFrequency_LuaFuncDef();
    }
  };

  [[maybe_unused]] CAiPersonalityLuaFunctionThunksBootstrap gCAiPersonalityLuaFunctionThunksBootstrap;
} // namespace

namespace moho
{
  class CAiPersonality;

  /**
   * Saves current `sim` Lua-init form chain head and relinks it to the
   * AI-personality startup anchor lane.
   */
  CScrLuaInitForm* register_sim_SimInits_mForms_aiPersonalityStartupAnchor()
  {
    static CScrLuaClassBinder binder(
      moho::SCR_SimLuaInitSet(),
      "moho.aipersonality_methods",
      &CScrLuaMetatableFactory<CAiPersonality>::Instance(),
      "CAiPersonality",
      ""
    );
    return &binder;
  }

  /**
   * Forwards the startup thunk to `func_CAiPersonalityGetPersonalityName_LuaFuncDef`.
   */
  CScrLuaInitForm* j_func_CAiPersonalityGetPersonalityName_LuaFuncDef()
  {
    return ForwardAiPersonalityLuaThunk<&func_CAiPersonalityGetPersonalityName_LuaFuncDef>();
  }

  /**
   * Forwards the startup thunk to `func_CAiPersonalityGetChatPersonality_LuaFuncDef`.
   */
  CScrLuaInitForm* register_CAiPersonalityGetChatPersonality_LuaFuncDef()
  {
    return ForwardAiPersonalityLuaThunk<&func_CAiPersonalityGetChatPersonality_LuaFuncDef>();
  }

  /**
   * Forwards the startup thunk to `func_CAiPersonalityGetDifficulty_LuaFuncDef`.
   */
  CScrLuaInitForm* j_func_CAiPersonalityGetDifficulty_LuaFuncDef()
  {
    return ForwardAiPersonalityLuaThunk<&func_CAiPersonalityGetDifficulty_LuaFuncDef>();
  }

  /**
   * Forwards the startup thunk to `func_CAiPersonalityAdjustDelay_LuaFuncDef`.
   */
  CScrLuaInitForm* register_CAiPersonalityAdjustDelay_LuaFuncDef()
  {
    return ForwardAiPersonalityLuaThunk<&func_CAiPersonalityAdjustDelay_LuaFuncDef>();
  }

  /**
   * Forwards the startup thunk to `func_CAiPersonalityGetArmySize_LuaFuncDef`.
   */
  CScrLuaInitForm* register_CAiPersonalityGetArmySize_LuaFuncDef()
  {
    return ForwardAiPersonalityLuaThunk<&func_CAiPersonalityGetArmySize_LuaFuncDef>();
  }

  /**
   * Forwards the startup thunk to `func_CAiPersonalityGetPlatoonSize_LuaFuncDef`.
   */
  CScrLuaInitForm* j_func_CAiPersonalityGetPlatoonSize_LuaFuncDef()
  {
    return ForwardAiPersonalityLuaThunk<&func_CAiPersonalityGetPlatoonSize_LuaFuncDef>();
  }

  /**
   * Forwards the startup thunk to `func_CAiPersonalityGetAttackFrequency_LuaFuncDef`.
   */
  CScrLuaInitForm* j_func_CAiPersonalityGetAttackFrequency_LuaFuncDef()
  {
    return ForwardAiPersonalityLuaThunk<&func_CAiPersonalityGetAttackFrequency_LuaFuncDef>();
  }

  /**
   * Forwards the startup thunk to `func_CAiPersonalityGetRepeatAttackFrequency_LuaFuncDef`.
   */
  CScrLuaInitForm* j_func_CAiPersonalityGetRepeatAttackFrequency_LuaFuncDef()
  {
    return ForwardAiPersonalityLuaThunk<&func_CAiPersonalityGetRepeatAttackFrequency_LuaFuncDef>();
  }

  /**
   * Forwards the startup thunk to `func_CAiPersonalityGetCounterForces_LuaFuncDef`.
   */
  CScrLuaInitForm* j_func_CAiPersonalityGetCounterForces_LuaFuncDef()
  {
    return ForwardAiPersonalityLuaThunk<&func_CAiPersonalityGetCounterForces_LuaFuncDef>();
  }

  /**
   * Forwards the startup thunk to `func_CAiPersonalityGetIntelGathering_LuaFuncDef`.
   */
  CScrLuaInitForm* register_CAiPersonalityGetIntelGathering_LuaFuncDef()
  {
    return ForwardAiPersonalityLuaThunk<&func_CAiPersonalityGetIntelGathering_LuaFuncDef>();
  }

  /**
   * Forwards the startup thunk to `func_CAiPersonalityGetCoordinatedAttacks_LuaFuncDef`.
   */
  CScrLuaInitForm* register_CAiPersonalityGetCoordinatedAttacks_LuaFuncDef()
  {
    return ForwardAiPersonalityLuaThunk<&func_CAiPersonalityGetCoordinatedAttacks_LuaFuncDef>();
  }

  /**
   * Forwards the startup thunk to `func_CAiPersonalityGetExpansionDriven_LuaFuncDef`.
   */
  CScrLuaInitForm* j_func_CAiPersonalityGetExpansionDriven_LuaFuncDef()
  {
    return ForwardAiPersonalityLuaThunk<&func_CAiPersonalityGetExpansionDriven_LuaFuncDef>();
  }

  /**
   * Forwards the startup thunk to `func_CAiPersonalityGetTechAdvancement_LuaFuncDef`.
   */
  CScrLuaInitForm* j_func_CAiPersonalityGetTechAdvancement_LuaFuncDef()
  {
    return ForwardAiPersonalityLuaThunk<&func_CAiPersonalityGetTechAdvancement_LuaFuncDef>();
  }

  /**
   * Forwards the startup thunk to `func_CAiPersonalityGetUpgradesDriven_LuaFuncDef`.
   */
  CScrLuaInitForm* register_CAiPersonalityGetUpgradesDriven_LuaFuncDef()
  {
    return ForwardAiPersonalityLuaThunk<&func_CAiPersonalityGetUpgradesDriven_LuaFuncDef>();
  }

  /**
   * Forwards the startup thunk to `func_CAiPersonalityGetDefenseDriven_LuaFuncDef`.
   */
  CScrLuaInitForm* j_func_CAiPersonalityGetDefenseDriven_LuaFuncDef()
  {
    return ForwardAiPersonalityLuaThunk<&func_CAiPersonalityGetDefenseDriven_LuaFuncDef>();
  }

  /**
   * Forwards the startup thunk to `func_CAiPersonalityGetEconomyDriven_LuaFuncDef`.
   */
  CScrLuaInitForm* j_func_CAiPersonalityGetEconomyDriven_LuaFuncDef()
  {
    return ForwardAiPersonalityLuaThunk<&func_CAiPersonalityGetEconomyDriven_LuaFuncDef>();
  }

  /**
   * Forwards the startup thunk to `func_CAiPersonalityGetFactoryTycoon_LuaFuncDef`.
   */
  CScrLuaInitForm* register_CAiPersonalityGetFactoryTycoon_LuaFuncDef()
  {
    return ForwardAiPersonalityLuaThunk<&func_CAiPersonalityGetFactoryTycoon_LuaFuncDef>();
  }

  /**
   * Forwards the startup thunk to `func_CAiPersonalityGetIntelBuildingTycoon_LuaFuncDef`.
   */
  CScrLuaInitForm* j_func_CAiPersonalityGetIntelBuildingTycoon_LuaFuncDef()
  {
    return ForwardAiPersonalityLuaThunk<&func_CAiPersonalityGetIntelBuildingTycoon_LuaFuncDef>();
  }

  /**
   * Forwards the startup thunk to `func_CAiPersonalityGetSuperWeaponTendency_LuaFuncDef`.
   */
  CScrLuaInitForm* j_func_CAiPersonalityGetSuperWeaponTendency_LuaFuncDef()
  {
    return ForwardAiPersonalityLuaThunk<&func_CAiPersonalityGetSuperWeaponTendency_LuaFuncDef>();
  }

  /**
   * Forwards the startup thunk to `func_CAiPersonalityGetFavouriteStructures_LuaFuncDef`.
   */
  CScrLuaInitForm* j_func_CAiPersonalityGetFavouriteStructures_LuaFuncDef()
  {
    return ForwardAiPersonalityLuaThunk<&func_CAiPersonalityGetFavouriteStructures_LuaFuncDef>();
  }

  /**
   * Forwards the startup thunk to `func_CAiPersonalityGetAirUnitsEmphasis_LuaFuncDef`.
   */
  CScrLuaInitForm* j_func_CAiPersonalityGetAirUnitsEmphasis_LuaFuncDef()
  {
    return ForwardAiPersonalityLuaThunk<&func_CAiPersonalityGetAirUnitsEmphasis_LuaFuncDef>();
  }

  /**
   * Forwards the startup thunk to `func_CAiPersonalityGetTankUnitsEmphasis_LuaFuncDef`.
   */
  CScrLuaInitForm* j_func_CAiPersonalityGetTankUnitsEmphasis_LuaFuncDef()
  {
    return ForwardAiPersonalityLuaThunk<&func_CAiPersonalityGetTankUnitsEmphasis_LuaFuncDef>();
  }

  /**
   * Forwards the startup thunk to `func_CAiPersonalityGetBotUnitsEmphasis_LuaFuncDef`.
   */
  CScrLuaInitForm* register_CAiPersonalityGetBotUnitsEmphasis_LuaFuncDef()
  {
    return ForwardAiPersonalityLuaThunk<&func_CAiPersonalityGetBotUnitsEmphasis_LuaFuncDef>();
  }

  /**
   * Forwards the startup thunk to `func_CAiPersonalityGetSeaUnitsEmphasis_LuaFuncDef`.
   */
  CScrLuaInitForm* j_func_CAiPersonalityGetSeaUnitsEmphasis_LuaFuncDef()
  {
    return ForwardAiPersonalityLuaThunk<&func_CAiPersonalityGetSeaUnitsEmphasis_LuaFuncDef>();
  }

  /**
   * Forwards the startup thunk to `func_CAiPersonalityGetSpecialtyForcesEmphasis_LuaFuncDef`.
   */
  CScrLuaInitForm* j_func_CAiPersonalityGetSpecialtyForcesEmphasis_LuaFuncDef()
  {
    return ForwardAiPersonalityLuaThunk<&func_CAiPersonalityGetSpecialtyForcesEmphasis_LuaFuncDef>();
  }

  /**
   * Forwards the startup thunk to `func_CAiPersonalityGetSupportUnitsEmphasis_LuaFuncDef`.
   */
  CScrLuaInitForm* register_CAiPersonalityGetSupportUnitsEmphasis_LuaFuncDef()
  {
    return ForwardAiPersonalityLuaThunk<&func_CAiPersonalityGetSupportUnitsEmphasis_LuaFuncDef>();
  }

  /**
   * Forwards the startup thunk to `func_CAiPersonalityGetDirectDamageEmphasis_LuaFuncDef`.
   */
  CScrLuaInitForm* j_func_CAiPersonalityGetDirectDamageEmphasis_LuaFuncDef()
  {
    return ForwardAiPersonalityLuaThunk<&func_CAiPersonalityGetDirectDamageEmphasis_LuaFuncDef>();
  }

  /**
   * Forwards the startup thunk to `func_CAiPersonalityGetInDirectDamageEmphasis_LuaFuncDef`.
   */
  CScrLuaInitForm* register_CAiPersonalityGetInDirectDamageEmphasis_LuaFuncDef()
  {
    return ForwardAiPersonalityLuaThunk<&func_CAiPersonalityGetInDirectDamageEmphasis_LuaFuncDef>();
  }

  /**
   * Forwards the startup thunk to `func_CAiPersonalityGetFavouriteUnits_LuaFuncDef`.
   */
  CScrLuaInitForm* register_CAiPersonalityGetFavouriteUnits_LuaFuncDef()
  {
    return ForwardAiPersonalityLuaThunk<&func_CAiPersonalityGetFavouriteUnits_LuaFuncDef>();
  }

  /**
   * Forwards the startup thunk to `func_CAiPersonalityGetSurvivalEmphasis_LuaFuncDef`.
   */
  CScrLuaInitForm* j_func_CAiPersonalityGetSurvivalEmphasis_LuaFuncDef()
  {
    return ForwardAiPersonalityLuaThunk<&func_CAiPersonalityGetSurvivalEmphasis_LuaFuncDef>();
  }

  /**
   * Forwards the startup thunk to `func_CAiPersonalityGetTeamSupport_LuaFuncDef`.
   */
  CScrLuaInitForm* j_func_CAiPersonalityGetTeamSupport_LuaFuncDef()
  {
    return ForwardAiPersonalityLuaThunk<&func_CAiPersonalityGetTeamSupport_LuaFuncDef>();
  }

  /**
   * Forwards the startup thunk to `func_CAiPersonalityGetFormationUse_LuaFuncDef`.
   */
  CScrLuaInitForm* register_CAiPersonalityGetFormationUse_LuaFuncDef()
  {
    return ForwardAiPersonalityLuaThunk<&func_CAiPersonalityGetFormationUse_LuaFuncDef>();
  }

  /**
   * Forwards the startup thunk to `func_CAiPersonalityGetTargetSpread_LuaFuncDef`.
   */
  CScrLuaInitForm* j_func_CAiPersonalityGetTargetSpread_LuaFuncDef()
  {
    return ForwardAiPersonalityLuaThunk<&func_CAiPersonalityGetTargetSpread_LuaFuncDef>();
  }

  /**
   * Forwards the startup thunk to `func_CAiPersonalityGetQuittingTendency_LuaFuncDef`.
   */
  CScrLuaInitForm* register_CAiPersonalityGetQuittingTendency_LuaFuncDef()
  {
    return ForwardAiPersonalityLuaThunk<&func_CAiPersonalityGetQuittingTendency_LuaFuncDef>();
  }

  /**
   * Forwards the startup thunk to `func_CAiPersonalityGetChatFrequency_LuaFuncDef`.
   */
  CScrLuaInitForm* register_CAiPersonalityGetChatFrequency_LuaFuncDef()
  {
    return ForwardAiPersonalityLuaThunk<&func_CAiPersonalityGetChatFrequency_LuaFuncDef>();
  }
} // namespace moho
