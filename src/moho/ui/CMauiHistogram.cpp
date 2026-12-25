// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#include "moho/ui/UiPrivate.h"

namespace
{
  constexpr const char* kCMauiHistogramSetXIncrementHelpText = "CMauiHistogram:SetXIncrement(increment)";
  constexpr const char* kCMauiHistogramSetYIncrementHelpText = "CMauiHistogram:SetYIncrement(increment)";
  constexpr const char* kCMauiHistogramSetDataHelpText = "SetData(dataTable)";
  constexpr const char* kInternalCreateHistogramHelpText =
    "InternalCreateHistogram(luaobj,parent) -- For internal use by CreateHistogram()";
} // namespace

scfa::RType* moho::CMauiHistogram::sType = nullptr;

/**
 * Unwraps raw Lua callback context and forwards to
 * `cfunc_CMauiHistogramSetXIncrementL`.
 */
int moho::cfunc_CMauiHistogramSetXIncrement(
  lua_State* const luaContext
)
{
  return cfunc_CMauiHistogramSetXIncrementL(ResolveBindingState(luaContext));
}

/**
 * Publishes the `CMauiHistogram:SetXIncrement(...)` Lua binder.
 */
moho::CScrLuaInitForm* moho::func_CMauiHistogramSetXIncrement_LuaFuncDef()
{
  static CScrLuaBinder binder(
    moho::SCR_UserLuaInitSet(),
    "SetXIncrement",
    &moho::cfunc_CMauiHistogramSetXIncrement,
    &moho::CScrLuaMetatableFactory<moho::CMauiHistogram>::Instance(),
    "CMauiHistogram",
    kCMauiHistogramSetXIncrementHelpText
  );
  return &binder;
}

/**
 * Reads one `CMauiHistogram` plus integer X-increment lane and updates the
 * histogram runtime view.
 */
int moho::cfunc_CMauiHistogramSetXIncrementL(
  LuaPlus::LuaState* const state
)
{
  moho::SCR_ExpectExactArgs(state, 2, kCMauiHistogramSetXIncrementHelpText);

  LuaPlus::LuaObject histogramObject(LuaPlus::LuaStackObject(state, 1));
  CMauiHistogram* const histogram = SCR_FromLua_CMauiHistogram(histogramObject, state);

  LuaPlus::LuaStackObject incrementArg(state, 2);
  if (lua_type(state->m_state, 2) != LUA_TNUMBER) {
    LuaPlus::LuaStackObject::TypeError(&incrementArg, "integer");
  }

  histogram->mXIncrement = static_cast<std::int32_t>(lua_tonumber(state->m_state, 2));
  lua_settop(state->m_state, 1);
  return 1;
}

/**
 * Unwraps raw Lua callback context and forwards to
 * `cfunc_CMauiHistogramSetYIncrementL`.
 */
int moho::cfunc_CMauiHistogramSetYIncrement(
  lua_State* const luaContext
)
{
  return cfunc_CMauiHistogramSetYIncrementL(ResolveBindingState(luaContext));
}

/**
 * Publishes the `CMauiHistogram:SetYIncrement(...)` Lua binder.
 */
moho::CScrLuaInitForm* moho::func_CMauiHistogramSetYIncrement_LuaFuncDef()
{
  static CScrLuaBinder binder(
    moho::SCR_UserLuaInitSet(),
    "SetYIncrement",
    &moho::cfunc_CMauiHistogramSetYIncrement,
    &moho::CScrLuaMetatableFactory<moho::CMauiHistogram>::Instance(),
    "CMauiHistogram",
    kCMauiHistogramSetYIncrementHelpText
  );
  return &binder;
}

/**
 * Reads one `CMauiHistogram` plus integer Y-increment lane and updates the
 * histogram runtime view.
 */
int moho::cfunc_CMauiHistogramSetYIncrementL(
  LuaPlus::LuaState* const state
)
{
  moho::SCR_ExpectExactArgs(state, 2, kCMauiHistogramSetYIncrementHelpText);

  LuaPlus::LuaObject histogramObject(LuaPlus::LuaStackObject(state, 1));
  CMauiHistogram* const histogram = SCR_FromLua_CMauiHistogram(histogramObject, state);

  LuaPlus::LuaStackObject incrementArg(state, 2);
  if (lua_type(state->m_state, 2) != LUA_TNUMBER) {
    LuaPlus::LuaStackObject::TypeError(&incrementArg, "integer");
  }

  histogram->mYIncrement = static_cast<std::int32_t>(lua_tonumber(state->m_state, 2));
  lua_settop(state->m_state, 1);
  return 1;
}

/**
 * Unwraps raw Lua callback context and forwards to
 * `cfunc_CMauiHistogramSetDataL`.
 */
int moho::cfunc_CMauiHistogramSetData(
  lua_State* const luaContext
)
{
  return cfunc_CMauiHistogramSetDataL(ResolveBindingState(luaContext));
}

/**
 * Publishes the `CMauiHistogram:SetData(...)` Lua binder.
 */
