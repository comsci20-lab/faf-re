// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#include "moho/unit/UnitMotionEnumTypeInfo.h"

#include <typeinfo>

#include "scfa/core/reflection/StaticInitPhase.h"
#include "moho/ai/EAirCombatState.h"
#include "moho/ai/EAirCombatStateTypeInfo.h"
#include "moho/unit/CUnitMotion.h"

namespace
{

  /**
   * Per-instantiation `scfa::PrimitiveSerHelper<T,int>` dynamic-initializer
   * addresses (no dead low-address duplicate found for any of the six):
   * All six Init() bodies were previously mis-homed in ArchiveSerialization.cpp
   * as a generic InstallSerSaveLoadHelperCallbacksByTypeName dispatch (same
   * mis-citation family already caught this session for several other classes);
   * the real bodies cache on this template's own `sCachedType` static, matching
   * `scfa::PrimitiveSerHelper<T,int>::Init()` exactly. Real destructors are now
   * implicit via the template's declared destructor -- no explicit
   * register_/cleanup_ pair is needed.
   *
   * `scfa::PrimitiveSerHelper<T,int>` aliases for the five `EUnitMotion*`
   * enums. Kept file-local (not exposed in UnitMotionEnumTypeInfo.h) since
   * `EUnitMotionVertEvent` is declared in CUnitMotion.h rather than the
   * shared EUnitMotionEnums.h, and this .cpp already includes CUnitMotion.h
   * for CUnitMotion::MemberDeserialize/MemberSerialize elsewhere in the
   * translation unit -- pulling that header into UnitMotionEnumTypeInfo.h
   * just for one alias would add unwanted weight to every includer. Matches
   * the original file's own architecture, where the hand-rolled
   * EnumPrimitiveSerializer<TEnum> template mimic was likewise anonymous-
   * namespace-local, never declared in the header.
   */
  scfa::PrimitiveSerHelper<moho::EUnitMotionState, int> gEUnitMotionStatePrimitiveSerializer;
  scfa::PrimitiveSerHelper<moho::EUnitMotionCarrierEvent, int> gEUnitMotionCarrierEventPrimitiveSerializer;
  scfa::PrimitiveSerHelper<moho::EUnitMotionHorzEvent, int> gEUnitMotionHorzEventPrimitiveSerializer;
  scfa::PrimitiveSerHelper<moho::EUnitMotionVertEvent, int> gEUnitMotionVertEventPrimitiveSerializer;
  scfa::PrimitiveSerHelper<moho::EUnitMotionTurnEvent, int> gEUnitMotionTurnEventPrimitiveSerializer;
  scfa::PrimitiveSerHelper<moho::EAirCombatState, int> gEAirCombatStatePrimitiveSerializer;
} // namespace

namespace moho
{
  EUnitMotionStateTypeInfo::~EUnitMotionStateTypeInfo() = default;

  const char* EUnitMotionStateTypeInfo::GetName() const
  {
    return "EUnitMotionState";
  }

  void EUnitMotionStateTypeInfo::Init()
  {
    size_ = sizeof(EUnitMotionState);
    scfa::RType::Init();
    Finish();
  }

  EUnitMotionCarrierEventTypeInfo::~EUnitMotionCarrierEventTypeInfo() = default;

  const char* EUnitMotionCarrierEventTypeInfo::GetName() const
  {
    return "EUnitMotionCarrierEvent";
  }

  void EUnitMotionCarrierEventTypeInfo::Init()
  {
    size_ = sizeof(EUnitMotionCarrierEvent);
    scfa::RType::Init();
    Finish();
  }

  EUnitMotionHorzEventTypeInfo::~EUnitMotionHorzEventTypeInfo() = default;

  const char* EUnitMotionHorzEventTypeInfo::GetName() const
  {
    return "EUnitMotionHorzEvent";
  }

  void EUnitMotionHorzEventTypeInfo::Init()
  {
    size_ = sizeof(EUnitMotionHorzEvent);
    scfa::RType::Init();
    Finish();
  }

  EUnitMotionVertEventTypeInfo::~EUnitMotionVertEventTypeInfo() = default;

  const char* EUnitMotionVertEventTypeInfo::GetName() const
  {
    return "EUnitMotionVertEvent";
  }

  void EUnitMotionVertEventTypeInfo::Init()
  {
    size_ = sizeof(EUnitMotionVertEvent);
    scfa::RType::Init();
    Finish();
  }

  EUnitMotionTurnEventTypeInfo::~EUnitMotionTurnEventTypeInfo() = default;

  const char* EUnitMotionTurnEventTypeInfo::GetName() const
  {
    return "EUnitMotionTurnEvent";
  }

