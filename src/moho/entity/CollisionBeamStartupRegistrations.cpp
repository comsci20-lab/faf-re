// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#include "moho/entity/CollisionBeamStartupRegistrations.h"
#include "legacy/math/X87Math.h"

#include <cmath>
#include <cstdint>
#include <typeinfo>

#include "scfa/core/containers/String.h"
#include "moho/console/CConCommand.h"
#include "moho/unit/tasks/CAcquireTargetTask.h"
#include "scfa/core/reflection/StaticInitPhase.h"

namespace scfa
{
  void LoadAndBroadcastManyToOneListenerECollisionBeamEvent(
    scfa::ReadArchive* archive,
    void* objectPtr,
    int version,
    scfa::RRef* ownerRef
  );

  void SaveUnownedRawPointerFromManyToOneListener_ECollisionBeamEventIntrusiveHeadLane1(
    scfa::WriteArchive* archive,
    void* objectPtr,
    int version,
    scfa::RRef* ownerRef
  );
} // namespace scfa

namespace moho
{
  bool dbg_CollisionBeam = false;

  [[maybe_unused]] float gCollisionBeamConeCosine = 0.0f;
  [[maybe_unused]] float gCollisionBeamConeAxisScaleX = 0.0f;
  [[maybe_unused]] float gCollisionBeamConeSine = 0.0f;
  [[maybe_unused]] float gCollisionBeamConeAxisScaleY = 0.0f;

  // `ManyToOneBroadcaster_ECollisionBeamEvent::sType` and its listener twin are
  // `inline static` on the templates in moho/misc/ManyToOneBroadcaster.h now;
  // this file only registers and clears them.
} // namespace moho

namespace
{

  class RManyToOneBroadcasterCollisionBeamEventTypeInfo final : public scfa::RType
  {
  public:
    /**
     * Builds `ManyToOneBroadcaster<ECollisionBeamEvent>` once and returns it.
     */
    [[nodiscard]] const char* GetName() const override
    {
      static const fa::string sName =
        scfa::STR_Printf("ManyToOneBroadcaster<%s>", scfa::RTypeOf<moho::ECollisionBeamEvent>()->GetName());
      return sName.c_str();
    }

    /**
     * Binds serializer load/save callback lanes and version metadata for `ManyToOneBroadcaster<ECollisionBeamEvent>`
     * reflection: `size_ = 8`, `version_ = 1`.
     */
    void Init() override
    {
      size_ = sizeof(moho::ManyToOneBroadcaster_ECollisionBeamEvent);
      version_ = 1;
      serLoadFunc_ = &scfa::LoadAndBroadcastManyToOneListenerECollisionBeamEvent;
      serSaveFunc_ = &scfa::SaveUnownedRawPointerFromManyToOneListener_ECollisionBeamEventIntrusiveHeadLane1;
    }
  };

  class RManyToOneListenerCollisionBeamEventTypeInfo final : public scfa::RType
  {
  public:
    /**
     * Builds `ManyToOneListener<ECollisionBeamEvent>` once and returns it.
     */
    [[nodiscard]] const char* GetName() const override
    {
      static const fa::string sName =
        scfa::STR_Printf("ManyToOneListener<%s>", scfa::RTypeOf<moho::ECollisionBeamEvent>()->GetName());
      return sName.c_str();
    }

    void Init() override
    {
      size_ = sizeof(moho::ManyToOneListener_ECollisionBeamEvent);
      scfa::RType::Init();
      Finish();
    }
  };

  [[nodiscard]] scfa::REnumType* ConstructECollisionBeamEventTypeInfo()
  {
    static moho::ECollisionBeamEventTypeInfo sInstance;
    scfa::PreRegisterRType(typeid(moho::ECollisionBeamEvent), &sInstance);
    return &sInstance;
  }

  /**
   * Constructs/preregisters startup RTTI for
   * `ManyToOneBroadcaster<ECollisionBeamEvent>` and updates the lane `sType`.
   */
  [[nodiscard]] scfa::RType* ConstructManyToOneBroadcasterCollisionBeamEventTypeInfo()
  {
    static RManyToOneBroadcasterCollisionBeamEventTypeInfo sInstance;
    scfa::PreRegisterRType(typeid(moho::ManyToOneBroadcaster_ECollisionBeamEvent), &sInstance);
    moho::ManyToOneBroadcaster_ECollisionBeamEvent::sType = &sInstance;
    return &sInstance;
  }

  /**
   * Constructs/preregisters startup RTTI for
   * `ManyToOneListener<ECollisionBeamEvent>` and updates the lane `sType`.
   */
  [[nodiscard]] scfa::RType* ConstructManyToOneListenerCollisionBeamEventTypeInfo()
  {
    static RManyToOneListenerCollisionBeamEventTypeInfo sInstance;
    scfa::PreRegisterRType(typeid(moho::ManyToOneListener_ECollisionBeamEvent), &sInstance);
    moho::ManyToOneListener_ECollisionBeamEvent::sType = &sInstance;
    return &sInstance;
  }

  moho::TConVar<bool>
    gTConVar_dbg_CollisionBeam("dbg_CollisionBeam", "Draw collision beam debug stuff.", &moho::dbg_CollisionBeam);

} // namespace

