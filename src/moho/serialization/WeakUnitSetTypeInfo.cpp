// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#include "moho/serialization/WeakUnitSetTypeInfo.h"

#include <cstdlib>
#include <new>
#include <typeinfo>

#include "moho/entity/Entity.h"

#include "scfa/core/reflection/StaticInitPhase.h"
#include "scfa/core/reflection/Reflection.h"

namespace
{
  using TypeInfo = moho::WeakUnitSetTypeInfo;

  [[nodiscard]] TypeInfo& AcquireWeakUnitSetTypeInfo()
  {
    static TypeInfo sInstance;
    return sInstance;
  }
} // namespace

namespace moho
{
  WeakUnitSetTypeInfo::WeakUnitSetTypeInfo()
    : scfa::RType()
  {
    scfa::PreRegisterRType(typeid(WeakEntitySetTemplate<Unit>), this);
  }

  /**
   * Clears reflected base/field vector lanes for one `WeakUnitSetTypeInfo`
   * instance while preserving outer storage ownership.
   */
  void DestroyWeakUnitSetTypeInfoBody(
    WeakUnitSetTypeInfo* const typeInfo
  ) noexcept
  {
    scfa::ClearTypeLists(typeInfo);
  }

  WeakUnitSetTypeInfo::~WeakUnitSetTypeInfo()
  {
    DestroyWeakUnitSetTypeInfoBody(this);
  }

  const char* WeakUnitSetTypeInfo::GetName() const
  {
    return "WeakUnitSet";
  }

  /**
   * Resolves `EntitySetTemplate<Unit>` RTTI and appends it as base type.
   */
  void WeakUnitSetTypeInfo::AddBase_UnitSet(
    scfa::RType* const typeInfo
  )
  {
    scfa::RType* baseType = EntitySetTemplate<Unit>::sType;
    if (!baseType) {
      baseType = scfa::LookupRType(typeid(EntitySetTemplate<Unit>));
      EntitySetTemplate<Unit>::sType = baseType;
    }

    SCFA_ASSERT(typeInfo != nullptr);
    SCFA_ASSERT(baseType != nullptr);
    if (!typeInfo || !baseType) {
      return;
    }

    scfa::AddReflectedBaseType(typeInfo, baseType);
  }

  void WeakUnitSetTypeInfo::Init()
  {
    size_ = sizeof(WeakEntitySetTemplate<Unit>);
    scfa::RType::Init();
    AddBase_UnitSet(this);
    Finish();
  }

  void register_WeakUnitSetTypeInfo()
  {
    (void)AcquireWeakUnitSetTypeInfo();
  }
} // namespace moho

namespace
{
  struct WeakUnitSetTypeInfoBootstrap
  {
    WeakUnitSetTypeInfoBootstrap()
    {
      (void)moho::register_WeakUnitSetTypeInfo();
    }
  };

  WeakUnitSetTypeInfoBootstrap gWeakUnitSetTypeInfoBootstrap;
} // namespace

// Phase-1 pre-registration: run these descriptor registrations ahead of
// every consumer that calls scfa::LookupRType. See StaticInitPhase.h.
SCFA_PREREGISTER_INIT(
  register_WeakUnitSetTypeInfo_72e330,
  moho::register_WeakUnitSetTypeInfo
)

namespace moho
{
  /**
   * `scfa::SerSaveLoadHelper<WeakEntitySetTemplate<Unit>>`.
   */
  struct WeakUnitSetSerializer : scfa::SerSaveLoadHelper<WeakEntitySetTemplate<Unit>>
  {};
} // namespace moho

namespace
{
  moho::WeakUnitSetSerializer gWeakUnitSetSerializer;
} // namespace
