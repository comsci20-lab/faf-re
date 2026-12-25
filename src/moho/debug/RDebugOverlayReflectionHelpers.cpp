// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#include "scfa/core/reflection/Reflection.h"
#include "moho/debug/RDebugOverlayReflectionHelpers.h"

#include "moho/render/RDebugOverlay.h"
#include "moho/script/CScriptObject.h"

namespace
{
  [[nodiscard]] scfa::RType* CachedRDebugOverlayType()
  {
    static scfa::RType* sType = nullptr;
    return moho::debug_reflection::ResolveCachedType(sType, typeid(moho::RDebugOverlay));
  }

  [[nodiscard]] scfa::RType* CachedRTypeType()
  {
    static scfa::RType* sType = nullptr;
    return moho::debug_reflection::ResolveCachedType(sType, typeid(scfa::RType));
  }

  [[nodiscard]] scfa::RType* CachedRObjectType()
  {
    static scfa::RType* sType = nullptr;
    return moho::debug_reflection::ResolveCachedType(sType, typeid(scfa::RObject));
  }
} // namespace

namespace moho::debug_reflection
{

  scfa::RRef MakeRef(
    void* object,
    scfa::RType* const typeInfo
  )
  {
    scfa::RRef out{};
    out.mObj = object;
    out.mType = typeInfo;
    return out;
  }

  void AddBase(
    scfa::RType* const owner,
    scfa::RType* const baseType
  )
  {
    if (owner == nullptr || baseType == nullptr) {
      return;
    }

    scfa::AddReflectedBaseType(owner, baseType);
  }

  void AddBaseRDebugOverlay(
    scfa::RType* const owner
  )
  {
    AddBase(owner, CachedRDebugOverlayType());
  }

  void AddBaseRType(
    scfa::RType* const owner
  )
  {
    AddBase(owner, CachedRTypeType());
  }

  void AddBaseRObject(
    scfa::RType* const owner
  )
  {
    AddBase(owner, CachedRObjectType());
  }

  /**
   * Registers `moho::CScriptObject` as a reflected base of `owner`, naming the
   * base field after the base type.
   */
  void AddBaseCScriptObject(
    scfa::RType* const owner
  )
  {
    AddBase(owner, moho::CScriptObject::StaticGetClass());
  }
} // namespace moho::debug_reflection
