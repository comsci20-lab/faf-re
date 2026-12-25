// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
// Added in our engine implementation (issue #480): what a control's Lua handler does with a click, read from its code
// (TouchMouse.h). A file of its own, as the Lua tests build it without the rest of the touch controls.
#include "moho/ui/TouchMouse.h"

#include <algorithm>
#include <cstring>

#include "lua/LuaRuntimeTypes.h"

bool moho::touch::mouse::ReadsRightButton(
  lua_State* const lua,
  const int index
)
{
  if (lua_type(lua, index) != LUA_TFUNCTION) {
    return false;
  }
  // The names of the fields a function reads are among its constants. string.dump would give them to a script, but
  // refuses a function with upvalues, which a handler nearly always has.
  const Proto& code = *static_cast<const Closure*>(lua_topointer(lua, index))->l.p;
  return std::any_of(code.k, code.k + code.sizek, [](const LuaPlus::TObject& constant) {
    return constant.tt == LUA_TSTRING && std::strcmp(static_cast<const TString*>(constant.value.p)->str, "Right") == 0;
  });
}
