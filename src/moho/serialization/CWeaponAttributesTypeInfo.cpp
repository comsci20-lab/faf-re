// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#include "moho/serialization/CWeaponAttributesTypeInfo.h"

#include <cstdlib>
#include <new>
#include <typeinfo>

#include "moho/unit/core/CWeaponAttributes.h"

#include "scfa/core/reflection/StaticInitPhase.h"

namespace
{
  using TypeInfo = moho::CWeaponAttributesTypeInfo;

  [[nodiscard]] TypeInfo& AcquireCWeaponAttributesTypeInfo()
  {
    static TypeInfo sInstance;
    return sInstance;
  }

  // The `CWeaponAttributesSerializer` consumer (a `scfa::LookupRType` caller,
  // so it must run in phase 2) now registers itself through its own plain
  // global's dynamic initializer in CWeaponAttributesSerializer.cpp; the
  // descriptor it resolves is still published from phase 1 by
  // `moho::preregister_CWeaponAttributesTypeInfo` below.
} // namespace

namespace moho
{
  void preregister_CWeaponAttributesTypeInfo()
  {
    (void)AcquireCWeaponAttributesTypeInfo();
  }

  CWeaponAttributesTypeInfo::CWeaponAttributesTypeInfo()
    : scfa::RType()
  {
    scfa::PreRegisterRType(typeid(CWeaponAttributes), this);
  }

  /**
   * Clears reflected base/field vector lanes for one `CWeaponAttributesTypeInfo` instance while preserving outer
   * storage ownership.
   */
  void DestroyCWeaponAttributesTypeInfoBody(
    CWeaponAttributesTypeInfo* const typeInfo
  ) noexcept
  {
    scfa::ClearTypeLists(typeInfo);
  }

  CWeaponAttributesTypeInfo::~CWeaponAttributesTypeInfo()
  {
    DestroyCWeaponAttributesTypeInfoBody(this);
  }

  const char* CWeaponAttributesTypeInfo::GetName() const
  {
    return "CWeaponAttributes";
  }

  void CWeaponAttributesTypeInfo::Init()
  {
    size_ = sizeof(CWeaponAttributes);
    scfa::RType::Init();
    Finish();
  }

} // namespace moho

// Phase-1 pre-registration: this descriptor was previously built by an
// ordinary namespace-scope bootstrap object, which the CRT runs in .CRT$XCU
// alongside moho::CWeaponAttributesSerializer's own dynamic initializer (see
// CWeaponAttributesSerializer.cpp) - the scfa::LookupRType consumer that
// depends on it. See StaticInitPhase.h.
SCFA_PREREGISTER_INIT(
  preregister_CWeaponAttributesTypeInfo_bd87b0,
  moho::preregister_CWeaponAttributesTypeInfo
)
