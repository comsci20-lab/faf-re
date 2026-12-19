// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. Source-available; see LICENSE.
#include "moho/ui/UiPrivate.h"

namespace
{
  constexpr const char* kInternalCreateScrollbarHelpText =
    "InternalCreateScrollbar(luaobj,parent,axis) -- for internal use by CreateScrollBar()";
  constexpr const char* kCMauiScrollbarSetNewTexturesHelpText =
    "SetNewTextures(backgroundTexture, thumbMiddleTexture, thumbTopTexture, thumbBottomTexture)";
  constexpr const char* kCMauiScrollbarSetScrollableHelpText =
    "Scrollbar:SetScrollable(scrollable) -- set the scrollable object connected to this scrollbar";
  constexpr const char* kCMauiScrollbarDoScrollLinesHelpText = "DoScrollLines(float)";
  constexpr const char* kCMauiScrollbarDoScrollPagesHelpText = "DoScrollPages(float)";

  struct ScrollbarQuadUvs
  {
    float mTopLeftU = 0.0f;
    float mTopLeftV = 0.0f;
    float mTopRightU = 1.0f;
    float mTopRightV = 0.0f;
    float mBottomRightU = 1.0f;
    float mBottomRightV = 1.0f;
    float mBottomLeftU = 0.0f;
    float mBottomLeftV = 1.0f;
  };

  [[nodiscard]] ScrollbarQuadUvs MakeScrollbarQuadUvs(
    const bool vertical
  ) noexcept
  {
    if (vertical) {
      return {};
    }

    return ScrollbarQuadUvs{
      0.0f,
      1.0f,
      0.0f,
      0.0f,
      1.0f,
      0.0f,
      1.0f,
      1.0f,
    };
  }

  void DrawScrollbarQuad(
    moho::CD3DPrimBatcher* const primBatcher,
    const std::shared_ptr<moho::CD3DBatchTexture>& texture,
    const float left,
    const float top,
    const float right,
    const float bottom,
    const std::uint32_t color,
    const ScrollbarQuadUvs& uvs
  )
  {
    primBatcher->SetTexture(texture);

    const moho::CD3DPrimBatcher::Vertex topLeft = MakeBorderVertex(left, top, color, uvs.mTopLeftU, uvs.mTopLeftV);
    const moho::CD3DPrimBatcher::Vertex topRight = MakeBorderVertex(right, top, color, uvs.mTopRightU, uvs.mTopRightV);
    const moho::CD3DPrimBatcher::Vertex bottomRight =
      MakeBorderVertex(right, bottom, color, uvs.mBottomRightU, uvs.mBottomRightV);
    const moho::CD3DPrimBatcher::Vertex bottomLeft =
      MakeBorderVertex(left, bottom, color, uvs.mBottomLeftU, uvs.mBottomLeftV);
    primBatcher->DrawQuad(topLeft, topRight, bottomRight, bottomLeft);
  }
} // namespace

scfa::RType* moho::CMauiScrollbar::sType = nullptr;

/**
 * Unwraps raw Lua callback context and forwards to
 * `cfunc_InternalCreateScrollbarL`.
 */
int moho::cfunc_InternalCreateScrollbar(
  lua_State* const luaContext
)
{
  return cfunc_InternalCreateScrollbarL(ResolveBindingState(luaContext));
}

/**
 * Publishes the global `InternalCreateScrollbar(...)` Lua binder.
 */
moho::CScrLuaInitForm* moho::func_InternalCreateScrollbar_LuaFuncDef()
{
  static CScrLuaBinder binder(
    moho::SCR_UserLuaInitSet(),
    "InternalCreateScrollbar",
    &moho::cfunc_InternalCreateScrollbar,
    nullptr,
    "<global>",
    kInternalCreateScrollbarHelpText
  );
  return &binder;
}

/**
 * Reads `(luaobj,parent,axisText)`, constructs one scrollbar control,
 * dispatches `OnInit`, and pushes the created control object.
 */
