// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#include "RDebugOverlayClass.h"

#include <typeinfo>

#include "moho/debug/RDebugGrid.h"
#include "moho/debug/RDebugGridTypeInfo.h"
#include "moho/debug/RDebugNavSteering.h"
#include "moho/debug/RDebugNavSteeringTypeInfo.h"
#include "moho/debug/RDebugNavWaypoints.h"
#include "moho/debug/RDebugNavWaypointsTypeInfo.h"
#include "moho/debug/RDebugOverlay.h"
#include "moho/debug/RDebugOverlayClassTypeInfo.h"
#include "moho/debug/RDebugOverlayTypeInfo.h"
#include "moho/debug/RDebugRadar.h"
#include "moho/debug/RDebugRadarTypeInfo.h"
#include "moho/path/RDebugNavPath.h"
#include "moho/path/RDebugNavPathTypeInfo.h"
#include "moho/unit/core/RDebugWeapons.h"
#include "moho/unit/core/RDebugWeaponsTypeInfo.h"
#include "scfa/core/reflection/StaticInitPhase.h"

namespace
{

  [[nodiscard]] moho::RDebugGridTypeInfo& GetRDebugGridTypeInfo()
  {
    static moho::RDebugGridTypeInfo sInstance;
    return sInstance;
  }

  [[nodiscard]] moho::RDebugRadarTypeInfo& GetRDebugRadarTypeInfo()
  {
    static moho::RDebugRadarTypeInfo sInstance;
    return sInstance;
  }

  [[nodiscard]] moho::RDebugNavPathTypeInfo& GetRDebugNavPathTypeInfo()
  {
    static moho::RDebugNavPathTypeInfo sInstance;
    return sInstance;
  }

  [[nodiscard]] moho::RDebugNavWaypointsTypeInfo& GetRDebugNavWaypointsTypeInfo()
  {
    static moho::RDebugNavWaypointsTypeInfo sInstance;
    return sInstance;
  }

  [[nodiscard]] moho::RDebugNavSteeringTypeInfo& GetRDebugNavSteeringTypeInfo()
  {
    static moho::RDebugNavSteeringTypeInfo sInstance;
    return sInstance;
  }

  [[nodiscard]] moho::RDebugOverlayClassTypeInfo& GetRDebugOverlayClassTypeInfo()
  {
    static moho::RDebugOverlayClassTypeInfo sInstance;
    return sInstance;
  }

  [[nodiscard]] moho::RDebugOverlayTypeInfo& GetRDebugOverlayTypeInfo()
  {
    static moho::RDebugOverlayTypeInfo sInstance;
    return sInstance;
  }

  [[nodiscard]] moho::RDebugWeaponsTypeInfo& GetRDebugWeaponsTypeInfo()
  {
    static moho::RDebugWeaponsTypeInfo sInstance;
    return sInstance;
  }
} // namespace

namespace moho
{
  RDebugOverlayClass::RDebugOverlayClass()
    : scfa::RType()
    , mOverlayClassLink()
    , mOverlayToken()
    , mOverlayDescription()
  {}

  scfa::RType* RDebugOverlayClass::GetClass() const
  {
    return scfa::RTypeOf<moho::RDebugOverlayClass>();
  }

  scfa::RRef RDebugOverlayClass::GetDerivedObjectRef()
  {
    return scfa::MakeSelfRef(this);
  }

  RDebugOverlayClass::~RDebugOverlayClass()
  {
    mOverlayDescription.assign_owned("");
    mOverlayToken.assign_owned("");
    fields_ = {};
    bases_ = {};
  }

  // RDebugOverlayClass::~RDebugOverlayClass above (not one of these five) is
  // the real, C++-guaranteed destructor.

  void RDebugOverlayClass::RegisterOverlayClass(
    const char* const overlayDescription,
    const char* const overlayToken
  )
  {
    mOverlayToken = overlayToken ? overlayToken : "";
    mOverlayDescription = overlayDescription ? overlayDescription : "";
    mOverlayClassLink.ListLinkBefore(&GetDbgOverlays());
  }

  /**
   * Returns the registry of debug-overlay classes (`sDBGOverlays`).
   */
  TDatList<RDebugOverlayClass, void>& GetDbgOverlays()
  {
    static TDatList<RDebugOverlayClass, void> sDBGOverlays;
    return sDBGOverlays;
  }

