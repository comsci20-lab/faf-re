// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. Source-available; see LICENSE.
#include "moho/ui/UiPrivate.h"

namespace
{
  constexpr const char* kInternalCreateBorderHelpText =
    "InternalCreateBorder(luaobj,parent) -- for internal use by CreateBorder()";
  constexpr const char* kCMauiBorderSetNewTexturesHelpText =
    "SetNewTextures(vertical, horizontal, upperLeft, upperRight, lowerLeft, lowerRight)";
  constexpr const char* kCMauiBorderSetSolidColorHelpText = "SetSolidColor(color)";
} // namespace

scfa::RType* moho::CMauiBorder::sType = nullptr;

/**
 * Unwraps raw Lua callback context and forwards to
 * `cfunc_CMauiBorderSetNewTexturesL`.
 */
int moho::cfunc_CMauiBorderSetNewTextures(
  lua_State* const luaContext
)
{
  return cfunc_CMauiBorderSetNewTexturesL(ResolveBindingState(luaContext));
}

/**
 * Publishes the `CMauiBorder:SetNewTextures(...)` Lua binder.
 */
moho::CScrLuaInitForm* moho::func_CMauiBorderSetNewTextures_LuaFuncDef()
{
  static CScrLuaBinder binder(
    moho::SCR_UserLuaInitSet(),
    "SetNewTextures",
    &moho::cfunc_CMauiBorderSetNewTextures,
    &moho::CScrLuaMetatableFactory<moho::CMauiBorder>::Instance(),
    "CMauiBorder",
    kCMauiBorderSetNewTexturesHelpText
  );
  return &binder;
}

/**
 * Reads one `CMauiBorder` plus six optional texture-path lanes and forwards
 * resolved texture handles to `CMauiBorder::SetTextures`.
 */
int moho::cfunc_CMauiBorderSetNewTexturesL(
  LuaPlus::LuaState* const state
)
{
  moho::SCR_ExpectExactArgs(state, 7, kCMauiBorderSetNewTexturesHelpText);

  LuaPlus::LuaObject borderObject(LuaPlus::LuaStackObject(state, 1));
  CMauiBorder* const border = SCR_FromLua_CMauiBorder(borderObject, state);

  const auto readOptionalTexturePath = [state](const int index) -> const char* {
    if (lua_type(state->m_state, index) == LUA_TNIL) {
      return nullptr;
    }

    LuaPlus::LuaStackObject textureArg(state, index);
    const char* texturePath = lua_tostring(state->m_state, index);
    if (texturePath == nullptr) {
      LuaPlus::LuaStackObject::TypeError(&textureArg, "string");
      texturePath = "";
    }
    return texturePath;
  };

  const char* const vertPath = readOptionalTexturePath(2);
  const char* const horzPath = readOptionalTexturePath(3);
  const char* const ulPath = readOptionalTexturePath(4);
  const char* const urPath = readOptionalTexturePath(5);
  const char* const llPath = readOptionalTexturePath(6);
  const char* const lrPath = readOptionalTexturePath(7);

  const std::shared_ptr<CD3DBatchTexture> vertTexture =
    vertPath != nullptr ? CD3DBatchTexture::FromFile(vertPath, 1u) : std::shared_ptr<CD3DBatchTexture>{};
  const std::shared_ptr<CD3DBatchTexture> horzTexture =
    horzPath != nullptr ? CD3DBatchTexture::FromFile(horzPath, 1u) : std::shared_ptr<CD3DBatchTexture>{};
  const std::shared_ptr<CD3DBatchTexture> ulTexture =
    ulPath != nullptr ? CD3DBatchTexture::FromFile(ulPath, 1u) : std::shared_ptr<CD3DBatchTexture>{};
  const std::shared_ptr<CD3DBatchTexture> urTexture =
    urPath != nullptr ? CD3DBatchTexture::FromFile(urPath, 1u) : std::shared_ptr<CD3DBatchTexture>{};
  const std::shared_ptr<CD3DBatchTexture> llTexture =
    llPath != nullptr ? CD3DBatchTexture::FromFile(llPath, 1u) : std::shared_ptr<CD3DBatchTexture>{};
  const std::shared_ptr<CD3DBatchTexture> lrTexture =
    lrPath != nullptr ? CD3DBatchTexture::FromFile(lrPath, 1u) : std::shared_ptr<CD3DBatchTexture>{};

  border->SetTextures(vertTexture, horzTexture, ulTexture, urTexture, llTexture, lrTexture);
  lua_settop(state->m_state, 1);
  return 1;
}

/**
 * Unwraps raw Lua callback context and forwards to
 * `cfunc_CMauiBorderSetSolidColorL`.
 */