int moho::cfunc_InternalCreateScrollbarL(
  LuaPlus::LuaState* const state
)
{
  moho::SCR_ExpectExactArgs(state, 3, kInternalCreateScrollbarHelpText);

  LuaPlus::LuaObject parentObject(LuaPlus::LuaStackObject(state, 2));
  CMauiControl* const parentControl = SCR_FromLua_CMauiControl(parentObject, state);

  LuaPlus::LuaStackObject axisArg(state, 3);
  const char* const axisLexical = lua_tostring(state->m_state, 3);
  if (axisLexical == nullptr) {
    axisArg.TypeError("string");
  }

  EMauiScrollAxis axis = static_cast<EMauiScrollAxis>(0);
  scfa::RRef axisRef{};
  axisRef = scfa::MakeRRef<moho::EMauiScrollAxis>(&axis);
  (void)axisRef.SetLexical(axisLexical);

  LuaPlus::LuaObject luaObject(LuaPlus::LuaStackObject(state, 1));
  auto* const scrollbar = AllocateZeroedUiObject<CMauiScrollbar>(0x158u);
  new (scrollbar) CMauiScrollbar(&luaObject, parentControl, axis);
  scrollbar->DoInit();
  scrollbar->mLuaObj.PushStack(state);
  return 1;
}

/**
 * Constructs one scrollbar control from Lua object + parent lanes and
 * initializes draggable/texture/axis runtime state lanes.
 */
moho::CMauiScrollbar::CMauiScrollbar(
  LuaPlus::LuaObject* const luaObject,
  CMauiControl* const parent,
  const EMauiScrollAxis axis
)
  : CMauiControl(luaObject, parent, "scrollbar")
{
  mScrollable = {};
  mThumbTop = {};
  mThumbBottom = {};
  mThumbMiddle = {};
  mBackground = {};
  mDragStart = 0.0f;
  mTopAtDragStart = 0.0f;
  mAxis = axis;
}

/**
 * Tears down one scrollbar control in-place in reverse construction order. 1. Release the four `CD3DBatchTexture`
 * shared-pointer lanes in reverse 2. Unlink the bound scrollable focus sentinel (`mScrollable`). 3.
 */
moho::CMauiScrollbar::~CMauiScrollbar()
{

  // The four texture lanes are real members now, so the compiler emits their
  // `~shared_ptr` after this body in reverse declaration order. Releasing them
  // here as well would decrement each refcount twice.

  // `mScrollable` is unlinked by its own destructor, after the textures, since
  // it is declared first.

  // ---- Step 3: the embedded IMauiDragger sub-object ----
  // Both are `~IMauiDragger` inlined.
}

/**
 * Replaces any non-null scrollbar texture lanes (background, thumb-middle,
 * thumb-top, thumb-bottom).
 */
void moho::CMauiScrollbar::SetTextures(
  const std::shared_ptr<CD3DBatchTexture>& background,
  const std::shared_ptr<CD3DBatchTexture>& thumbMiddle,
  const std::shared_ptr<CD3DBatchTexture>& thumbTop,
  const std::shared_ptr<CD3DBatchTexture>& thumbBottom
)
{

  if (background.get() != nullptr) {
    mBackground = background;
  }
  if (thumbMiddle.get() != nullptr) {
    mThumbMiddle = thumbMiddle;
  }
  if (thumbTop.get() != nullptr) {
    mThumbTop = thumbTop;
  }
  if (thumbBottom.get() != nullptr) {
    mThumbBottom = thumbBottom;
  }
}

/**
 * Draws the scrollbar background and textured thumb from the attached scrollable control range. Declared without
 * `override` this was not the render slot at all, so the scrollbar rendered through `CMauiControl::DoRender`.
 */
