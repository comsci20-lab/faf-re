// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#include "moho/ui/UiPrivate.h"

#include "moho/render/textures/UiTexturePrefetch.h"

namespace
{
  constexpr const char* kCLuaWldUIProviderDestroyHelpText = "WldUIProvider:Destroy() - destroy the wldUIProvider";

  [[nodiscard]] scfa::RType* CachedCLuaWldUIProviderType()
  {
    static scfa::RType* cached = nullptr;
    if (!cached) {
      cached = scfa::REF_FindTypeNamed("CLuaWldUIProvider");
      if (!cached) {
        cached = scfa::REF_FindTypeNamed("Moho::CLuaWldUIProvider");
      }
    }
    return cached;
  }

  /**
   * Resolves one optional `CLuaWldUIProvider` from Lua object payload; raises Lua errors for non-game-object or
   * incorrect-type payloads and returns null for destroyed objects.
   */
  [[nodiscard]] moho::CLuaWldUIProvider* ResolveCLuaWldUIProviderOptionalOrError(
    const LuaPlus::LuaObject& object,
    LuaPlus::LuaState* const state
  )
  {
    constexpr const char* kExpectedGameObjectError = "A game object is required. (Did you use '.' where ':' belongs?)";
    constexpr const char* kIncorrectGameObjectTypeError =
      "Wrong type of game object.  (Did you call it using '.' instead of ':'?)";

    moho::CScriptObject** const scriptObjectSlot = moho::SCR_ScriptObjectSlot(object);
    if (scriptObjectSlot == nullptr) {
      luaL_error(state ? state->GetActiveCState() : nullptr, kExpectedGameObjectError);
      return nullptr;
    }

    moho::CScriptObject* const scriptObject = *scriptObjectSlot;
    if (scriptObject == nullptr) {
      return nullptr;
    }

    scfa::RType* const providerType = CachedCLuaWldUIProviderType();
    if (providerType == nullptr) {
      luaL_error(state ? state->GetActiveCState() : nullptr, kIncorrectGameObjectTypeError);
      return nullptr;
    }

    const scfa::RRef sourceRef = moho::SCR_MakeScriptObjectRef(scriptObject);
    const scfa::RRef upcast = scfa::REF_UpcastPtr(sourceRef, providerType);
    if (!upcast.mObj) {
      luaL_error(state ? state->GetActiveCState() : nullptr, kIncorrectGameObjectTypeError);
      return nullptr;
    }

    return static_cast<moho::CLuaWldUIProvider*>(upcast.mObj);
  }
} // namespace

/**
 * Constructs the multiple-inheritance world-UI provider: publishes the `IWldUIProvider` sub-object vtable,
 * default-constructs the embedded `CScriptObject` base, seeds the prefetch-texture cache lane to empty.
 */
moho::CLuaWldUIProvider::CLuaWldUIProvider(
  LuaPlus::LuaObject* const luaObject
)
  : IWldUIProvider()
  , CScriptObject()
{
  SetLuaObject(*luaObject);
}

/**
 * Dispatches the `StartLoadingDialog` Lua callback on the embedded script
 * object base lane.
 */
void moho::CLuaWldUIProvider::StartLoadingDialog()
{
  ui_texture_prefetch::OnLoadingStarted(); // Added in our engine implementation (ui_TexturePrefetch)
  (void)static_cast<CScriptObject*>(this)->RunScript("StartLoadingDialog");
}

/**
 * Dispatches the `UpdateLoadingDialog` Lua callback with one float argument.
 */
void moho::CLuaWldUIProvider::UpdateLoadingDialog(
  const float deltaSeconds
)
{
  static_cast<CScriptObject*>(this)->RunScriptNum("UpdateLoadingDialog", deltaSeconds);
}

/**
 * Dispatches the `StopLoadingDialog` Lua callback on the embedded script
 * object base lane.
 */
void moho::CLuaWldUIProvider::StopLoadingDialog()
{
  (void)static_cast<CScriptObject*>(this)->RunScript("StopLoadingDialog");
}

/**
 * Dispatches the `StartWaitingDialog` Lua callback on the embedded script
 * object base lane.
 */
void moho::CLuaWldUIProvider::StartWaitingDialog()
{
  (void)static_cast<CScriptObject*>(this)->RunScript("StartWaitingDialog");
}

/**
 * Dispatches the `UpdateWaitingDialog` Lua callback with one float argument.
 */
void moho::CLuaWldUIProvider::UpdateWaitingDialog(
  const float deltaSeconds
)
{
  static_cast<CScriptObject*>(this)->RunScriptNum("UpdateWaitingDialog", deltaSeconds);
}

