// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#include "RUnitBlueprintTypeInfo.h"

#include <cstdlib>
#include <new>
#include <typeinfo>

#include "legacy/containers/Vector.h"
#include "moho/entity/REntityBlueprint.h"
#include "moho/resource/blueprints/RUnitBlueprint.h"
#include "moho/resource/blueprints/RUnitBlueprintWeaponVectorReflection.h"
#include "scfa/core/reflection/StaticInitPhase.h"

namespace
{
  using TypeInfo = moho::RUnitBlueprintTypeInfo;

  [[nodiscard]] TypeInfo& AcquireRUnitBlueprintTypeInfo()
  {
    static TypeInfo sInstance;
    return sInstance;
  }

  /**
   * Constructs and preregisters startup reflection RTTI for
   * `fa::vector<moho::RUnitBlueprintWeapon>`.
   */
  [[nodiscard]] scfa::RType* preregister_VectorRUnitBlueprintWeaponTypeStartup()
  {
    return moho::preregister_VectorRUnitBlueprintWeaponType();
  }

  struct RUnitBlueprintTypeInfoBootstrap
  {
    RUnitBlueprintTypeInfoBootstrap()
    {
      (void)preregister_VectorRUnitBlueprintWeaponTypeStartup();
      moho::register_RUnitBlueprintTypeInfo();
    }
  };

  RUnitBlueprintTypeInfoBootstrap gRUnitBlueprintTypeInfoBootstrap;
} // namespace

namespace moho
{
  RUnitBlueprintTypeInfo::RUnitBlueprintTypeInfo()
    : scfa::RType()
  {
    scfa::PreRegisterRType(typeid(RUnitBlueprint), this);
  }

  RUnitBlueprintTypeInfo::~RUnitBlueprintTypeInfo() = default;

  const char* RUnitBlueprintTypeInfo::GetName() const
  {
    return "RUnitBlueprint";
  }

  /**
   * Adds `REntityBlueprint` as the reflected base class lane.
   */
  void RUnitBlueprintTypeInfo::AddBaseREntityBlueprint(
    scfa::RType* const typeInfo
  )
  {
    scfa::AddReflectedBase<moho::REntityBlueprint>(typeInfo);
  }

  /**
   * Registers unit-blueprint section field descriptors and descriptions.
   */
  void RUnitBlueprintTypeInfo::AddFields(
    scfa::RType* const typeInfo
  )
  {
    scfa::RField* const generalField =
      typeInfo->AddField<moho::RUnitBlueprintGeneral>("General", offsetof(RUnitBlueprint, General));
    generalField->mFlags = 3;
    generalField->mDesc = "General information for the unit";

    scfa::RField* const displayField =
      typeInfo->AddField<moho::RUnitBlueprintDisplay>("Display", offsetof(RUnitBlueprint, Display));
    displayField->mFlags = 3;
    displayField->mDesc = "Display information for the unit";

    scfa::RField* const physicsField =
      typeInfo->AddField<moho::RUnitBlueprintPhysics>("Physics", offsetof(RUnitBlueprint, Physics));
    physicsField->mFlags = 3;
    physicsField->mDesc = "Physics information for the unit";

    scfa::RField* const airField = typeInfo->AddField<moho::RUnitBlueprintAir>("Air", offsetof(RUnitBlueprint, Air));
    airField->mFlags = 3;
    airField->mDesc = "Air control information for the unit";

    scfa::RField* const transportField =
      typeInfo->AddField<moho::RUnitBlueprintTransport>("Transport", offsetof(RUnitBlueprint, Transport));
    transportField->mFlags = 3;
    transportField->mDesc = "Transport related information for the unit";

    scfa::RField* const defenseField =
      typeInfo->AddField<moho::RUnitBlueprintDefense>("Defense", offsetof(RUnitBlueprint, Defense));
    defenseField->mFlags = 3;
    defenseField->mDesc = "Defense information for the unit";

    scfa::RField* const aiField = typeInfo->AddField<moho::RUnitBlueprintAI>("AI", offsetof(RUnitBlueprint, AI));
    aiField->mFlags = 3;
    aiField->mDesc = "AI information for the unit";

    scfa::RField* const intelField =
      typeInfo->AddField<moho::RUnitBlueprintIntel>("Intel", offsetof(RUnitBlueprint, Intel));
    intelField->mFlags = 3;
    intelField->mDesc = "Intel information for the unit";

    scfa::RField* const weaponField =
      typeInfo->AddField<fa::vector<moho::RUnitBlueprintWeapon>>("Weapons", offsetof(RUnitBlueprint, Weapons));
    weaponField->mName = "Weapon";
    weaponField->mFlags = 3;
    weaponField->mDesc = "Weapon information for the unit";

    scfa::RField* const economyField =
      typeInfo->AddField<moho::RUnitBlueprintEconomy>("Economy", offsetof(RUnitBlueprint, Economy));
    economyField->mFlags = 3;
    economyField->mDesc = "Economy information for the unit";
  }

  /**
   * Sets `RUnitBlueprint` size, registers `REntityBlueprint` base metadata,
   * and publishes unit-blueprint section fields.
   */
  void RUnitBlueprintTypeInfo::Init()
  {
    size_ = sizeof(RUnitBlueprint);
    AddBaseREntityBlueprint(this);
    scfa::RType::Init();
    AddFields(this);
    Finish();
  }

  void register_RUnitBlueprintTypeInfo()
  {
    (void)AcquireRUnitBlueprintTypeInfo();
  }
} // namespace moho

// Phase-1 pre-registration: run these descriptor registrations ahead of
// every consumer that calls scfa::LookupRType. See StaticInitPhase.h.
SCFA_PREREGISTER_INIT(
  register_RUnitBlueprintTypeInfo_79d1ea,
  moho::register_RUnitBlueprintTypeInfo
)