void moho::CMauiScrollbar::DoRender(
  CD3DPrimBatcher* const primBatcher,
  const std::int32_t drawMask
)
{
  (void)drawMask;
  if (primBatcher == nullptr) {
    return;
  }

  const bool vertical = mAxis == MSA_Vert;

  const float left = CScriptLazyVar_float::GetValue(&mLeftLV);
  const float top = CScriptLazyVar_float::GetValue(&mTopLV);
  const float right = CScriptLazyVar_float::GetValue(&mRightLV);
  const float bottom = CScriptLazyVar_float::GetValue(&mBottomLV);

  float minRange = 0.0f;
  float maxRange = 0.0f;
  float minVisible = 0.0f;
  float maxVisible = 0.0f;
  if (CMauiControl* const scrollableControl = mScrollable.GetObjectPtr(); scrollableControl != nullptr) {
    const SMauiScrollValues scrollValues = scrollableControl->GetScrollValues(mAxis);
    minRange = scrollValues.mMinRange;
    maxRange = scrollValues.mMaxRange;
    minVisible = scrollValues.mMinVisible;
    maxVisible = scrollValues.mMaxVisible;
  }

  const float trackStart = vertical ? top : left;
  const float trackEnd = vertical ? bottom : right;
  float thumbStart = trackStart;
  float thumbEnd = trackEnd;
  if (maxRange > minRange) {
    const float trackSpan = trackEnd - trackStart;
    const float rangeSpan = maxRange - minRange;
    thumbStart = (trackSpan * ((minVisible - minRange) / rangeSpan)) + trackStart;
    thumbEnd = (trackSpan * ((maxVisible - minRange) / rangeSpan)) + trackStart;
  }

  thumbStart = static_cast<float>(FloorFrndintAdjustDown(thumbStart));
  thumbEnd = static_cast<float>(FloorFrndintAdjustDown(thumbEnd));

  const ScrollbarQuadUvs uvs = MakeScrollbarQuadUvs(vertical);
  const std::uint32_t color = mVertexAlpha;

  if (mBackground) {
    DrawScrollbarQuad(primBatcher, mBackground, left, top, right, bottom, color, uvs);
  }

  if (!mThumbTop || !mThumbBottom || !mThumbMiddle) {
    return;
  }

  const float topCapLength = static_cast<float>(mThumbTop->mHeight);
  const float bottomCapLength = static_cast<float>(mThumbBottom->mHeight);
  const float capLength = topCapLength + bottomCapLength;
  if (capLength >= (thumbEnd - thumbStart)) {
    const float thumbCenter = thumbEnd - ((thumbEnd - thumbStart) * 0.5f);
    thumbStart = thumbCenter - topCapLength;
    thumbEnd = thumbCenter + bottomCapLength;
  }

  if (vertical) {
    DrawScrollbarQuad(primBatcher, mThumbTop, left, thumbStart, right, thumbStart + topCapLength, color, uvs);
    DrawScrollbarQuad(primBatcher, mThumbBottom, left, thumbEnd - bottomCapLength, right, thumbEnd, color, uvs);

    if (std::fabs(thumbEnd - thumbStart) > capLength) {
      DrawScrollbarQuad(
        primBatcher,
        mThumbMiddle,
        left,
        (thumbStart + topCapLength) - 1.0f,
        right,
        thumbEnd - bottomCapLength,
        color,
        uvs
      );
    }
    return;
  }

  DrawScrollbarQuad(primBatcher, mThumbTop, thumbStart - topCapLength, top, thumbStart, bottom, color, uvs);
  DrawScrollbarQuad(primBatcher, mThumbBottom, thumbEnd, top, thumbEnd + bottomCapLength, bottom, color, uvs);

  if (std::fabs(thumbEnd - thumbStart) > capLength) {
    DrawScrollbarQuad(
      primBatcher, mThumbMiddle, thumbStart - topCapLength, top, thumbEnd + bottomCapLength, bottom, color, uvs
    );
  }
}

/**
 * Handles click/wheel scrollbar interaction lanes by translating mouse
 * position to page-step or drag-capture behavior on the bound scroll target.
 */
