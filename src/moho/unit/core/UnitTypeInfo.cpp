// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#include "moho/unit/core/UnitTypeInfo.h"

#include <typeinfo>

#include "moho/entity/Entity.h"
#include "moho/unit/core/IUnit.h"
#include "moho/unit/core/Unit.h"
#include "scfa/core/reflection/StaticInitPhase.h"

namespace
{
  using TypeInfo = moho::UnitTypeInfo;

  scfa::RType* gEntityType = nullptr;
  scfa::RType* gIUnitType = nullptr;

  void ResetTypeInfoVectors(
    TypeInfo& typeInfo
  ) noexcept
  {
    typeInfo.fields_ = fa::vector<scfa::RField>{};
    typeInfo.bases_ = fa::vector<scfa::RField>{};
  }

  [[nodiscard]] TypeInfo& AcquireUnitTypeInfo()
  {
    static TypeInfo sInstance;
    return sInstance;
  }

  struct UnitTypeInfoBootstrap
  {
    UnitTypeInfoBootstrap()
    {
      (void)moho::register_UnitTypeInfo();
    }
  };

  [[maybe_unused]] UnitTypeInfoBootstrap gUnitTypeInfoBootstrap;
} // namespace

namespace moho
{
  /**
   * Preregisters RTTI metadata for `Unit` and prepares the reflected type
   * descriptor for later startup initialization.
   */
  UnitTypeInfo::UnitTypeInfo()
    : scfa::RType()
  {
    scfa::PreRegisterRType(typeid(Unit), this);
  }

  /**
   * Releases reflected base/field vectors for this descriptor.
   */
  UnitTypeInfo::~UnitTypeInfo()
  {
    ResetTypeInfoVectors(*this);
  }

  /**
   * Returns the reflected type name for `Unit`.
   */
  const char* UnitTypeInfo::GetName() const
  {
    return "Unit";
  }

  /**
   * Sets reflected size/version metadata, adds `Entity` and `IUnit` bases,
   * and finalizes the RTTI descriptor.
   */
  void UnitTypeInfo::Init()
  {
    size_ = sizeof(Unit);
    AddBase_Entity(this);
    scfa::RType::Init();
    Version(1);
    AddBase_IUnit(this);
    Finish();
  }

  /**
   * Adds `Entity` as a reflected base at offset `8`.
   */
  void UnitTypeInfo::AddBase_Entity(
    scfa::RType* const typeInfo
  )
  {
    scfa::RType* baseType = gEntityType;
    if (!baseType) {
      baseType = scfa::LookupRType(typeid(Entity));
      gEntityType = baseType;
    }

    scfa::AddReflectedBaseType(typeInfo, baseType, scfa::BaseSubobjectOffset<Unit, Entity>());
  }

  /**
   * Adds `IUnit` as a reflected base at offset `0`.
   */
  void UnitTypeInfo::AddBase_IUnit(
    scfa::RType* const typeInfo
  )
  {
    scfa::RType* baseType = gIUnitType;
    if (!baseType) {
      baseType = scfa::LookupRType(typeid(IUnit));
      gIUnitType = baseType;
    }

    scfa::AddReflectedBaseType(typeInfo, baseType);
  }

  /**
   * Constructs the global `UnitTypeInfo` object.
   */
  void register_UnitTypeInfo()
  {
    (void)AcquireUnitTypeInfo();
  }
} // namespace moho

// Phase-1 pre-registration: run these descriptor registrations ahead of
// every consumer that calls scfa::LookupRType. See StaticInitPhase.h.
SCFA_PREREGISTER_INIT(
  register_UnitTypeInfo_fd4ea3,
  moho::register_UnitTypeInfo
)
