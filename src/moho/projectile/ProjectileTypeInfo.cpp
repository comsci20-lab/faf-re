// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#include "moho/projectile/ProjectileTypeInfo.h"

#include <typeinfo>

#include "moho/entity/Entity.h"
#include "moho/projectile/Projectile.h"

#include "scfa/core/reflection/StaticInitPhase.h"

namespace
{
  /**
   * Publishes `Damage` and `DamageRadius` float reflection lanes for one
   * projectile type descriptor.
   */
  scfa::RField* AddProjectileDamageFloatFields(
    scfa::RType* const typeInfo
  )
  {
    scfa::RField* const damageField = typeInfo->AddField<float>("Damage", offsetof(moho::Projectile, mDamage));
    damageField->mFlags = 1;
    damageField->mDesc = "Damage per hit (configured by weapon)";

    scfa::RField* const damageRadiusField =
      typeInfo->AddField<float>("DamageRadius", offsetof(moho::Projectile, mDamageRadius));
    damageRadiusField->mFlags = 1;
    damageRadiusField->mDesc = "Radius to inflict damage within (configured by weapon)";
    return damageRadiusField;
  }
} // namespace

namespace moho
{
  ProjectileTypeInfo::ProjectileTypeInfo()
    : scfa::RType()
  {
    scfa::PreRegisterRType(typeid(Projectile), this);
  }

  /**
   * Clears reflected base/field vector lanes for one `ProjectileTypeInfo`
   * instance while preserving outer storage ownership.
   */
  void DestroyProjectileTypeInfoBody(
    ProjectileTypeInfo* const typeInfo
  ) noexcept
  {
    scfa::ClearTypeLists(typeInfo);
  }

  ProjectileTypeInfo::~ProjectileTypeInfo()
  {
    DestroyProjectileTypeInfoBody(this);
  }

  const char* ProjectileTypeInfo::GetName() const
  {
    return "Projectile";
  }

  void ProjectileTypeInfo::Init()
  {
    size_ = sizeof(Projectile);
    AddBase_Entity(this);
    scfa::RType::Init();
    (void)AddProjectileDamageFloatFields(this);

    Finish();
  }

  void ProjectileTypeInfo::AddBase_Entity(
    scfa::RType* const typeInfo
  )
  {
    static scfa::RType* sEntityType = nullptr;
    if (!sEntityType) {
      sEntityType = scfa::LookupRType(typeid(::moho::Entity));
    }
    scfa::RType* const baseType = sEntityType;

    scfa::AddReflectedBaseType(typeInfo, baseType);
  }

  void register_ProjectileTypeInfo()
  {
    static ProjectileTypeInfo sInstance;
    (void)sInstance;
  }
} // namespace moho

namespace
{
  struct ProjectileTypeInfoBootstrap
  {
    ProjectileTypeInfoBootstrap()
    {
      moho::register_ProjectileTypeInfo();
    }
  };

  ProjectileTypeInfoBootstrap gProjectileTypeInfoBootstrap;
} // namespace

// Phase-1 pre-registration: run these descriptor registrations ahead of
// every consumer that calls scfa::LookupRType. See StaticInitPhase.h.
SCFA_PREREGISTER_INIT(
  register_ProjectileTypeInfo_71e28d,
  moho::register_ProjectileTypeInfo
)
