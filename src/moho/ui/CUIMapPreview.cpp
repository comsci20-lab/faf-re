// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#include "moho/ui/UiPrivate.h"

#include <cstdint>
#include <mutex>
#include <string>

#include "moho/misc/FileWaitHandleSet.h"
#include "moho/ui/UiMapPreviewCache.h"

namespace
{
  constexpr const char* kCUIMapPreviewSetTextureHelpText = "CUIMapPreview:SetTexture(texture_name)";
  constexpr const char* kCUIMapPreviewSetTextureFromMapHelpText = "CUIMapPreview:SetTextureFromMap(map_name)";
  constexpr const char* kCUIMapPreviewClearTextureHelpText = "CUIMapPreview::ClearTexture()";

  std::mutex sPreviewCacheMutex;
  moho::UiMapPreviewCache<moho::ID3DTextureSheet> sPreviewCache{};

  /** The key of the map file as it is now; empty, which the cache doesn't keep, when it isn't there. */
  [[nodiscard]] std::string PreviewKey(
    const char* const mapPath
  )
  {
    moho::SDiskFileInfo info;
    if (!moho::FILE_GetFileInfo(mapPath, &info, false)) {
      return {};
    }
    const std::uint64_t written =
      (static_cast<std::uint64_t>(info.mLastWriteTime.dwHighDateTime) << 32U) | info.mLastWriteTime.dwLowDateTime;
    return moho::UiMapPreviewKey(mapPath, info.mFileSize, written);
  }
} // namespace

scfa::RType* moho::CUIMapPreview::sType = nullptr;

/**
 * Constructs one map-preview control from Lua object + parent lanes and
 * initializes preview texture ownership lanes.
 */
moho::CUIMapPreview::CUIMapPreview(
  LuaPlus::LuaObject* const luaObject,
  CMauiControl* const parent
)
  : CMauiControl(luaObject, parent, "mappreview")
{
  mTexture = {};
}

/**
 * Releases the preview texture lane before the inherited control teardown
 * continues through `CMauiControl`.
 */
moho::CUIMapPreview::~CUIMapPreview()
{
  mTexture = {};
}

/**
 * Mirrors the deleting-destructor thunk lane for map-preview controls and
 * optionally frees the storage block.
 */
moho::CUIMapPreview* moho::CUIMapPreview::DeleteWithFlag(
  CUIMapPreview* const object,
  const std::uint8_t deleteFlags
) noexcept
{
  object->~CUIMapPreview();
  if ((deleteFlags & 1u) != 0u) {
    operator delete(object);
  }

  return object;
}

/**
 * Clears existing preview texture ownership and loads one map-preview texture
 * from D3D device resources by file path.
 */
bool moho::CUIMapPreview::SetTexture(
  const char* const texturePath
)
{
  mTexture = {};

  if (texturePath == nullptr || texturePath[0] == '\0') {
    return false;
  }

  ID3DDeviceResources::TextureResourceHandle loadedTexture{};
  if (CD3DDevice* const device = D3D_GetDevice(); device != nullptr) {
    if (ID3DDeviceResources* const resources = device->GetResources(); resources != nullptr) {
      resources->GetTexture(loadedTexture, texturePath, 0, true);
    }
  }

  mTexture = std::static_pointer_cast<ID3DTextureSheet>(loadedTexture);
  return mTexture.get() != nullptr;
}

/**
 * Clears existing preview texture ownership, loads one map in preview-only mode through `WLD_LoadMapPreview`, and binds
 * the resulting preview texture sheet when the load produced a preview chunk.
 */
bool moho::CUIMapPreview::SetTextureFromMap(
  const char* const mapPath
)
{
  mTexture = {};

  if (mapPath == nullptr || mapPath[0] == '\0') {
    return false;
  }

  const void* ownerToken = nullptr;
  if (CD3DDevice* const device = D3D_GetDevice(); device != nullptr) {
    ownerToken = device->GetResources();
  }

  const std::string key = ownerToken != nullptr ? PreviewKey(mapPath) : std::string();
  if (ownerToken != nullptr) {
    std::lock_guard<std::mutex> lock(sPreviewCacheMutex);
    if (std::shared_ptr<ID3DTextureSheet> cached = sPreviewCache.Find(ownerToken, key)) {
      mTexture = std::move(cached);
      return true;
    }
  }

  fa::auto_ptr<CWldMap> loadedMap = WLD_LoadMapPreview(mapPath);
  if (loadedMap.get() != nullptr && loadedMap->mMapPreviewChunk != nullptr) {
    mTexture = loadedMap->mMapPreviewChunk->mPreviewTexture;
  }

  if (mTexture && ownerToken != nullptr) {
    std::lock_guard<std::mutex> lock(sPreviewCacheMutex);
    sPreviewCache.Put(ownerToken, key, mTexture);
  }

  return mTexture.get() != nullptr;
}