bool moho::CMauiScrollbar::HandleEvent(
  const SMauiEventData& eventData
)
{
  const EMauiEventType eventType = eventData.mEventType;
  CMauiControl* const scrollableControl = mScrollable.GetObjectPtr();

  if ((eventType == MET_ButtonPress || eventType == MET_ButtonDClick) && eventData.mKeyCode == kPostDraggerLeftButton) {
    if (scrollableControl != nullptr) {
      const EMauiScrollAxis axis = mAxis;

      const CScriptLazyVar_float* topLane = &mTopLV;
      const CScriptLazyVar_float* bottomLane = &mBottomLV;
      if (axis != MSA_Vert) {
        topLane = &mRightLV;
        bottomLane = &mLeftLV;
      }

      const float topEdge = CScriptLazyVar_float::GetValue(topLane);
      const float bottomEdge = CScriptLazyVar_float::GetValue(bottomLane);
      const float mousePosition = axis == MSA_Vert ? eventData.mMousePos.y : eventData.mMousePos.x;

      const SMauiScrollValues scrollValues = scrollableControl->GetScrollValues(axis);
      const float minRange = scrollValues.mMinRange;
      const float maxRange = scrollValues.mMaxRange;
      const float minVisible = scrollValues.mMinVisible;

      float thumbStart = topEdge;
      float thumbEnd = bottomEdge;
      if (maxRange > minRange) {
        const float trackSpan = bottomEdge - topEdge;
        const float rangeSpan = maxRange - minRange;
        thumbStart = (((scrollValues.mMinVisible - minRange) / rangeSpan) * trackSpan) + topEdge;
        thumbEnd = (((scrollValues.mMaxVisible - minRange) / rangeSpan) * trackSpan) + topEdge;
      }

      if (topEdge <= mousePosition) {
        if (thumbStart > mousePosition) {
          scrollableControl->ScrollPages(axis, -1.0f);
          return true;
        }

        if (thumbEnd > mousePosition) {
          mDragStart = mousePosition;
          mTopAtDragStart = minVisible;
          SMauiEventData mutableEventData = eventData;
          func_PostDragger(GetRootFrame(), static_cast<moho::IMauiDragger*>(this), &mutableEventData);
          return true;
        }

        if (bottomEdge > mousePosition) {
          scrollableControl->ScrollPages(axis, 1.0f);
        }
      }
    }

    return true;
  }

  if (eventType != MET_WheelRotation) {
    return false;
  }

  if (scrollableControl != nullptr && mAxis == MSA_Vert) {
    const float lineDelta = eventData.mWheelRotation <= 0 ? 1.0f : -1.0f;
    scrollableControl->ScrollLines(MSA_Vert, lineDelta);
  }

  return true;
}

/**
 * Converts mouse drag delta into scroll-range displacement and updates
 * `ScrollSetTop` on the attached scrollable control.
 */
void moho::CMauiScrollbar::DragMove(
  const SMauiEventData* const eventData
)
{
  CMauiControl* const scrollableControl = mScrollable.GetObjectPtr();
  if (scrollableControl == nullptr) {
    return;
  }

  const EMauiScrollAxis axis = mAxis;
  const float mousePosition = axis == MSA_Vert ? eventData->mMousePos.y : eventData->mMousePos.x;
  const float delta = mousePosition - mDragStart;

  const SMauiScrollValues scrollValues = scrollableControl->GetScrollValues(axis);
  const float minRange = scrollValues.mMinRange;
  const float maxRange = scrollValues.mMaxRange;

  const float bottom = CScriptLazyVar_float::GetValue(&mBottomLV);
  const float top = CScriptLazyVar_float::GetValue(&mTopLV);
  const float rangePerPixel = (maxRange - minRange) / (bottom - top);

  scrollableControl->ScrollSetTop(axis, (rangePerPixel * delta) + mTopAtDragStart);
}

/**
 * No-op drag release hook for the scrollbar dragger lane.
 */
void moho::CMauiScrollbar::DragRelease(
  const SMauiEventData* const
)
{}

