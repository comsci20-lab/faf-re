// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#include "Localization.h"

#include <cstring>
#include <exception>
#include <stdexcept>

#include "scfa/core/utils/Logging.h"
#include "lua/LuaObject.h"
using namespace moho;

namespace
{
  [[nodiscard]] bool IsLuaCallableFunction(
    const LuaPlus::LuaObject& object
  ) noexcept
  {
    // from LuaObject::IsFunction: (tt | 1) == LUA_TFUNCTION.
    return object.m_state != nullptr && ((object.m_object.tt | 1) == LUA_TFUNCTION);
  }
} // namespace

/**
 * LuaPlus::LuaState *, scfa::StrArg Calls Lua global `LOC` with `key` and returns copied string result. On exception,
 * logs warning and returns the original `key`.
 */
fa::string moho::Loc(
  LuaPlus::LuaState* const state,
  const scfa::StrArg key
)
{
  const char* const input = key ? key : "";

  try {
    LuaPlus::LuaObject locObject = state->GetGlobal("LOC");
    if (!IsLuaCallableFunction(locObject)) {
      throw std::runtime_error("attempt to call a non-function value");
    }

    if (locObject.GetActiveCState() == nullptr) {
      throw std::runtime_error("LOC has no active lua_State");
    }

    LuaPlus::LuaFunction<const char*> locFunction(locObject);
    const char* const localized = locFunction(input);
    const char* const out = localized ? localized : "";
    const fa::string result(out, std::strlen(out));
    return result;
  } catch (const std::exception& ex) {
    scfa::Warnf("Fault localizing \"%s\": %s", input, ex.what() ? ex.what() : "<unknown>");
  } catch (...) {
    scfa::Warnf("Fault localizing \"%s\": %s", input, "<unknown>");
  }

  return fa::string(input);
}
