// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

// Private to moho/unit/core: helpers the pieces of the former UnitLuaFunctions.cpp share.

#include "moho/unit/core/UnitPrivate.h"
#include "moho/lua/CScrLuaObjectFactory.h"
#include "moho/lua/CScrLuaInitForm.h"

namespace
{
  constexpr const char* kUnitGetCommandQueueInvalidUnitError = "UnitScript:GetCommandQueue was given an invalid unit";
  constexpr const char* kUnitGetCommandQueueInvalidQueueError = "UnitScript:GetCommandQueue: UnitCommandQueue is bad";
  constexpr const char* kUnitLuaClassName = "Unit";
  constexpr const char* kGlobalLuaClassName = "<global>";

  // `IsSpeedThroughBusyCommandType` (func_UnitStateIsBusy) lives in
  // moho/command/SSTICommandVariableData.cpp next to the command type it
  // classifies; the formation code calls it too.

  [[maybe_unused]] [[nodiscard]] scfa::RRef MakeUnitStateRef(
    EUnitState* const unitState
  )
  {
    scfa::RRef enumRef{};
    if (unitState == nullptr) {
      return enumRef;
    }

    static scfa::RType* sUnitStateType = nullptr;
    if (sUnitStateType == nullptr) {
      sUnitStateType = scfa::LookupRType(typeid(EUnitState));
    }

    enumRef.mObj = unitState;
    enumRef.mType = sUnitStateType;
    return enumRef;
  }

  [[nodiscard]] scfa::RRef MakeRuleUnitToggleCapsRef(
    ERuleBPUnitToggleCaps* const toggleCap
  )
  {
    scfa::RRef enumRef{};
    if (toggleCap == nullptr) {
      return enumRef;
    }

    static scfa::RType* sToggleCapType = nullptr;
    if (sToggleCapType == nullptr) {
      sToggleCapType = scfa::LookupRType(typeid(ERuleBPUnitToggleCaps));
    }

    enumRef.mObj = toggleCap;
    enumRef.mType = sToggleCapType;
    return enumRef;
  }

  [[maybe_unused]] [[nodiscard]] scfa::RRef MakeRuleUnitCommandCapsRef(
    ERuleBPUnitCommandCaps* const commandCap
  )
  {
    scfa::RRef enumRef{};
    if (commandCap == nullptr) {
      return enumRef;
    }

    static scfa::RType* sCommandCapType = nullptr;
    if (sCommandCapType == nullptr) {
      sCommandCapType = scfa::LookupRType(typeid(ERuleBPUnitCommandCaps));
    }

    enumRef.mObj = commandCap;
    enumRef.mType = sCommandCapType;
    return enumRef;
  }

  [[maybe_unused]] [[nodiscard]] int ScriptBitIndexFromToggleCapValue(
    int toggleCapValue
  ) noexcept
  {
    int bitIndex = 0;
    if (toggleCapValue == 1) {
      return bitIndex;
    }

    do {
      toggleCapValue >>= 1;
      ++bitIndex;
    } while (toggleCapValue != 1);
    return bitIndex;
  }

  /**
   * Converts one Lua object to `Unit*` without throwing Lua conversion errors.
   */
  [[nodiscard]] Unit* GetUnitOptional(
    const LuaPlus::LuaObject& unitObject
  )
  {
    CScriptObject* const scriptObject = SCR_GetScriptObjectFromLuaObject(unitObject);
    if (scriptObject == nullptr) {
      return nullptr;
    }

    const scfa::RRef sourceRef = scriptObject->GetDerivedObjectRef();
    const scfa::RRef unitRef = scfa::REF_UpcastPtr(sourceRef, scfa::RTypeOf<Unit>());
    return static_cast<Unit*>(unitRef.mObj);
  }
} // namespace
