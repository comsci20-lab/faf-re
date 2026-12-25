// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#include "moho/entity/CollisionBeamEntity.h"

#include <cstdlib>
#include <new>
#include <typeinfo>
#include "scfa/core/reflection/StaticInitPhase.h"

namespace
{
  using TypeInfo = moho::CollisionBeamEntityTypeInfo;

  [[nodiscard]] TypeInfo& GetCollisionBeamEntityTypeInfo() noexcept
  {
    static TypeInfo sInstance;
    return sInstance;
  }
} // namespace

namespace moho
{
  CollisionBeamEntityTypeInfo::CollisionBeamEntityTypeInfo()
    : scfa::RType()
  {
    scfa::PreRegisterRType(typeid(CollisionBeamEntity), this);
  }

  CollisionBeamEntityTypeInfo::~CollisionBeamEntityTypeInfo() = default;

  const char* CollisionBeamEntityTypeInfo::GetName() const
  {
    return "CollisionBeamEntity";
  }

  void CollisionBeamEntityTypeInfo::Init()
  {
    size_ = sizeof(CollisionBeamEntity);
    AddBase_Entity(this);
    scfa::RType::Init();
    Finish();
  }

  /**
   * Registers `Entity` as a zero-offset base of the collision-beam entity type. The lookup populates `Entity::sType` on
   * first use - that static is the cache the rest of the `Entity` reflection paths read.
   */
  void CollisionBeamEntityTypeInfo::AddBase_Entity(
    scfa::RType* const typeInfo
  )
  {
    scfa::AddReflectedBaseViaSlot<Entity>(typeInfo);
  }

  void register_CollisionBeamEntityTypeInfo()
  {
    (void)GetCollisionBeamEntityTypeInfo();
  }
} // namespace moho

namespace
{
  struct CollisionBeamEntityTypeInfoBootstrap
  {
    CollisionBeamEntityTypeInfoBootstrap()
    {
      (void)moho::register_CollisionBeamEntityTypeInfo();
    }
  };

  [[maybe_unused]] CollisionBeamEntityTypeInfoBootstrap gCollisionBeamEntityTypeInfoBootstrap;
} // namespace

// Phase-1 pre-registration: run these descriptor registrations ahead of
// every consumer that calls scfa::LookupRType. See StaticInitPhase.h.
SCFA_PREREGISTER_INIT(
  register_CollisionBeamEntityTypeInfo_1d0c25,
  moho::register_CollisionBeamEntityTypeInfo
)