moho::CScrLuaInitForm* moho::func_CMauiHistogramSetData_LuaFuncDef()
{
  static CScrLuaBinder binder(
    moho::SCR_UserLuaInitSet(),
    "SetData",
    &moho::cfunc_CMauiHistogramSetData,
    &moho::CScrLuaMetatableFactory<moho::CMauiHistogram>::Instance(),
    "CMauiHistogram",
    kCMauiHistogramSetDataHelpText
  );
  return &binder;
}

/**
 * Reads one `CMauiHistogram` plus data table and validates per-entry
 * color/data lanes.
 */
int moho::cfunc_CMauiHistogramSetDataL(
  LuaPlus::LuaState* const state
)
{
  moho::SCR_ExpectExactArgs(state, 2, kCMauiHistogramSetDataHelpText);

  LuaPlus::LuaObject histogramObject(LuaPlus::LuaStackObject(state, 1));
  (void)SCR_FromLua_CMauiHistogram(histogramObject, state);

  if (lua_type(state->m_state, 2) == LUA_TTABLE) {
    LuaPlus::LuaObject dataRowsObject(LuaPlus::LuaStackObject(state, 2));
    const int dataRowCount = dataRowsObject.GetCount();
    for (int rowIndex = 1; rowIndex <= dataRowCount; ++rowIndex) {
      LuaPlus::LuaObject rowObject = dataRowsObject[rowIndex];
      LuaPlus::LuaObject colorObject = rowObject.GetByName("color");
      const std::uint32_t sampleColor = SCR_DecodeColor(state, colorObject);
      (void)sampleColor;

      LuaPlus::LuaObject valueTableObject = rowObject.GetByName("data");
      const int valueCount = valueTableObject.GetCount();
      std::vector<float> sampleValues{};
      if (valueCount > 0) {
        sampleValues.reserve(static_cast<std::size_t>(valueCount));
      }
      for (int valueIndex = 1; valueIndex <= valueCount; ++valueIndex) {
        LuaPlus::LuaObject valueObject = valueTableObject[valueIndex];
        sampleValues.push_back(static_cast<float>(valueObject.GetNumber()));
      }
    }
  } else {
    scfa::Warnf("Histogram:SetData needs a table of data!");
  }

  lua_settop(state->m_state, 1);
  return 1;
}

/**
 * Unwraps raw Lua callback context and forwards to
 * `cfunc_InternalCreateHistogramL`.
 */
int moho::cfunc_InternalCreateHistogram(
  lua_State* const luaContext
)
{
  return cfunc_InternalCreateHistogramL(ResolveBindingState(luaContext));
}

/**
 * Publishes the global `InternalCreateHistogram(...)` Lua binder.
 */
moho::CScrLuaInitForm* moho::func_InternalCreateHistogram_LuaFuncDef()
{
  static CScrLuaBinder binder(
    moho::SCR_UserLuaInitSet(),
    "InternalCreateHistogram",
    &moho::cfunc_InternalCreateHistogram,
    nullptr,
    "<global>",
    kInternalCreateHistogramHelpText
  );
  return &binder;
}

/**
 * Reads `(luaobj,parent)`, constructs one `CMauiHistogram`, dispatches
 * `OnInit`, and pushes the created control object.
 */
int moho::cfunc_InternalCreateHistogramL(
  LuaPlus::LuaState* const state
)
{
  moho::SCR_ExpectExactArgs(state, 2, kInternalCreateHistogramHelpText);

  LuaPlus::LuaObject parentObject(LuaPlus::LuaStackObject(state, 2));
  CMauiControl* const parentControl = SCR_FromLua_CMauiControl(parentObject, state);

  LuaPlus::LuaObject luaObject(LuaPlus::LuaStackObject(state, 1));
  auto* const histogram = AllocateZeroedUiObject<CMauiHistogram>(0x134u);
  new (histogram) CMauiHistogram(&luaObject, parentControl);
  histogram->DoInit();
  histogram->mLuaObj.PushStack(state);
  return 1;
}

/**
 * Constructs one histogram control from Lua object + parent lanes and
 * initializes histogram runtime counters/state lanes.
 */
moho::CMauiHistogram::CMauiHistogram(
  LuaPlus::LuaObject* const luaObject,
  CMauiControl* const parent
)
  : CMauiControl(luaObject, parent, "group")
{}

/**
 * Logs base control debug state plus one histogram class banner line.
 */
void moho::CMauiHistogram::Dump()
{
  CMauiControl::Dump();
  scfa::Logf("CMauiHistogram");
}

/**
 * No-op draw lane used by the histogram vtable.
 */
void moho::CMauiHistogram::DoRender(
  CD3DPrimBatcher* const /*primBatcher*/,
  const std::int32_t /*drawMask*/
)
{}

/**
 * Returns the cached reflection descriptor for `CMauiHistogram`, resolved via
 * RTTI on first use.
 */
scfa::RType* moho::CMauiHistogram::GetClass() const
{
  if (!sType) {
    sType = scfa::LookupRType(typeid(CMauiHistogram));
  }
  return sType;
}

/**
 * Packs `{this, GetClass()}` as a reflection reference handle.
 */
scfa::RRef moho::CMauiHistogram::GetDerivedObjectRef()
{
  return scfa::MakeSelfRef(this);
}
