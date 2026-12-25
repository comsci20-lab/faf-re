// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#include "moho/ui/UiPrivate.h"

namespace
{
  constexpr const char* kInternalCreateGroupHelpText =
    "InternalCreateGroup(luaobj,parent) -- For internal use by CreateGroup()";
}

scfa::RType* moho::CMauiGroup::sType = nullptr;

/**
 * Unwraps raw Lua callback context and forwards to `cfunc_InternalCreateGroupL`.
 */
int moho::cfunc_InternalCreateGroup(
  lua_State* const luaContext
)
{
  return cfunc_InternalCreateGroupL(ResolveBindingState(luaContext));
}

/**
 * Publishes the global `InternalCreateGroup(...)` Lua binder.
 */
moho::CScrLuaInitForm* moho::func_InternalCreateGroup_LuaFuncDef()
{
  static CScrLuaBinder binder(
    moho::SCR_UserLuaInitSet(),
    "InternalCreateGroup",
    &moho::cfunc_InternalCreateGroup,
    nullptr,
    "<global>",
    kInternalCreateGroupHelpText
  );
  return &binder;
}

/**
 * Reads `(luaobj,parent)`, constructs one group control, dispatches `OnInit`,
 * and pushes the created control object.
 */
int moho::cfunc_InternalCreateGroupL(
  LuaPlus::LuaState* const state
)
{
  moho::SCR_ExpectExactArgs(state, 2, kInternalCreateGroupHelpText);

  LuaPlus::LuaObject parentObject(LuaPlus::LuaStackObject(state, 2));
  CMauiControl* const parentControl = SCR_FromLua_CMauiControl(parentObject, state);

  LuaPlus::LuaObject luaObject(LuaPlus::LuaStackObject(state, 1));
  auto* const group = AllocateZeroedUiObject<CMauiGroup>(0x11Cu);
  new (group) CMauiGroup(&luaObject, parentControl);
  group->DoInit();
  group->mLuaObj.PushStack(state);
  return 1;
}

/**
 * Constructs one group control from Lua object + parent lanes.
 */
moho::CMauiGroup::CMauiGroup(
  LuaPlus::LuaObject* const luaObject,
  CMauiControl* const parent
)
  : CMauiControl(luaObject, parent, "group")
{}

/**
 * No-op draw lane used by the group control vtable.
 */
void moho::CMauiGroup::DoRender(
  CD3DPrimBatcher* const /*primBatcher*/,
  const std::int32_t /*drawMask*/
)
{}

/**
 * Returns the cached reflection descriptor for `CMauiGroup`, resolved via
 * RTTI on first use.
 */
scfa::RType* moho::CMauiGroup::GetClass() const
{
  if (!sType) {
    sType = scfa::LookupRType(typeid(CMauiGroup));
  }
  return sType;
}

/**
 * Packs `{this, GetClass()}` as a reflection reference handle.
 */
scfa::RRef moho::CMauiGroup::GetDerivedObjectRef()
{
  return scfa::MakeSelfRef(this);
}