/**
 * No-op replacement/cancel hook for the scrollbar dragger lane.
 */
void moho::CMauiScrollbar::OnCurrentDraggerReplaced() {}

/**
 * Unwraps raw Lua callback context and forwards to
 * `cfunc_CMauiScrollbarSetScrollableL`.
 */
int moho::cfunc_CMauiScrollbarSetScrollable(
  lua_State* const luaContext
)
{
  return cfunc_CMauiScrollbarSetScrollableL(ResolveBindingState(luaContext));
}

/**
 * Publishes the `CMauiScrollbar:SetScrollable(...)` Lua binder.
 */
moho::CScrLuaInitForm* moho::func_CMauiScrollbarSetScrollable_LuaFuncDef()
{
  static CScrLuaBinder binder(
    moho::SCR_UserLuaInitSet(),
    "SetScrollable",
    &moho::cfunc_CMauiScrollbarSetScrollable,
    &moho::CScrLuaMetatableFactory<moho::CMauiScrollbar>::Instance(),
    "CMauiScrollbar",
    kCMauiScrollbarSetScrollableHelpText
  );
  return &binder;
}

/**
 * Reads one scrollbar and one control and binds scroll target link lanes.
 */
int moho::cfunc_CMauiScrollbarSetScrollableL(
  LuaPlus::LuaState* const state
)
{
  moho::SCR_ExpectExactArgs(state, 2, kCMauiScrollbarSetScrollableHelpText);

  const LuaPlus::LuaObject scrollbarObject(LuaPlus::LuaStackObject(state, 1));
  CMauiScrollbar* const scrollbar = SCR_FromLua_CMauiScrollbar(scrollbarObject, state);

  const LuaPlus::LuaObject scrollableObject(LuaPlus::LuaStackObject(state, 2));
  CMauiControl* const scrollableControl = SCR_FromLua_CMauiControl(scrollableObject, state);

  scrollbar->mScrollable.ResetFromObject(scrollableControl);

  lua_settop(state->m_state, 1);
  return 1;
}

/**
 * Unwraps raw Lua callback context and forwards to
 * `cfunc_CMauiScrollbarSetNewTexturesL`.
 */
int moho::cfunc_CMauiScrollbarSetNewTextures(
  lua_State* const luaContext
)
{
  return cfunc_CMauiScrollbarSetNewTexturesL(ResolveBindingState(luaContext));
}

/**
 * Publishes the `CMauiScrollbar:SetNewTextures(...)` Lua binder.
 */
moho::CScrLuaInitForm* moho::func_CMauiScrollbarSetNewTextures_LuaFuncDef()
{
  static CScrLuaBinder binder(
    moho::SCR_UserLuaInitSet(),
    "SetNewTextures",
    &moho::cfunc_CMauiScrollbarSetNewTextures,
    &moho::CScrLuaMetatableFactory<moho::CMauiScrollbar>::Instance(),
    "CMauiScrollbar",
    kCMauiScrollbarSetNewTexturesHelpText
  );
  return &binder;
}

/**
 * Reads one `CMauiScrollbar` plus four optional texture-path lanes and forwards resolved textures (with warning-color
 * fallbacks) to `CMauiScrollbar::SetTextures`.
 */
