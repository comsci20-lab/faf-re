// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#include "moho/unit/core/UnitSetTypeInfo.h"

#include <cstdlib>
#include <new>
#include <typeinfo>

#include "moho/entity/Entity.h"

#include "scfa/core/reflection/StaticInitPhase.h"
#include "scfa/core/reflection/Reflection.h"

namespace
{
  using TypeInfo = moho::UnitSetTypeInfo;

  [[nodiscard]] TypeInfo& AcquireUnitSetTypeInfo()
  {
    static TypeInfo sInstance;
    return sInstance;
  }
} // namespace

namespace moho
{
  UnitSetTypeInfo::UnitSetTypeInfo()
    : scfa::RType()
  {
    scfa::PreRegisterRType(typeid(EntitySetTemplate<Unit>), this);
  }

  /**
   * Clears reflected base/field vector lanes for one `UnitSetTypeInfo`
   * instance while preserving outer storage ownership.
   */
  void DestroyUnitSetTypeInfoBody(
    UnitSetTypeInfo* const typeInfo
  ) noexcept
  {
    scfa::ClearTypeLists(typeInfo);
  }

  UnitSetTypeInfo::~UnitSetTypeInfo()
  {
    DestroyUnitSetTypeInfoBody(this);
  }

  const char* UnitSetTypeInfo::GetName() const
  {
    return "UnitSet";
  }

  /**
   * Resolves `EntitySetBase` RTTI and appends it as base type with zero offset.
   */
  void UnitSetTypeInfo::AddBase_EntitySetBaseVariant2(
    scfa::RType* const typeInfo
  )
  {
    scfa::RType* baseType = EntitySetBase::sType;
    if (!baseType) {
      baseType = scfa::LookupRType(typeid(EntitySetBase));
      EntitySetBase::sType = baseType;
    }

    SCFA_ASSERT(typeInfo != nullptr);
    SCFA_ASSERT(baseType != nullptr);
    if (!typeInfo || !baseType) {
      return;
    }

    scfa::AddReflectedBaseType(typeInfo, baseType);
  }

  void UnitSetTypeInfo::Init()
  {
    size_ = sizeof(EntitySetTemplate<Unit>);
    scfa::RType::Init();
    AddBase_EntitySetBaseVariant2(this);
    Finish();
  }

  void register_UnitSetTypeInfo()
  {
    (void)AcquireUnitSetTypeInfo();
  }
} // namespace moho

namespace
{
  struct UnitSetTypeInfoBootstrap
  {
    UnitSetTypeInfoBootstrap()
    {
      (void)moho::register_UnitSetTypeInfo();
    }
  };

  UnitSetTypeInfoBootstrap gUnitSetTypeInfoBootstrap;
} // namespace

// Phase-1 pre-registration: run these descriptor registrations ahead of
// every consumer that calls scfa::LookupRType. See StaticInitPhase.h.
SCFA_PREREGISTER_INIT(
  register_UnitSetTypeInfo_a8678e,
  moho::register_UnitSetTypeInfo
)

namespace moho
{
  /**
   * `scfa::SerSaveLoadHelper<EntitySetTemplate<Unit>>`.
   */
  struct UnitSetSerializer : scfa::SerSaveLoadHelper<EntitySetTemplate<Unit>>
  {};
} // namespace moho

namespace
{
  moho::UnitSetSerializer gUnitSetSerializer;
} // namespace