/**
 * Dispatches the `StopWaitingDialog` Lua callback on the embedded script
 * object base lane.
 */
void moho::CLuaWldUIProvider::StopWaitingDialog()
{
  (void)static_cast<CScriptObject*>(this)->RunScript("StopWaitingDialog");
}

/**
 * Dispatches the `OnStart` Lua callback on the embedded script object base
 * lane.
 */
void moho::CLuaWldUIProvider::OnStart()
{
  (void)static_cast<CScriptObject*>(this)->RunScript("OnStart");
}

/**
 * Dispatches the `DestroyGameInterface` Lua callback on the embedded script
 * object base lane.
 */
void moho::CLuaWldUIProvider::DestroyGameInterface()
{
  ui_texture_prefetch::OnInterfaceDestroyed(); // Added in our engine implementation (ui_TexturePrefetch)
  (void)static_cast<CScriptObject*>(this)->RunScript("DestroyGameInterface");
}
/**
 * Unwraps raw Lua callback context and forwards to
 * `cfunc_CLuaWldUIProviderDestroyL`.
 */
int moho::cfunc_CLuaWldUIProviderDestroy(
  lua_State* const luaContext
)
{
  return cfunc_CLuaWldUIProviderDestroyL(ResolveBindingState(luaContext));
}

/**
 * Publishes the `WldUIProvider:Destroy()` Lua binder.
 */
moho::CScrLuaInitForm* moho::func_CLuaWldUIProviderDestroy_LuaFuncDef()
{
  static CScrLuaBinder binder(
    moho::SCR_UserLuaInitSet(),
    "Destroy",
    &moho::cfunc_CLuaWldUIProviderDestroy,
    &moho::CScrLuaMetatableFactory<moho::CLuaWldUIProvider>::Instance(),
    "CLuaWldUIProvider",
    kCLuaWldUIProviderDestroyHelpText
  );
  return &binder;
}

/**
 * Resolves one optional world-ui provider object and destroys it when alive.
 */
int moho::cfunc_CLuaWldUIProviderDestroyL(
  LuaPlus::LuaState* const state
)
{
  moho::SCR_ExpectExactArgs(state, 1, kCLuaWldUIProviderDestroyHelpText);

  const LuaPlus::LuaObject providerObject(LuaPlus::LuaStackObject(state, 1));
  CLuaWldUIProvider* const provider = ResolveCLuaWldUIProviderOptionalOrError(providerObject, state);
  if (provider != nullptr) {
    delete static_cast<IWldUIProvider*>(provider);
    if (sWldUIProvider != nullptr) {
      delete sWldUIProvider;
      sWldUIProvider = nullptr;
    }
  }
  return 0;
}

/**
 * Returns the reflection descriptor for the `CLuaWldUIProvider` type (cached, looked up by name on first use). The
 * empty stub returned nullptr, which broke reflection (GetDerivedObjectRef packed a null type).
 */
scfa::RType* moho::CLuaWldUIProvider::GetClass() const
{
  return CachedCLuaWldUIProviderType();
}

/**
 * Packs `{this, GetClass()}` into a reflection reference handle. Spelling it `reinterpret_cast<char*>(this) - 4` here,
 * where `this` is already the complete object, published a reference 4 bytes before it.
 */
scfa::RRef moho::CLuaWldUIProvider::GetDerivedObjectRef()
{
  return scfa::MakeSelfRef(this);
}

/**
 * Runs the provider's `GetPrefetchTextures` script; if it returns a table of texture paths, prefetches each one through
 * the live D3D device resources into mPrefetchData.
 */
void moho::CLuaWldUIProvider::CreateGameInterface(
  bool createGameInterface
)
{
  ui_texture_prefetch::OnInterfaceCreating(); // Added in our engine implementation (ui_TexturePrefetch)
  const LuaPlus::LuaObject prefetchTextures = RunScript("GetPrefetchTextures");
  if (!prefetchTextures.IsNil()) {
    if (!prefetchTextures.IsTable()) {
      throw std::runtime_error("GetPrefetchTextures returned something other than a table of strings");
    }

    for (LuaPlus::LuaTableIterator iter(const_cast<LuaPlus::LuaObject*>(&prefetchTextures), 1); !iter.m_isDone;
         iter.Next()) {
      ID3DDeviceResources* const resources = D3D_GetDevice()->GetResources();
      if (iter.m_isDone) {
        throw LuaPlus::LuaAssertion("IsValid()");
      }

      const char* const texturePath = iter.m_valueObj.GetString();
      std::shared_ptr<PrefetchData> handle{};
      resources->LoadPrefetchData(handle, texturePath);
      mPrefetchData.push_back(handle);
    }
  }

  RunScript("CreateGameInterface", createGameInterface);
}