  void EUnitMotionTurnEventTypeInfo::Init()
  {
    size_ = sizeof(EUnitMotionTurnEvent);
    scfa::RType::Init();
    Finish();
  }

  /**
   * Constructs the `EUnitMotionState` enum descriptor and pre-registers it.
   */
  scfa::REnumType* construct_EUnitMotionStateTypeInfo()
  {
    static EUnitMotionStateTypeInfo sInstance;
    scfa::PreRegisterRType(typeid(EUnitMotionState), &sInstance);
    return &sInstance;
  }

  /**
   * Constructs the `EUnitMotionCarrierEvent` enum descriptor and
   * pre-registers it.
   */
  scfa::REnumType* construct_EUnitMotionCarrierEventTypeInfo()
  {
    static EUnitMotionCarrierEventTypeInfo sInstance;
    scfa::PreRegisterRType(typeid(EUnitMotionCarrierEvent), &sInstance);
    return &sInstance;
  }

  /**
   * Constructs the `EUnitMotionHorzEvent` enum descriptor and pre-registers
   * it.
   */
  scfa::REnumType* construct_EUnitMotionHorzEventTypeInfo()
  {
    static EUnitMotionHorzEventTypeInfo sInstance;
    scfa::PreRegisterRType(typeid(EUnitMotionHorzEvent), &sInstance);
    return &sInstance;
  }

  /**
   * Constructs the `EUnitMotionVertEvent` enum descriptor and pre-registers
   * it.
   */
  scfa::REnumType* construct_EUnitMotionVertEventTypeInfo()
  {
    static EUnitMotionVertEventTypeInfo sInstance;
    scfa::PreRegisterRType(typeid(EUnitMotionVertEvent), &sInstance);
    return &sInstance;
  }

  /**
   * Constructs the `EUnitMotionTurnEvent` enum descriptor and pre-registers
   * it.
   */
  scfa::REnumType* construct_EUnitMotionTurnEventTypeInfo()
  {
    static EUnitMotionTurnEventTypeInfo sInstance;
    scfa::PreRegisterRType(typeid(EUnitMotionTurnEvent), &sInstance);
    return &sInstance;
  }

  /**
   * Constructs the `EAirCombatState` enum descriptor and pre-registers it.
   */
  scfa::REnumType* construct_EAirCombatStateTypeInfo()
  {
    static EAirCombatStateTypeInfo sInstance;
    scfa::PreRegisterRType(typeid(EAirCombatState), &sInstance);
    return &sInstance;
  }

  void register_EUnitMotionStateTypeInfo()
  {
    (void)construct_EUnitMotionStateTypeInfo();
  }

  void register_EUnitMotionCarrierEventTypeInfo()
  {
    (void)construct_EUnitMotionCarrierEventTypeInfo();
  }

  void register_EUnitMotionHorzEventTypeInfo()
  {
    (void)construct_EUnitMotionHorzEventTypeInfo();
  }

  void register_EUnitMotionVertEventTypeInfo()
  {
    (void)construct_EUnitMotionVertEventTypeInfo();
  }

  void register_EUnitMotionTurnEventTypeInfo()
  {
    (void)construct_EUnitMotionTurnEventTypeInfo();
  }

  void register_EAirCombatStateTypeInfo()
  {
    (void)construct_EAirCombatStateTypeInfo();
  }
} // namespace moho

// Phase-1 pre-registration: run these descriptor registrations ahead of
// every consumer that calls scfa::LookupRType. See StaticInitPhase.h.
SCFA_PREREGISTER_INIT(
  register_EUnitMotionStateTypeInfo_ddfe48,
  moho::register_EUnitMotionStateTypeInfo
)
SCFA_PREREGISTER_INIT(
  register_EUnitMotionCarrierEventTypeInfo_ddfe48,
  moho::register_EUnitMotionCarrierEventTypeInfo
)
SCFA_PREREGISTER_INIT(
  register_EUnitMotionHorzEventTypeInfo_ddfe48,
  moho::register_EUnitMotionHorzEventTypeInfo
)
SCFA_PREREGISTER_INIT(
  register_EUnitMotionVertEventTypeInfo_ddfe48,
  moho::register_EUnitMotionVertEventTypeInfo
)
SCFA_PREREGISTER_INIT(
  register_EUnitMotionTurnEventTypeInfo_ddfe48,
  moho::register_EUnitMotionTurnEventTypeInfo
)
SCFA_PREREGISTER_INIT(
  register_EAirCombatStateTypeInfo_ddfe48,
  moho::register_EAirCombatStateTypeInfo
)
