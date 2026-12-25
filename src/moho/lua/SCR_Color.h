// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include <cstdint>

#include "legacy/containers/String.h"

struct lua_State;

namespace LuaPlus
{
  class LuaObject;
  class LuaState;
} // namespace LuaPlus

namespace moho
{
  class CScrLuaInitForm;

  /**
   * Resolves one color token as a named color (case-insensitive) or a 6/8-digit hex payload (6 digits get alpha 0xFF).
   * Returns false, leaving `outColor` unspecified, for anything else.
   */
  [[nodiscard]] bool SCR_ParseColor(const char* colorText, std::uint32_t* outColor);

  /**
   * Decodes one Lua string color token into packed ARGB, reporting Lua errors
   * on type mismatch or unknown names.
   */
  [[nodiscard]] std::uint32_t SCR_DecodeColor(LuaPlus::LuaState* state, const LuaPlus::LuaObject& colorObject);

  /**
   * Decodes one color string into packed ARGB and throws `XDataError` on
   * unknown color names/hex payloads.
   */
  [[nodiscard]] std::uint32_t SCR_DecodeColor(const fa::string& colorText);

  /**
   * Encodes one packed ARGB value as lowercase 8-digit hex Lua string object.
   */
  [[nodiscard]] LuaPlus::LuaObject SCR_EncodeColor(LuaPlus::LuaState* state, std::uint32_t colorValue);

  /**
   * Unwraps raw Lua callback state and forwards to `cfunc_EnumColorNamesL`.
   */
  int cfunc_EnumColorNames(lua_State* luaContext);

  /**
   * Returns a Lua table listing every registered named color.
   */
  int cfunc_EnumColorNamesL(LuaPlus::LuaState* state);

  /**
   * Publishes the global Lua binder definition for `EnumColorNames`.
   */
  CScrLuaInitForm* func_EnumColorNames_LuaFuncDef();

  /**
   * Startup thunk forwarding to `func_EnumColorNames_LuaFuncDef`.
   */
  CScrLuaInitForm* register_EnumColorNames_LuaFuncDef();
} // namespace moho