int moho::cfunc_CMauiBorderSetSolidColor(
  lua_State* const luaContext
)
{
  return cfunc_CMauiBorderSetSolidColorL(ResolveBindingState(luaContext));
}

/**
 * Publishes the `CMauiBorder:SetSolidColor(...)` Lua binder.
 */
moho::CScrLuaInitForm* moho::func_CMauiBorderSetSolidColor_LuaFuncDef()
{
  static CScrLuaBinder binder(
    moho::SCR_UserLuaInitSet(),
    "SetSolidColor",
    &moho::cfunc_CMauiBorderSetSolidColor,
    &moho::CScrLuaMetatableFactory<moho::CMauiBorder>::Instance(),
    "CMauiBorder",
    kCMauiBorderSetSolidColorHelpText
  );
  return &binder;
}

/**
 * Reads one `CMauiBorder` plus one color lane and assigns one shared
 * solid-color texture to all six border texture slots.
 */
int moho::cfunc_CMauiBorderSetSolidColorL(
  LuaPlus::LuaState* const state
)
{
  moho::SCR_ExpectExactArgs(state, 2, kCMauiBorderSetSolidColorHelpText);

  LuaPlus::LuaObject borderObject(LuaPlus::LuaStackObject(state, 1));
  CMauiBorder* const border = SCR_FromLua_CMauiBorder(borderObject, state);

  LuaPlus::LuaObject colorObject(LuaPlus::LuaStackObject(state, 2));
  const std::uint32_t rgba = SCR_DecodeColor(state, colorObject);
  const std::shared_ptr<CD3DBatchTexture> solidTexture = CD3DBatchTexture::FromSolidColor(rgba);
  border->SetTextures(solidTexture, solidTexture, solidTexture, solidTexture, solidTexture, solidTexture);

  lua_settop(state->m_state, 1);
  return 1;
}

/**
 * Unwraps raw Lua callback context and forwards to
 * `cfunc_InternalCreateBorderL`.
 */
int moho::cfunc_InternalCreateBorder(
  lua_State* const luaContext
)
{
  return cfunc_InternalCreateBorderL(ResolveBindingState(luaContext));
}

/**
 * Publishes the global `InternalCreateBorder(...)` Lua binder.
 */
moho::CScrLuaInitForm* moho::func_InternalCreateBorder_LuaFuncDef()
{
  static CScrLuaBinder binder(
    moho::SCR_UserLuaInitSet(),
    "InternalCreateBorder",
    &moho::cfunc_InternalCreateBorder,
    nullptr,
    "<global>",
    kInternalCreateBorderHelpText
  );
  return &binder;
}

/**
 * Reads `(luaobj,parent)`, constructs one `CMauiBorder`, dispatches `OnInit`,
 * and pushes the created control object.
 */
int moho::cfunc_InternalCreateBorderL(
  LuaPlus::LuaState* const state
)
{
  moho::SCR_ExpectExactArgs(state, 2, kInternalCreateBorderHelpText);

  LuaPlus::LuaObject parentObject(LuaPlus::LuaStackObject(state, 2));
  CMauiControl* const parentControl = SCR_FromLua_CMauiControl(parentObject, state);

  LuaPlus::LuaObject luaObject(LuaPlus::LuaStackObject(state, 1));
  auto* const border = AllocateZeroedUiObject<CMauiBorder>(0x174u);
  new (border) CMauiBorder(&luaObject, parentControl);
  border->DoInit();
  border->mLuaObj.PushStack(state);
  return 1;
}

/**
 * Constructs one border control from Lua object + parent lanes and initializes
 * border texture/lazy-var runtime fields.
 */
moho::CMauiBorder::CMauiBorder(
  LuaPlus::LuaObject* const luaObject,
  CMauiControl* const parent
)
  : CMauiControl(luaObject, parent, "border")
  , mBorderWidthLV(LuaStateOf(luaObject))
  , mBorderHeightLV(LuaStateOf(luaObject))
{
  LuaPlus::LuaObject& controlLuaObject = mLuaObj;
  controlLuaObject.SetObject("BorderWidth", &mBorderWidthLV);
  controlLuaObject.SetObject("BorderHeight", &mBorderHeightLV);
}

/**
 * Returns cached reflection descriptor for `CMauiBorder`.
 */
scfa::RType* moho::CMauiBorder::StaticGetClass()
{
  if (!sType) {
    sType = scfa::LookupRType(typeid(CMauiBorder));
  }
  return sType;
}

/**
 * Returns cached reflection descriptor for this `CMauiBorder` instance.
 */
