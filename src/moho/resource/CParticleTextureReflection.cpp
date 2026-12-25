// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#include "moho/resource/CParticleTextureReflection.h"

#include <cstddef>
#include <cstdint>
#include <typeinfo>

#include "scfa/core/utils/Global.h"
#include "moho/resource/CParticleTexture.h"
#include "moho/resource/ResourceReflectionHelpers.h"

namespace
{
  [[nodiscard]] scfa::RType* ResolveCParticleTextureType()
  {
    return moho::resource_reflection::ResolveCParticleTextureType();
  }
} // namespace

/**
 * Builds one typed reflection reference for a `CParticleTexture*` lane,
 * resolving derived runtime type + base adjustment when needed.
 */
scfa::RRef* scfa::RRef_CParticleTexture(
  scfa::RRef* const outRef,
  moho::CParticleTexture* const value
)
{
  if (outRef == nullptr) {
    return nullptr;
  }

  scfa::RType* const staticType = ResolveCParticleTextureType();
  outRef->mType = staticType;
  outRef->mObj = value;
  if (value == nullptr || staticType == nullptr) {
    return outRef;
  }

  const std::type_info& dynamicTypeInfo = typeid(*value);
  if (dynamicTypeInfo == typeid(moho::CParticleTexture)) {
    return outRef;
  }

  scfa::RType* const dynamicType = scfa::LookupRType(dynamicTypeInfo);
  if (dynamicType == nullptr) {
    return outRef;
  }

  std::int32_t baseOffset = 0;
  const bool isDerived = dynamicType->IsDerivedFrom(staticType, &baseOffset);
  SCFA_ASSERT(isDerived);
  if (!isDerived) {
    return outRef;
  }

  outRef->mType = dynamicType;
  outRef->mObj = scfa::CompleteObject(value, baseOffset);
  return outRef;
}
