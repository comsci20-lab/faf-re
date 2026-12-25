// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#include "moho/entity/MotorSinkAway.h"
#include "scfa/core/reflection/Reflection.h"

#include <cstdint>
#include <new>
#include <string>
#include <typeinfo>

#include "scfa/core/utils/Global.h"
#include "moho/entity/Entity.h"
#include "moho/render/camera/VTransform.h"
#include "moho/lua/CScrLuaObjectFactory.h"
#include "moho/misc/StatItem.h"
#include "moho/misc/Stats.h"
#include "scfa/core/reflection/StaticInitPhase.h"
#include "scfa/core/containers/ArchiveSerialization.h"

namespace
{
  moho::MotorSinkAwaySerializer gMotorSinkAwaySerializer;
  [[maybe_unused]] std::int32_t gRecoveredCScrLuaMetatableFactoryMotorSinkAwayIndex = 0;

  /**
   * Resolves and caches RTTI for one `MotorSinkAway` lane.
   */
  [[nodiscard]] scfa::RType* CachedMotorSinkAwayType()
  {
    if (!moho::MotorSinkAway::sType) {
      moho::MotorSinkAway::sType = scfa::LookupRType(typeid(moho::MotorSinkAway));
    }

    SCFA_ASSERT(moho::MotorSinkAway::sType != nullptr);
    return moho::MotorSinkAway::sType;
  }

  [[nodiscard]] scfa::RType* CachedMotorType()
  {
    if (!moho::Motor::sType) {
      moho::Motor::sType = scfa::LookupRType(typeid(moho::Motor));
    }

    SCFA_ASSERT(moho::Motor::sType != nullptr);
    return moho::Motor::sType;
  }

  [[nodiscard]] scfa::RType* CachedCScriptObjectType()
  {
    if (!moho::CScriptObject::sType) {
      moho::CScriptObject::sType = scfa::LookupRType(typeid(moho::CScriptObject));
    }

    SCFA_ASSERT(moho::CScriptObject::sType != nullptr);
    return moho::CScriptObject::sType;
  }

  [[nodiscard]] LuaPlus::LuaObject GetMotorSinkAwayLuaFactoryObject(
    LuaPlus::LuaState* const state
  )
  {
    return moho::CScrLuaMetatableFactory<moho::MotorSinkAway>::Instance().Get(state);
  }

} // namespace

namespace moho
{
  scfa::RType* MotorSinkAway::sType = nullptr;
  CScrLuaMetatableFactory<MotorSinkAway> CScrLuaMetatableFactory<MotorSinkAway>::sInstance{};

  CScrLuaMetatableFactory<MotorSinkAway>& CScrLuaMetatableFactory<MotorSinkAway>::Instance()
  {
    return sInstance;
  }

  LuaPlus::LuaObject CScrLuaMetatableFactory<MotorSinkAway>::Create(
    LuaPlus::LuaState* const state
  )
  {
    return SCR_CreateSimpleMetatable(state);
  }

  MotorSinkAway::MotorSinkAway()
    : Motor()
    , CScriptObject()
    , mSinkDeltaY(0.0f)
  {}

  MotorSinkAway::MotorSinkAway(
    LuaPlus::LuaState* const state,
    const float sinkDeltaY
  )
    : Motor()
    , CScriptObject(
        GetMotorSinkAwayLuaFactoryObject(state),
        LuaPlus::LuaObject{},
        LuaPlus::LuaObject{},
        LuaPlus::LuaObject{}
      )
    , mSinkDeltaY(sinkDeltaY)
  {}

  MotorSinkAway::~MotorSinkAway() {}

  scfa::RType* MotorSinkAway::GetClass() const
  {
    return CachedMotorSinkAwayType();
  }

  scfa::RRef MotorSinkAway::GetDerivedObjectRef()
  {
    return scfa::MakeSelfRef(this);
  }

  /**
   * Sinks the entity by nudging its current transform down `mSinkDeltaY * 0.1` along Y each tick, preserving
   * orientation and X/Z.
   */
  void MotorSinkAway::Update(
    Entity* const entity
  )
  {
    VTransform tran = entity->GetCurrentTransform();
    tran.pos_.y = (mSinkDeltaY * 0.1f) + tran.pos_.y;
    entity->SetPendingTransform(tran, 1.0f);
  }

  MotorSinkAwayTypeInfo::MotorSinkAwayTypeInfo()
    : scfa::RType()
  {
    scfa::PreRegisterRType(typeid(MotorSinkAway), this);
  }

  /**
   * Clears reflected base/field vector lanes for one `MotorSinkAwayTypeInfo`
   * instance while preserving outer storage ownership.
   */
  void DestroyMotorSinkAwayTypeInfoBody(
    MotorSinkAwayTypeInfo* const typeInfo
  ) noexcept
  {
    scfa::ClearTypeLists(typeInfo);
  }