namespace moho
{
  void initialize_CollisionBeamTrigConstants()
  {
    constexpr float kCollisionBeamConeHalfAngleRadians = 0.39269909f;
    const float sinValue = fa::sinf(kCollisionBeamConeHalfAngleRadians);
    gCollisionBeamConeCosine = fa::cosf(kCollisionBeamConeHalfAngleRadians);
    gCollisionBeamConeSine = sinValue;

    // Preserve original lane (`sinValue * 0.0f`) including signed-zero behavior.
    const float axisScale = sinValue * 0.0f;
    gCollisionBeamConeAxisScaleX = axisScale;
    gCollisionBeamConeAxisScaleY = axisScale;
  }

  ECollisionBeamEventTypeInfo::ECollisionBeamEventTypeInfo()
    : scfa::REnumType()
  {
    scfa::PreRegisterRType(typeid(ECollisionBeamEvent), this);
  }

  ECollisionBeamEventTypeInfo::~ECollisionBeamEventTypeInfo() = default;

  const char* ECollisionBeamEventTypeInfo::GetName() const
  {
    return "ECollisionBeamEvent";
  }

  void ECollisionBeamEventTypeInfo::Init()
  {
    size_ = sizeof(ECollisionBeamEvent);
    scfa::RType::Init();
    AddEnums(this);
    Finish();
  }

  void ECollisionBeamEventTypeInfo::AddEnums(
    scfa::REnumType* const typeInfo
  )
  {
    if (typeInfo == nullptr) {
      return;
    }

    typeInfo->mPrefix = "COLLISIONBEAMEVENT_";
    typeInfo->AddEnum(typeInfo->StripPrefix("COLLISIONBEAMEVENT_HitTarget"), CollisionBeamEvent_HitTarget);
    typeInfo->AddEnum(typeInfo->StripPrefix("COLLISIONBEAMEVENT_MissTarget"), CollisionBeamEvent_MissTarget);
    typeInfo->AddEnum(typeInfo->StripPrefix("COLLISIONBEAMEVENT_Irrelavent"), CollisionBeamEvent_Irrelavent);
  }

  void register_ECollisionBeamEventTypeInfo()
  {
    (void)ConstructECollisionBeamEventTypeInfo();
  }

  void register_ManyToOneBroadcaster_ECollisionBeamEvent_TypeInfo()
  {
    (void)ConstructManyToOneBroadcasterCollisionBeamEventTypeInfo();
  }

  void register_ManyToOneListener_ECollisionBeamEvent_TypeInfo()
  {
    (void)ConstructManyToOneListenerCollisionBeamEventTypeInfo();
  }
} // namespace moho

namespace scfa
{
  /**
   * The `serLoadFunc_` lane `RManyToOneBroadcasterCollisionBeamEventTypeInfo::Init` binds. Reads the archive's
   * tracked pointer back as a `ManyToOneListener<ECollisionBeamEvent>` and hands it to the broadcaster.
   */
  void LoadAndBroadcastManyToOneListenerECollisionBeamEvent(
    ReadArchive* const archive,
    void* objectPtr,
    const int version,
    RRef* const ownerRef
  )
  {
    auto* const broadcaster = static_cast<moho::ManyToOneBroadcaster<moho::ECollisionBeamEvent>*>(objectPtr);
    (void)version;

    moho::ManyToOneListener<moho::ECollisionBeamEvent>* listener = nullptr;
    (void)archive->ReadPointer(&listener, ownerRef);
    broadcaster->SetListener(listener);
  }
} // namespace scfa

namespace
{
  struct CollisionBeamStartupRegistrationsBootstrap
  {
    CollisionBeamStartupRegistrationsBootstrap()
    {
      moho::initialize_CollisionBeamTrigConstants();
      (void)moho::register_ECollisionBeamEventTypeInfo();
      (void)moho::register_ManyToOneBroadcaster_ECollisionBeamEvent_TypeInfo();
      (void)moho::register_ManyToOneListener_ECollisionBeamEvent_TypeInfo();
    }
  };

  [[maybe_unused]] CollisionBeamStartupRegistrationsBootstrap gCollisionBeamStartupRegistrationsBootstrap;
} // namespace

// Phase-1 pre-registration: run these descriptor registrations ahead of
// every consumer that calls scfa::LookupRType. See StaticInitPhase.h.
SCFA_PREREGISTER_INIT(
  register_ECollisionBeamEventTypeInfo_f04c7b,
  moho::register_ECollisionBeamEventTypeInfo
)
SCFA_PREREGISTER_INIT(
  register_ManyToOneBroadcaster_ECollisionBeamEvent_TypeInfo_f04c7b,
  moho::register_ManyToOneBroadcaster_ECollisionBeamEvent_TypeInfo
)
SCFA_PREREGISTER_INIT(
  register_ManyToOneListener_ECollisionBeamEvent_TypeInfo_f04c7b,
  moho::register_ManyToOneListener_ECollisionBeamEvent_TypeInfo
)

SCFA_PREREGISTER_INIT(
  ConstructECollisionBeamEventTypeInfo_f04c7b,
  ConstructECollisionBeamEventTypeInfo
)
SCFA_PREREGISTER_INIT(
  ConstructManyToOneBroadcasterCollisionBeamEventTypeInfo_f04c7b,
  ConstructManyToOneBroadcasterCollisionBeamEventTypeInfo
)
SCFA_PREREGISTER_INIT(
  ConstructManyToOneListenerCollisionBeamEventTypeInfo_f04c7b,
  ConstructManyToOneListenerCollisionBeamEventTypeInfo
)