void moho::UI_ClearMapPreviewCache() noexcept
{
  std::lock_guard<std::mutex> lock(sPreviewCacheMutex);
  sPreviewCache.Clear();
}

/**
 * Releases any currently bound map-preview texture ownership.
 */
void moho::CUIMapPreview::ClearTexture()
{
  mTexture = {};
}

/**
 * Renders the bound preview texture as an aspect-fit (letterbox/pillarbox) white-tinted textured quad centered inside
 * the control bounds, at the control's alpha. No-op when no texture is bound.
 */
void moho::CUIMapPreview::DoRender(
  CD3DPrimBatcher* const primBatcher,
  const std::int32_t drawMask
)
{
  (void)drawMask;

  if (!mTexture) {
    return;
  }

  float left = Layout(kLayoutLeft);
  float top = Layout(kLayoutTop);
  float right = Layout(kLayoutRight);
  float bottom = Layout(kLayoutBottom);

  moho::math::Vector3f dimensions{};
  (void)mTexture->GetDimensions(&dimensions);

  const float scaleX = (right - left) / dimensions.x;
  const float scaleY = (bottom - top) / dimensions.y;
  if (scaleY <= scaleX) {
    const float pad = ((right - left) - (dimensions.x * scaleY)) * 0.5f;
    left = left + pad;
    right = right - pad;
  } else {
    const float pad = ((bottom - top) - (dimensions.y * scaleX)) * 0.5f;
    top = top + pad;
    bottom = bottom - pad;
  }

  primBatcher->SetTexture(mTexture);

  // The alpha byte comes from SetAlpha like every other control's; the colour stays white.
  const std::uint32_t vertexColor = 0x00FFFFFFu | (mVertexAlpha & 0xFF000000u);
  const CD3DPrimBatcher::Vertex topLeft = MakeBorderVertex(left, top, vertexColor, 0.0f, 0.0f);
  const CD3DPrimBatcher::Vertex topRight = MakeBorderVertex(right, top, vertexColor, 1.0f, 0.0f);
  const CD3DPrimBatcher::Vertex bottomRight = MakeBorderVertex(right, bottom, vertexColor, 1.0f, 1.0f);
  const CD3DPrimBatcher::Vertex bottomLeft = MakeBorderVertex(left, bottom, vertexColor, 0.0f, 1.0f);
  primBatcher->DrawQuad(topLeft, topRight, bottomRight, bottomLeft);
}

/**
 * Unwraps raw Lua callback context and forwards to
 * `cfunc_CUIMapPreviewSetTextureL`.
 */
int moho::cfunc_CUIMapPreviewSetTexture(
  lua_State* const luaContext
)
{
  return cfunc_CUIMapPreviewSetTextureL(ResolveBindingState(luaContext));
}

/**
 * Publishes the `CUIMapPreview:SetTexture(...)` Lua binder.
 */
moho::CScrLuaInitForm* moho::func_CUIMapPreviewSetTexture_LuaFuncDef()
{
  static CScrLuaBinder binder(
    moho::SCR_UserLuaInitSet(),
    "SetTexture",
    &moho::cfunc_CUIMapPreviewSetTexture,
    &moho::CScrLuaMetatableFactory<moho::CUIMapPreview>::Instance(),
    "CUIMapPreview",
    kCUIMapPreviewSetTextureHelpText
  );
  return &binder;
}

/**
 * Reads one `CUIMapPreview` plus texture-path string and returns one success
 * boolean from `CUIMapPreview::SetTexture`.
 */
int moho::cfunc_CUIMapPreviewSetTextureL(
  LuaPlus::LuaState* const state
)
{
  moho::SCR_ExpectExactArgs(state, 2, kCUIMapPreviewSetTextureHelpText);

  LuaPlus::LuaObject mapPreviewObject(LuaPlus::LuaStackObject(state, 1));
  CUIMapPreview* const mapPreview = SCR_FromLua_CUIMapPreview(mapPreviewObject, state);

  LuaPlus::LuaStackObject textureArg(state, 2);
  const char* texturePath = lua_tostring(state->m_state, 2);
  if (texturePath == nullptr) {
    LuaPlus::LuaStackObject::TypeError(&textureArg, "string");
    texturePath = "";
  }

  const bool success = mapPreview->SetTexture(texturePath);
  lua_pushboolean(state->m_state, success);
  (void)lua_gettop(state->m_state);
  return 1;
}