scfa::RType* moho::CMauiBorder::GetClass() const
{
  return StaticGetClass();
}

/**
 * Packs `{this, GetClass()}` as a reflection reference handle.
 */
scfa::RRef moho::CMauiBorder::GetDerivedObjectRef()
{
  return scfa::MakeSelfRef(this);
}

/**
 * Replaces any non-null border texture lanes and updates border width/height
 * lazy-vars from the vertical and horizontal texture dimensions.
 */
void moho::CMauiBorder::SetTextures(
  const std::shared_ptr<CD3DBatchTexture>& vert,
  const std::shared_ptr<CD3DBatchTexture>& horz,
  const std::shared_ptr<CD3DBatchTexture>& ul,
  const std::shared_ptr<CD3DBatchTexture>& ur,
  const std::shared_ptr<CD3DBatchTexture>& ll,
  const std::shared_ptr<CD3DBatchTexture>& lr
)
{
  if (vert) {
    mTex1 = vert;
    CScriptLazyVar_float::SetValue(&mBorderWidthLV, static_cast<float>(vert->mWidth));
  }

  if (horz) {
    mTexHorz = horz;
    CScriptLazyVar_float::SetValue(&mBorderHeightLV, static_cast<float>(horz->mHeight));
  }

  if (ul) {
    mTexUL = ul;
  }

  if (ur) {
    mTexUR = ur;
  }

  if (ll) {
    mTexLL = ll;
  }

  if (lr) {
    mTexLR = lr;
  }
}

/**
 * Logs this border label and current border width/height lazy-var values.
 */
void moho::CMauiBorder::Dump()
{
  CMauiControl::Dump();
  scfa::Logf("CMauiBorder");

  const double borderHeight = static_cast<double>(CScriptLazyVar_float::GetValue(&mBorderHeightLV));
  const double borderWidth = static_cast<double>(CScriptLazyVar_float::GetValue(&mBorderWidthLV));
  scfa::Logf("Border W = %.3f Border H = %.3f", borderWidth, borderHeight);
}

/**
 * Draws border corner quads, then optional horizontal and vertical body strips
 * using border lazy-var geometry and retained border textures.
 */