int moho::cfunc_CMauiScrollbarSetNewTexturesL(
  LuaPlus::LuaState* const state
)
{
  moho::SCR_ExpectExactArgs(state, 5, kCMauiScrollbarSetNewTexturesHelpText);

  auto scrollbarObject = LuaPlus::LuaObject(LuaPlus::LuaStackObject(state, 1));
  CMauiScrollbar* const scrollbar = SCR_FromLua_CMauiScrollbar(scrollbarObject, state);

  std::shared_ptr<CD3DBatchTexture> backgroundTexture{};
  if (lua_type(state->m_state, 2) != LUA_TNIL) {
    LuaPlus::LuaStackObject textureArg(state, 2);
    const char* texturePath = lua_tostring(state->m_state, 2);
    if (texturePath == nullptr) {
      LuaPlus::LuaStackObject::TypeError(&textureArg, "string");
      texturePath = "";
    }

    backgroundTexture = CD3DBatchTexture::FromFile(texturePath, 1u);
    if (!backgroundTexture) {
      scfa::Warnf("Scrollbar:SetTextures was unable to load background: %s", texturePath);
      backgroundTexture = CD3DBatchTexture::FromSolidColor(0xFFAAAA00u);
    }
  }

  std::shared_ptr<CD3DBatchTexture> thumbMiddleTexture{};
  if (lua_type(state->m_state, 3) != LUA_TNIL) {
    LuaPlus::LuaStackObject textureArg(state, 3);
    const char* texturePath = lua_tostring(state->m_state, 3);
    if (texturePath == nullptr) {
      LuaPlus::LuaStackObject::TypeError(&textureArg, "string");
      texturePath = "";
    }

    thumbMiddleTexture = CD3DBatchTexture::FromFile(texturePath, 1u);
    if (!thumbMiddleTexture) {
      scfa::Warnf("Scrollbar:SetTextures was unable to load thumbMiddle: %s", texturePath);
      thumbMiddleTexture = CD3DBatchTexture::FromSolidColor(0xFFAAAA00u);
    }
  }

  std::shared_ptr<CD3DBatchTexture> thumbTopTexture{};
  if (lua_type(state->m_state, 4) != LUA_TNIL) {
    LuaPlus::LuaStackObject textureArg(state, 4);
    const char* texturePath = lua_tostring(state->m_state, 4);
    if (texturePath == nullptr) {
      LuaPlus::LuaStackObject::TypeError(&textureArg, "string");
      texturePath = "";
    }

    thumbTopTexture = CD3DBatchTexture::FromFile(texturePath, 1u);
    if (!thumbTopTexture) {
      scfa::Warnf("Scrollbar:SetTextures was unable to load thumbTop: %s", texturePath);
      thumbTopTexture = CD3DBatchTexture::FromSolidColor(0xFFAAAA00u);
    }
  }

  std::shared_ptr<CD3DBatchTexture> thumbBottomTexture{};
  if (lua_type(state->m_state, 5) != LUA_TNIL) {
    LuaPlus::LuaStackObject textureArg(state, 5);
    const char* texturePath = lua_tostring(state->m_state, 5);
    if (texturePath == nullptr) {
      LuaPlus::LuaStackObject::TypeError(&textureArg, "string");
      texturePath = "";
    }

    thumbBottomTexture = CD3DBatchTexture::FromFile(texturePath, 1u);
    if (!thumbBottomTexture) {
      scfa::Warnf("Scrollbar:SetTextures was unable to load thumbBottom: %s", texturePath);
      thumbBottomTexture = CD3DBatchTexture::FromSolidColor(0xFFAAAA00u);
    }
  }

  scrollbar->SetTextures(backgroundTexture, thumbMiddleTexture, thumbTopTexture, thumbBottomTexture);
  lua_settop(state->m_state, 1);
  return 1;
}

/**
 * Unwraps raw Lua callback context and forwards to
 * `cfunc_CMauiScrollbarDoScrollLinesL`.
 */
int moho::cfunc_CMauiScrollbarDoScrollLines(
  lua_State* const luaContext
)
{
  return cfunc_CMauiScrollbarDoScrollLinesL(ResolveBindingState(luaContext));
}

/**
 * Publishes the `CMauiScrollbar:DoScrollLines(...)` Lua binder.
 */
moho::CScrLuaInitForm* moho::func_CMauiScrollbarDoScrollLines_LuaFuncDef()
{
  static CScrLuaBinder binder(
    moho::SCR_UserLuaInitSet(),
    "DoScrollLines",
    &moho::cfunc_CMauiScrollbarDoScrollLines,
    &moho::CScrLuaMetatableFactory<moho::CMauiScrollbar>::Instance(),
    "CMauiScrollbar",
    kCMauiScrollbarDoScrollLinesHelpText
  );
  return &binder;
}