/**
 * Unwraps raw Lua callback context and forwards to
 * `cfunc_CUIMapPreviewSetTextureFromMapL`.
 */
int moho::cfunc_CUIMapPreviewSetTextureFromMap(
  lua_State* const luaContext
)
{
  return cfunc_CUIMapPreviewSetTextureFromMapL(ResolveBindingState(luaContext));
}

/**
 * Publishes the `CUIMapPreview:SetTextureFromMap(...)` Lua binder.
 */
moho::CScrLuaInitForm* moho::func_CUIMapPreviewSetTextureFromMap_LuaFuncDef()
{
  static CScrLuaBinder binder(
    moho::SCR_UserLuaInitSet(),
    "SetTextureFromMap",
    &moho::cfunc_CUIMapPreviewSetTextureFromMap,
    &moho::CScrLuaMetatableFactory<moho::CUIMapPreview>::Instance(),
    "CUIMapPreview",
    kCUIMapPreviewSetTextureFromMapHelpText
  );
  return &binder;
}

/**
 * Reads one `CUIMapPreview` plus map-path string and returns one success
 * boolean from `CUIMapPreview::SetTextureFromMap`.
 */
int moho::cfunc_CUIMapPreviewSetTextureFromMapL(
  LuaPlus::LuaState* const state
)
{
  moho::SCR_ExpectExactArgs(state, 2, kCUIMapPreviewSetTextureFromMapHelpText);

  LuaPlus::LuaObject mapPreviewObject(LuaPlus::LuaStackObject(state, 1));
  CUIMapPreview* const mapPreview = SCR_FromLua_CUIMapPreview(mapPreviewObject, state);

  LuaPlus::LuaStackObject mapArg(state, 2);
  const char* mapPath = lua_tostring(state->m_state, 2);
  if (mapPath == nullptr) {
    LuaPlus::LuaStackObject::TypeError(&mapArg, "string");
    mapPath = "";
  }

  const bool success = mapPreview->SetTextureFromMap(mapPath);
  lua_pushboolean(state->m_state, success);
  (void)lua_gettop(state->m_state);
  return 1;
}

/**
 * Unwraps raw Lua callback context and forwards to
 * `cfunc_CUIMapPreviewClearTextureL`.
 */
int moho::cfunc_CUIMapPreviewClearTexture(
  lua_State* const luaContext
)
{
  return cfunc_CUIMapPreviewClearTextureL(ResolveBindingState(luaContext));
}

/**
 * Publishes the `CUIMapPreview:ClearTexture()` Lua binder.
 */
moho::CScrLuaInitForm* moho::func_CUIMapPreviewClearTexture_LuaFuncDef()
{
  static CScrLuaBinder binder(
    moho::SCR_UserLuaInitSet(),
    "ClearTexture",
    &moho::cfunc_CUIMapPreviewClearTexture,
    &moho::CScrLuaMetatableFactory<moho::CUIMapPreview>::Instance(),
    "CUIMapPreview",
    kCUIMapPreviewClearTextureHelpText
  );
  return &binder;
}

/**
 * Reads one `CUIMapPreview` and clears its currently bound preview texture.
 */
int moho::cfunc_CUIMapPreviewClearTextureL(
  LuaPlus::LuaState* const state
)
{
  moho::SCR_ExpectExactArgs(state, 1, kCUIMapPreviewClearTextureHelpText);

  LuaPlus::LuaObject mapPreviewObject(LuaPlus::LuaStackObject(state, 1));
  CUIMapPreview* const mapPreview = SCR_FromLua_CUIMapPreview(mapPreviewObject, state);
  mapPreview->ClearTexture();
  return 0;
}

/**
 * Returns the cached reflection descriptor for `CUIMapPreview`, resolved via
 * RTTI on first use.
 */
scfa::RType* moho::CUIMapPreview::GetClass() const
{
  if (!sType) {
    sType = scfa::LookupRType(typeid(CUIMapPreview));
  }
  return sType;
}

/**
 * Packs `{this, GetClass()}` as a reflection reference handle.
 */
scfa::RRef moho::CUIMapPreview::GetDerivedObjectRef()
{
  return scfa::MakeSelfRef(this);
}
