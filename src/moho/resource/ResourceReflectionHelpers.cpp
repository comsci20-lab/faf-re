// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#include "scfa/core/reflection/Reflection.h"
#include "moho/resource/ResourceReflectionHelpers.h"

#include <typeinfo>

#include "scfa/core/streams/MemBufferStream.h"
#include "moho/animation/CAniSkel.h"
#include "moho/resource/CAniResourceSkel.h"
#include "moho/resource/CParticleTexture.h"
#include "moho/resource/CSimResources.h"
#include "moho/resource/IResources.h"
#include "moho/resource/ISimResources.h"

namespace moho::resource_reflection
{
  namespace
  {
  } // namespace

  scfa::RType* ResolveCAniSkelType()
  {
    return scfa::CachedLookup(moho::CAniSkel::sType, typeid(moho::CAniSkel));
  }

  scfa::RType* ResolveCParticleTextureType()
  {
    return scfa::CachedLookup(moho::CParticleTexture::sType, typeid(moho::CParticleTexture));
  }

  scfa::RType* ResolveCSimResourcesType()
  {
    return scfa::CachedLookup(moho::CSimResources::sType, typeid(moho::CSimResources));
  }

  scfa::RType* ResolveISimResourcesType()
  {
    return scfa::CachedLookup(moho::ISimResources::sType, typeid(moho::ISimResources));
  }

  scfa::RType* ResolveIResourcesType()
  {
    return scfa::CachedLookup(moho::IResources::sType, typeid(moho::IResources));
  }

  // ResolveRD3DTextureResourceType and ResolveID3DTextureSheetType are defined in
  // moho/render/d3d/RD3DTextureResourceTypeInfo.cpp (render device, client side).

  void AddBase(
    scfa::RType* const ownerType,
    scfa::RType* const baseType
  )
  {
    if (ownerType == nullptr || baseType == nullptr) {
      return;
    }

    scfa::AddReflectedBaseType(ownerType, baseType);
  }

} // namespace moho::resource_reflection
