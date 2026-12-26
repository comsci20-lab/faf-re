// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
// Added in our engine implementation: the control methods of UiTransition.h - Control:Transition(spec),
// Control:SetShowTransition(spec|nil), Control:SetHideTransition(spec|nil), Control:IsTransitioning().

#include <string>

#include "lua/LuaObject.h"
#include "moho/lua/CScrLuaBinder.h"
#include "moho/lua/CScrLuaInitForm.h"
#include "moho/script/CScriptEvent.h"
#include "moho/lua/CScrLuaObjectFactory.h"
#include "moho/ui/UiPrivate.h"
#include "moho/ui/UiTransition.h"

namespace
{
  using moho::CMauiControl;

  CMauiControl* ControlArg(
    LuaPlus::LuaState* const state
  )
  {
    LuaPlus::LuaObject object(LuaPlus::LuaStackObject(state, 1));
    return moho::SCR_FromLua_CMauiControl(object, state);
  }

  moho::UiTransitionState& StateOf(
    CMauiControl* const control
  )
  {
    if (control->mTransitions == nullptr) {
      control->mTransitions = new moho::UiTransitionState();
    }
    return *control->mTransitions;
  }

  int TransitionBody(
    lua_State* const luaContext
  )
  {
    LuaPlus::LuaState* const state = moho::SCR_ResolveBindingState(luaContext);
    lua_State* const L = state->m_state;
    if (lua_gettop(L) != 2) {
      luaL_error(L, "Control:Transition(spec) takes one table");
    }
    CMauiControl* const control = ControlArg(state);
    if (control == nullptr) {
      return 0;
    }
    moho::UiTransitionSpec spec;
    std::string why;
    if (!moho::UiTransitionSpecFromLua(L, 2, spec, why)) {
      luaL_error(L, "Control:Transition: %s", why.c_str());
    }
    moho::UI_StartTransition(control, spec, false);
    return 0;
  }

  template <bool Hide>
  int SetOnHiddenBody(
    lua_State* const luaContext
  )
  {
    LuaPlus::LuaState* const state = moho::SCR_ResolveBindingState(luaContext);
    lua_State* const L = state->m_state;
    if (lua_gettop(L) != 2) {
      luaL_error(L, Hide ? "Control:SetHideTransition(spec|nil)" : "Control:SetShowTransition(spec|nil)");
    }
    CMauiControl* const control = ControlArg(state);
    if (control == nullptr) {
      return 0;
    }
    moho::UiTransitionState& s = StateOf(control);
    bool& has = Hide ? s.mHasHide : s.mHasShow;
    moho::UiTransitionSpec& spec = Hide ? s.mHide : s.mShow;
    if (lua_isnil(L, 2)) {
      has = false;
      return 0;
    }
    std::string why;
    if (!moho::UiTransitionSpecFromLua(L, 2, spec, why)) {
      luaL_error(L, "%s: %s", Hide ? "Control:SetHideTransition" : "Control:SetShowTransition", why.c_str());
    }
    has = true;
    return 0;
  }

  int IsTransitioningBody(
    lua_State* const luaContext
  )
  {
    LuaPlus::LuaState* const state = moho::SCR_ResolveBindingState(luaContext);
    CMauiControl* const control = ControlArg(state);
    lua_pushboolean(
      state->m_state, control != nullptr && control->mTransitions != nullptr && control->mTransitions->mActive ? 1 : 0
    );
    return 1;
  }
} // namespace

moho::CScrLuaInitForm* moho::func_CMauiControlTransitions_LuaFuncDef()
{
  using Factory = moho::CScrLuaMetatableFactory<moho::CMauiControl>;
  static CScrLuaBinder transition(
    moho::SCR_UserLuaInitSet(),
    "Transition",
    &TransitionBody,
    &Factory::Instance(),
    "CMauiControl",
    "Control:Transition(spec) - fades, slides or scales the control and its children as drawn, in the engine: "
    "{ alpha, x, y, scale, scalex, scaley (one side alone; each a target, or { from, to }), seconds = 0.2, delay = 0, "
    "ease = "
    "'out' ('linear', 'in', "
    "'inout', 'back'), notify = false (calls OnTransitionDone(self, leaving) at the end) }. Layout and hit test stay."
  );
  static CScrLuaBinder show(
    moho::SCR_UserLuaInitSet(),
    "SetShowTransition",
    &SetOnHiddenBody<false>,
    &Factory::Instance(),
    "CMauiControl",
    "Control:SetShowTransition(spec|nil) - the transition Show() plays (see Transition)"
  );
  static CScrLuaBinder hide(
    moho::SCR_UserLuaInitSet(),
    "SetHideTransition",
    &SetOnHiddenBody<true>,
    &Factory::Instance(),
    "CMauiControl",
    "Control:SetHideTransition(spec|nil) - the transition Hide() plays before the control leaves the screen; "
    "IsHidden() is true at once"
  );
  static CScrLuaBinder transitioning(
    moho::SCR_UserLuaInitSet(),
    "IsTransitioning",
    &IsTransitioningBody,
    &Factory::Instance(),
    "CMauiControl",
    "bool Control:IsTransitioning() - whether a transition of this control runs"
  );
  return &transition;
}