  /**
   * Constructs and registers the `RDebugGridTypeInfo` reflection object.
   */
  scfa::RType* register_RDebugGridTypeInfo()
  {
    auto& typeInfo = GetRDebugGridTypeInfo();
    scfa::PreRegisterRType(typeid(moho::RDebugGrid), &typeInfo);
    return &typeInfo;
  }

  /**
   * Constructs and registers the `RDebugRadarTypeInfo` reflection object.
   */
  scfa::RType* register_RDebugRadarTypeInfo()
  {
    auto& typeInfo = GetRDebugRadarTypeInfo();
    scfa::PreRegisterRType(typeid(moho::RDebugRadar), &typeInfo);
    return &typeInfo;
  }

  /**
   * Constructs and registers the `RDebugNavPathTypeInfo` reflection object.
   */
  scfa::RType* register_RDebugNavPathTypeInfo()
  {
    auto& typeInfo = GetRDebugNavPathTypeInfo();
    scfa::PreRegisterRType(typeid(moho::RDebugNavPath), &typeInfo);
    return &typeInfo;
  }

  /**
   * Constructs and registers the `RDebugNavWaypointsTypeInfo` reflection object.
   */
  scfa::RType* register_RDebugNavWaypointsTypeInfo()
  {
    auto& typeInfo = GetRDebugNavWaypointsTypeInfo();
    scfa::PreRegisterRType(typeid(moho::RDebugNavWaypoints), &typeInfo);
    return &typeInfo;
  }

  /**
   * Constructs and registers the `RDebugNavSteeringTypeInfo` reflection object.
   */
  scfa::RType* register_RDebugNavSteeringTypeInfo()
  {
    auto& typeInfo = GetRDebugNavSteeringTypeInfo();
    scfa::PreRegisterRType(typeid(moho::RDebugNavSteering), &typeInfo);
    return &typeInfo;
  }

  /**
   * Constructs and registers the `RDebugOverlayClassTypeInfo` reflection object.
   */
  scfa::RType* register_RDebugOverlayClassTypeInfo()
  {
    auto& typeInfo = GetRDebugOverlayClassTypeInfo();
    scfa::PreRegisterRType(typeid(moho::RDebugOverlayClass), &typeInfo);
    return &typeInfo;
  }

  /**
   * Constructs and registers the `RDebugOverlayTypeInfo` reflection object.
   */
  scfa::RType* register_RDebugOverlayTypeInfo()
  {
    auto& typeInfo = GetRDebugOverlayTypeInfo();
    scfa::PreRegisterRType(typeid(moho::RDebugOverlay), &typeInfo);
    return &typeInfo;
  }

  /**
   * Constructs and registers the `RDebugWeaponsTypeInfo` reflection object.
   */
  scfa::RType* register_RDebugWeaponsTypeInfo()
  {
    auto& typeInfo = GetRDebugWeaponsTypeInfo();
    scfa::PreRegisterRType(typeid(moho::RDebugWeapons), &typeInfo);
    return &typeInfo;
  }

  /**
   * Registers `RDebugGridTypeInfo`.
   */
  void register_RDebugGridTypeInfoStartup()
  {
    (void)register_RDebugGridTypeInfo();
  }

  /**
   * Registers `RDebugRadarTypeInfo`.
   */
  void register_RDebugRadarTypeInfoStartup()
  {
    (void)register_RDebugRadarTypeInfo();
  }

  /**
   * Registers `RDebugNavPathTypeInfo`.
   */
  void register_RDebugNavPathTypeInfoStartup()
  {
    (void)register_RDebugNavPathTypeInfo();
  }

  /**
   * Registers `RDebugNavWaypointsTypeInfo`.
   */
  void register_RDebugNavWaypointsTypeInfoStartup()
  {
    (void)register_RDebugNavWaypointsTypeInfo();
  }

  /**
   * Registers `RDebugNavSteeringTypeInfo`.
   */
  void register_RDebugNavSteeringTypeInfoStartup()
  {
    (void)register_RDebugNavSteeringTypeInfo();
  }

  /**
   * Registers `RDebugOverlayClassTypeInfo`.
   */
  void register_RDebugOverlayClassTypeInfoStartup()
  {
    (void)register_RDebugOverlayClassTypeInfo();
  }

