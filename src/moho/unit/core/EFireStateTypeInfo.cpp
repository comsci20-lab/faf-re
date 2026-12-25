// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#include "moho/unit/core/EFireStateTypeInfo.h"

#include <utility>
#include <cstdint>
#include <typeinfo>

#include "scfa/core/reflection/StaticInitPhase.h"

namespace
{
  /**
   * Default-constructs the `scfa::SerHelperBase` base and binds the
   * load/save callback fields (vtable slot 0 `Init()` dispatched later by
   * `scfa::SerHelperBase::InitNewHelpers`). This is an independent `__xc_a`
   * static initializer, separate from `EFireStateTypeInfo`'s own
   * initializer above.
   */
  scfa::PrimitiveSerHelper<moho::EFireState, int> gEFireStatePrimitiveSerializer;
} // namespace

namespace moho
{
  /**
   * Constructs the static descriptor on first call; the constructor is what performs the `PreRegisterRType`, so one
   * construction is the whole registration.
   */
  scfa::REnumType* preregister_EFireStateTypeInfo()
  {
    static moho::EFireStateTypeInfo sInstance;
    return &sInstance;
  }

  /**
   * Preregisters the enum type descriptor for `EFireState` with the reflection registry.
   */
  EFireStateTypeInfo::EFireStateTypeInfo()
    : scfa::REnumType()
  {
    scfa::PreRegisterRType(typeid(EFireState), this);
  }

  EFireStateTypeInfo::~EFireStateTypeInfo() = default;

  const char* EFireStateTypeInfo::GetName() const
  {
    return "EFireState";
  }

  void EFireStateTypeInfo::Init()
  {
    size_ = sizeof(EFireState);
    scfa::RType::Init();
    AddEnums();
    Finish();
  }

  void EFireStateTypeInfo::AddEnums()
  {
    mPrefix = "FIRESTATE_";

    AddEnum(StripPrefix("FIRESTATE_Mix"), std::to_underlying(FIRESTATE_Mix));
    AddEnum(StripPrefix("FIRESTATE_ReturnFire"), std::to_underlying(FIRESTATE_ReturnFire));
    AddEnum(StripPrefix("FIRESTATE_HoldFire"), std::to_underlying(FIRESTATE_HoldFire));
    AddEnum(StripPrefix("FIRESTATE_HoldGround"), std::to_underlying(FIRESTATE_HoldGround));
  }

} // namespace moho

// Phase-1 pre-registration: RegisterSerializeFunctions above is a consumer
// that calls scfa::LookupRType, so the descriptor must exist first. See
// StaticInitPhase.h.
SCFA_PREREGISTER_INIT(
  preregister_EFireStateTypeInfo_55b990,
  moho::preregister_EFireStateTypeInfo
)
