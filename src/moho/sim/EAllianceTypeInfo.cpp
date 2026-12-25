// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#include "moho/sim/EAllianceTypeInfo.h"

#include <utility>
#include <cstdlib>
#include <cstdint>
#include <new>
#include <typeinfo>
#include "scfa/core/reflection/StaticInitPhase.h"

namespace
{
  bool gEAllianceTypeInfoPreregistered = false;

  [[nodiscard]] moho::EAllianceTypeInfo* AcquireEAllianceTypeInfo()
  {
    static moho::EAllianceTypeInfo sInstance;
    return &sInstance;
  }

  /**
   * Default-constructs the `scfa::SerHelperBase` base and binds the
   * load/save callback fields (vtable slot 0 `Init()` dispatched later by
   * `scfa::SerHelperBase::InitNewHelpers`). The previous raw-struct stand-in
   * for this helper required an explicit
   * `register_EAlliancePrimitiveSerializer()` call from a bootstrap struct
   * to run its equivalent logic; the real binary never does that -- the
   * global's own dynamic initializer is the entire registration.
   *
   * Doxygen block on `scfa::PrimitiveSerHelper` in Reflection.h.
   *
   * It is not: per `vtable_writers`, a distinct ~50-instantiation template
   * family (see `ArchiveSerialization.cpp` and friends) that has not been
   * canonicalized and is out of scope here.
   */
  scfa::PrimitiveSerHelper<moho::EAlliance, int> gEAlliancePrimitiveSerializer;

  /**
   * Constructs one static `EAllianceTypeInfo` instance and pre-registers RTTI
   * ownership for `EAlliance`.
   */
  scfa::REnumType* ConstructEAllianceTypeInfoInternal()
  {
    auto* const typeInfo = AcquireEAllianceTypeInfo();
    if (!gEAllianceTypeInfoPreregistered) {
      scfa::PreRegisterRType(typeid(moho::EAlliance), typeInfo);
      gEAllianceTypeInfoPreregistered = true;
    }
    return typeInfo;
  }
} // namespace

namespace moho
{
  EAllianceTypeInfo::~EAllianceTypeInfo() = default;

  const char* EAllianceTypeInfo::GetName() const
  {
    return "EAlliance";
  }

  void EAllianceTypeInfo::Init()
  {
    size_ = sizeof(EAlliance);
    scfa::RType::Init();
    AddEnums();
    Finish();
  }

  void EAllianceTypeInfo::AddEnums()
  {
    mPrefix = "ALLIANCE_";
    AddEnum(StripPrefix("ALLIANCE_Neutral"), std::to_underlying(ALLIANCE_Neutral));
    AddEnum(StripPrefix("ALLIANCE_Ally"), std::to_underlying(ALLIANCE_Ally));
    AddEnum(StripPrefix("ALLIANCE_Enemy"), std::to_underlying(ALLIANCE_Enemy));
  }

  void register_EAllianceTypeInfo()
  {
    (void)ConstructEAllianceTypeInfoInternal();
  }
} // namespace moho

namespace
{
  struct EAllianceTypeInfoBootstrap
  {
    EAllianceTypeInfoBootstrap()
    {
      (void)moho::register_EAllianceTypeInfo();
    }
  };

  [[maybe_unused]] EAllianceTypeInfoBootstrap gEAllianceTypeInfoBootstrap;
} // namespace

// Phase-1 pre-registration: run these descriptor registrations ahead of
// every consumer that calls scfa::LookupRType. See StaticInitPhase.h.
SCFA_PREREGISTER_INIT(
  register_EAllianceTypeInfo_90bbef,
  moho::register_EAllianceTypeInfo
)

SCFA_PREREGISTER_INIT(
  ConstructEAllianceTypeInfoInternal_90bbef,
  ConstructEAllianceTypeInfoInternal
)