  /**
   * Registers `RDebugOverlayTypeInfo`.
   */
  void register_RDebugOverlayTypeInfoStartup()
  {
    (void)register_RDebugOverlayTypeInfo();
  }

  /**
   * Registers `RDebugWeaponsTypeInfo`.
   */
  void register_RDebugWeaponsTypeInfoStartup()
  {
    (void)register_RDebugWeaponsTypeInfo();
  }
} // namespace moho

namespace
{
  struct RDebugOverlayClassTypeInfoBootstrap
  {
    RDebugOverlayClassTypeInfoBootstrap()
    {
      (void)moho::register_RDebugGridTypeInfoStartup();
      (void)moho::register_RDebugRadarTypeInfoStartup();
      (void)moho::register_RDebugNavPathTypeInfoStartup();
      (void)moho::register_RDebugNavWaypointsTypeInfoStartup();
      (void)moho::register_RDebugNavSteeringTypeInfoStartup();
      (void)moho::register_RDebugOverlayClassTypeInfoStartup();
      (void)moho::register_RDebugOverlayTypeInfoStartup();
      (void)moho::register_RDebugWeaponsTypeInfoStartup();
    }
  };

  [[maybe_unused]] const RDebugOverlayClassTypeInfoBootstrap gRDebugOverlayClassTypeInfoBootstrap{};
} // namespace

// Phase-1 pre-registration: run these descriptor registrations ahead of
// every consumer that calls scfa::LookupRType. See StaticInitPhase.h.
SCFA_PREREGISTER_INIT(
  register_RDebugGridTypeInfoStartup_e193c2,
  moho::register_RDebugGridTypeInfoStartup
)
SCFA_PREREGISTER_INIT(
  register_RDebugRadarTypeInfoStartup_e193c2,
  moho::register_RDebugRadarTypeInfoStartup
)
SCFA_PREREGISTER_INIT(
  register_RDebugNavPathTypeInfoStartup_e193c2,
  moho::register_RDebugNavPathTypeInfoStartup
)
SCFA_PREREGISTER_INIT(
  register_RDebugNavWaypointsTypeInfoStartup_e193c2,
  moho::register_RDebugNavWaypointsTypeInfoStartup
)
SCFA_PREREGISTER_INIT(
  register_RDebugNavSteeringTypeInfoStartup_e193c2,
  moho::register_RDebugNavSteeringTypeInfoStartup
)
SCFA_PREREGISTER_INIT(
  register_RDebugOverlayClassTypeInfoStartup_e193c2,
  moho::register_RDebugOverlayClassTypeInfoStartup
)
SCFA_PREREGISTER_INIT(
  register_RDebugOverlayTypeInfoStartup_e193c2,
  moho::register_RDebugOverlayTypeInfoStartup
)
SCFA_PREREGISTER_INIT(
  register_RDebugWeaponsTypeInfoStartup_e193c2,
  moho::register_RDebugWeaponsTypeInfoStartup
)

SCFA_PREREGISTER_INIT(
  register_RDebugGridTypeInfo_e193c2,
  moho::register_RDebugGridTypeInfo
)
SCFA_PREREGISTER_INIT(
  register_RDebugRadarTypeInfo_e193c2,
  moho::register_RDebugRadarTypeInfo
)
SCFA_PREREGISTER_INIT(
  register_RDebugNavPathTypeInfo_e193c2,
  moho::register_RDebugNavPathTypeInfo
)
SCFA_PREREGISTER_INIT(
  register_RDebugNavWaypointsTypeInfo_e193c2,
  moho::register_RDebugNavWaypointsTypeInfo
)
SCFA_PREREGISTER_INIT(
  register_RDebugNavSteeringTypeInfo_e193c2,
  moho::register_RDebugNavSteeringTypeInfo
)
SCFA_PREREGISTER_INIT(
  register_RDebugOverlayClassTypeInfo_e193c2,
  moho::register_RDebugOverlayClassTypeInfo
)
SCFA_PREREGISTER_INIT(
  register_RDebugOverlayTypeInfo_e193c2,
  moho::register_RDebugOverlayTypeInfo
)
SCFA_PREREGISTER_INIT(
  register_RDebugWeaponsTypeInfo_e193c2,
  moho::register_RDebugWeaponsTypeInfo
)
