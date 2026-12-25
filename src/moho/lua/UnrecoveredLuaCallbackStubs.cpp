// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
// UnrecoveredLuaCallbackStubs.cpp
//
// Each stub satisfies the link with a no-op behavior:
//   * cfunc_*(lua_State*)       -> returns 0 (no values pushed)
//   * cfunc_*L(LuaPlus::LuaState*) -> returns 0 (no values pushed)
//   * func_*_LuaFuncDef()       -> returns nullptr (lib not registered)
//
// Game scripts that invoke these will see no return values or missing bindings.

struct lua_State;

namespace LuaPlus
{
  class LuaState;
}

namespace moho
{
  class CScrLuaInitForm;
}

namespace moho
{
  // ===== Unrecovered cfunc(lua_State*) callbacks =====
  // cfunc_CAiBrainCreateResourceBuildingNearest in CAiBrain.cpp.
  // cfunc_CAiBrainFindPlaceToBuild in CAiBrain.cpp. func_FlushEvents in
  // UiRuntimeTypes.cpp.
}

namespace moho
{
  // ===== Unrecovered cfunc_*L(LuaPlus::LuaState*) inner callbacks =====
  // cfunc_IssueDockCommandL in CCommandLuaFunctionRegistrations.cpp.
  // cfunc_OpenURLL in CCommandLuaFunctionRegistrations.cpp.
}

namespace moho
{
  // ===== Unrecovered func_*_LuaFuncDef binder factories =====
  // func_CAiBrainCanBuildStructureAt_LuaFuncDef in CAiBrain.cpp.
  // func_CAiBrainGetThreatsAroundPosition_LuaFuncDef in CAiBrain.cpp.
  // func_CAiBrainPickBestAttackVector_LuaFuncDef in CAiBrain.cpp.
  // func_CreateUnit2_LuaFuncDef in Unit.cpp. func_CreateUnitHPR_LuaFuncDef in
  // Unit.cpp. func_CreateUnit_LuaFuncDef in Unit.cpp.
}