  MotorSinkAwayTypeInfo::~MotorSinkAwayTypeInfo()
  {
    DestroyMotorSinkAwayTypeInfoBody(this);
  }

  const char* MotorSinkAwayTypeInfo::GetName() const
  {
    return "MotorSinkAway";
  }

  void MotorSinkAwayTypeInfo::AddBase_CScriptObject(
    scfa::RType* const typeInfo
  )
  {
    scfa::RType* const baseType = CachedCScriptObjectType();
    scfa::AddReflectedBaseType(typeInfo, baseType, scfa::BaseSubobjectOffset<MotorSinkAway, CScriptObject>());
  }

  void MotorSinkAwayTypeInfo::AddBase_Motor(
    scfa::RType* const typeInfo
  )
  {
    scfa::RType* const baseType = CachedMotorType();
    scfa::AddReflectedBaseType(typeInfo, baseType);
  }

  void MotorSinkAwayTypeInfo::Init()
  {
    size_ = sizeof(MotorSinkAway);
    AddBase_CScriptObject(this);
    scfa::RType::Init();
    AddBase_Motor(this);
    Finish();
  }

  void MotorSinkAway::MemberDeserialize(
    scfa::ReadArchive* const archive
  )
  {
    if (!archive) {
      return;
    }

    const scfa::RRef nullOwner{};
    archive->Read(CachedMotorType(), static_cast<moho::Motor*>(this), nullOwner);
    archive->Read(CachedCScriptObjectType(), static_cast<moho::CScriptObject*>(this), nullOwner);
    archive->ReadFloat(&mSinkDeltaY);
  }

  void MotorSinkAway::MemberSerialize(
    scfa::WriteArchive* const archive
  ) const
  {
    if (!archive) {
      return;
    }

    const scfa::RRef nullOwner{};
    archive->Write(CachedMotorType(), static_cast<const moho::Motor*>(this), nullOwner);
    archive->Write(CachedCScriptObjectType(), static_cast<const moho::CScriptObject*>(this), nullOwner);
    archive->WriteFloat(mSinkDeltaY);
  }

  void register_MotorSinkAwayTypeInfo()
  {
    static MotorSinkAwayTypeInfo sInstance;
    (void)sInstance;
  }

  /**
   * Forces this translation unit's global `MotorSinkAwaySerializer` instance to link into the reflection bootstrap
   * sequence.
   */
  int register_MotorSinkAwaySerializer()
  {
    (void)gMotorSinkAwaySerializer;
    return 0;
  }

  int register_CScrLuaMetatableFactory_MotorSinkAway_Index()
  {
    const int index = CScrLuaObjectFactory::AllocateFactoryObjectIndex();
    CScrLuaMetatableFactory<MotorSinkAway>::Instance().SetFactoryObjectIndexForRecovery(index);
    gRecoveredCScrLuaMetatableFactoryMotorSinkAwayIndex = index;
    return index;
  }
} // namespace moho

namespace scfa
{
  /**
   * Builds one typed reflection reference for `moho::MotorSinkAway*`. On the exact-type fast path returns
   * `{value, sType}`; for a derived object it resolves the most-derived RType, asserts derivation.
   */
  scfa::RRef* RRef_MotorSinkAway(
    scfa::RRef* const out,
    moho::MotorSinkAway* const value
  )
  {
    return scfa::WriteDerivedRef(out, value, &CachedMotorSinkAwayType);
  }
} // namespace scfa

namespace
{
  struct MotorSinkAwayBootstrap
  {
    MotorSinkAwayBootstrap()
    {
      moho::register_MotorSinkAwayTypeInfo();
      (void)moho::register_MotorSinkAwaySerializer();
      (void)moho::register_CScrLuaMetatableFactory_MotorSinkAway_Index();
    }
  };

  [[maybe_unused]] MotorSinkAwayBootstrap gMotorSinkAwayBootstrap;
} // namespace

// Phase-1 pre-registration: run these descriptor registrations ahead of
// every consumer that calls scfa::LookupRType. See StaticInitPhase.h.
SCFA_PREREGISTER_INIT(
  register_MotorSinkAwayTypeInfo_905beb,
  moho::register_MotorSinkAwayTypeInfo
)

namespace moho
{
  void MotorSinkAway::MemberConstruct(
    scfa::ReadArchive&,
    const int,
    const scfa::RRef&,
    scfa::SerConstructResult& result
  )
  {
    result.SetUnowned(scfa::MakeRRef(new MotorSinkAway()), 0u);
  }

  struct MotorSinkAwayConstruct : scfa::SerConstructHelper<MotorSinkAway>
  {};
} // namespace moho

namespace
{
  moho::MotorSinkAwayConstruct gMotorSinkAwayConstruct;
} // namespace
