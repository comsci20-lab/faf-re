// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

// Private to moho/ai: helpers the pieces of the former CAiBrainLuaFunctions.cpp share.

#include "moho/ai/CAiBrainPrivate.h"
#include "moho/lua/CScrLuaObjectFactory.h"
#include "moho/lua/CScrLuaInitForm.h"

namespace
{
  constexpr const char* kAiBrainLuaClassName = "CAiBrain";
  constexpr const char* kLuaExpectedArgRangeWarning = "%s\n  accepts %d to %d arguments, but received %d";

  // Two deleted overlays (one for a squad's unit slots, one for a platoon's Lua
  // object, squad list and unique name) used to stand here, together with a
  // `CountSquadUnits`/`CountPlatoonUnits` pair that walked them. Every field
  // they reached is one `CSquad`/`CPlatoon` already has: `CSquad::mUnits.mVec`,
  // `CScriptObject::mLuaObj`, `CPlatoon::mSquadList` and `CPlatoon::mUniqueName`
  // (the overlay had the last one wrong, which is why it is gone).
  //
  // The two counting helpers are `CPlatoon::CountUnits()`, the same loop with
  // the same per-squad `end_ - start_`.

  [[nodiscard]] scfa::RRef MakeEconResourceRef(
    moho::EEconResource* const resource
  )
  {
    scfa::RRef enumRef{};
    if (resource == nullptr) {
      return enumRef;
    }

    static scfa::RType* sEconResourceType = nullptr;
    if (sEconResourceType == nullptr) {
      sEconResourceType = scfa::LookupRType(typeid(moho::EEconResource));
    }

    enumRef.mObj = resource;
    enumRef.mType = sEconResourceType;
    return enumRef;
  }

  [[nodiscard]] float& SelectResourceLane(
    moho::SEconPair& value,
    const moho::EEconResource resource
  ) noexcept
  {
    return resource == moho::ECON_MASS ? value.MASS : value.ENERGY;
  }

  [[maybe_unused]] [[nodiscard]] const float& SelectResourceLane(
    const moho::SEconPair& value,
    const moho::EEconResource resource
  ) noexcept
  {
    return resource == moho::ECON_MASS ? value.MASS : value.ENERGY;
  }

  [[maybe_unused]] [[nodiscard]] std::uint64_t SelectResourceLane(
    const moho::SEconStoragePair& value,
    const moho::EEconResource resource
  ) noexcept
  {
    return resource == moho::ECON_MASS ? value.MASS : value.ENERGY;
  }

  [[nodiscard]] moho::CArmyStats* ResolveArmyStats(
    moho::CAiBrain* const brain
  )
  {
    if (brain == nullptr || brain->mArmy == nullptr) {
      return nullptr;
    }

    return brain->mArmy->GetArmyStats();
  }
} // namespace