void moho::CMauiBorder::DoRender(
  CD3DPrimBatcher* const primBatcher,
  const std::int32_t drawMask
)
{
  (void)drawMask;
  if (primBatcher == nullptr) {
    return;
  }

  if (!mTex1 || !mTexHorz || !mTexUL || !mTexUR || !mTexLL || !mTexLR) {
    return;
  }

  const float left = CScriptLazyVar_float::GetValue(&mLeftLV);
  const float top = CScriptLazyVar_float::GetValue(&mTopLV);
  const float right = CScriptLazyVar_float::GetValue(&mRightLV);
  const float bottom = CScriptLazyVar_float::GetValue(&mBottomLV);
  const float borderWidth = static_cast<float>(FloorFrndintAdjustDown(CScriptLazyVar_float::GetValue(&mBorderWidthLV)));
  const float borderHeight =
    static_cast<float>(FloorFrndintAdjustDown(CScriptLazyVar_float::GetValue(&mBorderHeightLV)));

  const float innerLeft = left + borderWidth;
  const float innerRight = right - borderWidth;
  const float innerTop = top + borderHeight;
  const float innerBottom = bottom - borderHeight;

  const std::uint32_t color = mVertexAlpha;

  primBatcher->SetTexture(mTexUL);
  {
    const CD3DPrimBatcher::Vertex topLeft = MakeBorderVertex(left, top, color, 0.0f, 0.0f);
    const CD3DPrimBatcher::Vertex topRight = MakeBorderVertex(innerLeft, top, color, 1.0f, 0.0f);
    const CD3DPrimBatcher::Vertex bottomRight = MakeBorderVertex(innerLeft, innerTop, color, 1.0f, 1.0f);
    const CD3DPrimBatcher::Vertex bottomLeft = MakeBorderVertex(left, innerTop, color, 0.0f, 1.0f);
    primBatcher->DrawQuad(topLeft, topRight, bottomRight, bottomLeft);
  }

  primBatcher->SetTexture(mTexUR);
  {
    const CD3DPrimBatcher::Vertex topLeft = MakeBorderVertex(innerRight, top, color, 0.0f, 0.0f);
    const CD3DPrimBatcher::Vertex topRight = MakeBorderVertex(right, top, color, 1.0f, 0.0f);
    const CD3DPrimBatcher::Vertex bottomRight = MakeBorderVertex(right, innerTop, color, 1.0f, 1.0f);
    const CD3DPrimBatcher::Vertex bottomLeft = MakeBorderVertex(innerRight, innerTop, color, 0.0f, 1.0f);
    primBatcher->DrawQuad(topLeft, topRight, bottomRight, bottomLeft);
  }

  primBatcher->SetTexture(mTexLL);
  {
    const CD3DPrimBatcher::Vertex topLeft = MakeBorderVertex(left, innerBottom, color, 0.0f, 0.0f);
    const CD3DPrimBatcher::Vertex topRight = MakeBorderVertex(innerLeft, innerBottom, color, 1.0f, 0.0f);
    const CD3DPrimBatcher::Vertex bottomRight = MakeBorderVertex(innerLeft, bottom, color, 1.0f, 1.0f);
    const CD3DPrimBatcher::Vertex bottomLeft = MakeBorderVertex(left, bottom, color, 0.0f, 1.0f);
    primBatcher->DrawQuad(topLeft, topRight, bottomRight, bottomLeft);
  }

  primBatcher->SetTexture(mTexLR);
  {
    const CD3DPrimBatcher::Vertex topLeft = MakeBorderVertex(innerRight, innerBottom, color, 0.0f, 0.0f);
    const CD3DPrimBatcher::Vertex topRight = MakeBorderVertex(right, innerBottom, color, 1.0f, 0.0f);
    const CD3DPrimBatcher::Vertex bottomRight = MakeBorderVertex(right, bottom, color, 1.0f, 1.0f);
    const CD3DPrimBatcher::Vertex bottomLeft = MakeBorderVertex(innerRight, bottom, color, 0.0f, 1.0f);
    primBatcher->DrawQuad(topLeft, topRight, bottomRight, bottomLeft);
  }

  if ((right - left) > (borderWidth * 2.0f)) {
    primBatcher->SetTexture(mTexHorz);
    {
      const CD3DPrimBatcher::Vertex topLeft = MakeBorderVertex(innerLeft, top, color, 0.0f, 0.0f);
      const CD3DPrimBatcher::Vertex topRight = MakeBorderVertex(innerRight, top, color, 1.0f, 0.0f);
      const CD3DPrimBatcher::Vertex bottomRight = MakeBorderVertex(innerRight, innerTop, color, 1.0f, 1.0f);
      const CD3DPrimBatcher::Vertex bottomLeft = MakeBorderVertex(innerLeft, innerTop, color, 0.0f, 1.0f);
      primBatcher->DrawQuad(topLeft, topRight, bottomRight, bottomLeft);
    }

    {
      const CD3DPrimBatcher::Vertex topLeft = MakeBorderVertex(innerLeft, innerBottom, color, 0.0f, 1.0f);
      const CD3DPrimBatcher::Vertex topRight = MakeBorderVertex(innerRight, innerBottom, color, 1.0f, 1.0f);
      const CD3DPrimBatcher::Vertex bottomRight = MakeBorderVertex(innerRight, bottom, color, 1.0f, 0.0f);
      const CD3DPrimBatcher::Vertex bottomLeft = MakeBorderVertex(innerLeft, bottom, color, 0.0f, 0.0f);
      primBatcher->DrawQuad(topLeft, topRight, bottomRight, bottomLeft);
    }
  }

  if ((bottom - top) > (borderHeight * 2.0f)) {
    primBatcher->SetTexture(mTex1);
    {
      const CD3DPrimBatcher::Vertex topLeft = MakeBorderVertex(left, innerTop, color, 0.0f, 0.0f);
      const CD3DPrimBatcher::Vertex topRight = MakeBorderVertex(innerLeft, innerTop, color, 1.0f, 0.0f);
      const CD3DPrimBatcher::Vertex bottomRight = MakeBorderVertex(innerLeft, innerBottom, color, 1.0f, 1.0f);
      const CD3DPrimBatcher::Vertex bottomLeft = MakeBorderVertex(left, innerBottom, color, 0.0f, 1.0f);
      primBatcher->DrawQuad(topLeft, topRight, bottomRight, bottomLeft);
    }

    {
      const CD3DPrimBatcher::Vertex topLeft = MakeBorderVertex(innerRight, innerTop, color, 1.0f, 0.0f);
      const CD3DPrimBatcher::Vertex topRight = MakeBorderVertex(right, innerTop, color, 0.0f, 0.0f);
      const CD3DPrimBatcher::Vertex bottomRight = MakeBorderVertex(right, innerBottom, color, 0.0f, 1.0f);
      const CD3DPrimBatcher::Vertex bottomLeft = MakeBorderVertex(innerRight, innerBottom, color, 1.0f, 1.0f);
      primBatcher->DrawQuad(topLeft, topRight, bottomRight, bottomLeft);
    }
  }
}