/**
 * Reads one `CMauiScrollbar` plus numeric amount and forwards line-scroll to
 * its current scrollable control lane.
 */
int moho::cfunc_CMauiScrollbarDoScrollLinesL(
  LuaPlus::LuaState* const state
)
{
  moho::SCR_ExpectExactArgs(state, 2, kCMauiScrollbarDoScrollLinesHelpText);

  LuaPlus::LuaObject scrollbarObject(LuaPlus::LuaStackObject(state, 1));
  CMauiScrollbar* const scrollbar = SCR_FromLua_CMauiScrollbar(scrollbarObject, state);

  if (CMauiControl* const scrollableControl = scrollbar->mScrollable.GetObjectPtr()) {
    LuaPlus::LuaStackObject amountArg(state, 2);
    if (lua_type(state->m_state, 2) != LUA_TNUMBER) {
      LuaPlus::LuaStackObject::TypeError(&amountArg, "number");
    }

    const float amount = static_cast<float>(lua_tonumber(state->m_state, 2));
    scrollableControl->ScrollLines(scrollbar->mAxis, amount);
  }

  lua_settop(state->m_state, 1);
  return 1;
}

/**
 * Unwraps raw Lua callback context and forwards to
 * `cfunc_CMauiScrollbarDoScrollPagesL`.
 */
int moho::cfunc_CMauiScrollbarDoScrollPages(
  lua_State* const luaContext
)
{
  return cfunc_CMauiScrollbarDoScrollPagesL(ResolveBindingState(luaContext));
}

/**
 * Publishes the `CMauiScrollbar:DoScrollPages(...)` Lua binder.
 */
moho::CScrLuaInitForm* moho::func_CMauiScrollbarDoScrollPages_LuaFuncDef()
{
  static CScrLuaBinder binder(
    moho::SCR_UserLuaInitSet(),
    "DoScrollPages",
    &moho::cfunc_CMauiScrollbarDoScrollPages,
    &moho::CScrLuaMetatableFactory<moho::CMauiScrollbar>::Instance(),
    "CMauiScrollbar",
    kCMauiScrollbarDoScrollPagesHelpText
  );
  return &binder;
}

/**
 * Reads one `CMauiScrollbar` plus numeric amount and forwards page-scroll to
 * its current scrollable control lane.
 */
int moho::cfunc_CMauiScrollbarDoScrollPagesL(
  LuaPlus::LuaState* const state
)
{
  moho::SCR_ExpectExactArgs(state, 2, kCMauiScrollbarDoScrollPagesHelpText);

  LuaPlus::LuaObject scrollbarObject(LuaPlus::LuaStackObject(state, 1));
  CMauiScrollbar* const scrollbar = SCR_FromLua_CMauiScrollbar(scrollbarObject, state);

  if (CMauiControl* const scrollableControl = scrollbar->mScrollable.GetObjectPtr()) {
    LuaPlus::LuaStackObject amountArg(state, 2);
    if (lua_type(state->m_state, 2) != LUA_TNUMBER) {
      LuaPlus::LuaStackObject::TypeError(&amountArg, "number");
    }

    const float amount = static_cast<float>(lua_tonumber(state->m_state, 2));
    scrollableControl->ScrollPages(scrollbar->mAxis, amount);
  }

  lua_settop(state->m_state, 1);
  return 1;
}

/**
 * Returns the cached reflection descriptor for `CMauiScrollbar`, resolved via
 * RTTI on first use.
 */
scfa::RType* moho::CMauiScrollbar::GetClass() const
{
  if (!sType) {
    sType = scfa::LookupRType(typeid(CMauiScrollbar));
  }
  return sType;
}

/**
 * Packs `{this, GetClass()}` as a reflection reference handle.
 */
scfa::RRef moho::CMauiScrollbar::GetDerivedObjectRef()
{
  return scfa::MakeSelfRef(this);
}
