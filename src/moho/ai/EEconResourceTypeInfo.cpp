// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#include "moho/ai/EEconResourceTypeInfo.h"

#include <utility>
#include <cstdint>
#include <typeinfo>

#include "scfa/core/reflection/StaticInitPhase.h"

namespace
{
  /**
   * Default-constructs the `scfa::SerHelperBase` base and binds the load/save
   * callback fields (vtable slot 0 `Init()` dispatched later by
   * `scfa::SerHelperBase::InitNewHelpers`).
   *
   * Doxygen block on `scfa::PrimitiveSerHelper` in Reflection.h.
   */
  scfa::PrimitiveSerHelper<moho::EEconResource, int> gEEconResourcePrimitiveSerializer;
} // namespace

namespace moho
{
  /**
   * Constructs the static descriptor on first call; the constructor is what performs the `PreRegisterRType`, so one
   * construction is the whole registration.
   */
  scfa::REnumType* preregister_EEconResourceTypeInfo()
  {
    static moho::EEconResourceTypeInfo sInstance;
    return &sInstance;
  }

  /**
   * Preregisters the enum type descriptor for `EEconResource` with the reflection registry.
   */
  EEconResourceTypeInfo::EEconResourceTypeInfo()
    : scfa::REnumType()
  {
    scfa::PreRegisterRType(typeid(EEconResource), this);
  }

  EEconResourceTypeInfo::~EEconResourceTypeInfo() = default;

  const char* EEconResourceTypeInfo::GetName() const
  {
    return "EEconResource";
  }

  void EEconResourceTypeInfo::Init()
  {
    size_ = sizeof(EEconResource);
    scfa::RType::Init();
    AddEnums();
    Finish();
  }

  void EEconResourceTypeInfo::AddEnums()
  {
    mPrefix = "ECON_";

    AddEnum(StripPrefix("ECON_ENERGY"), std::to_underlying(ECON_ENERGY));
    AddEnum(StripPrefix("ECON_MASS"), std::to_underlying(ECON_MASS));
  }
} // namespace moho

// Phase-1 pre-registration: gEEconResourcePrimitiveSerializer's Init() (run
// later, from InitNewHelpers) calls scfa::LookupRType(typeid(EEconResource)),
// so the descriptor must exist first. See StaticInitPhase.h.
SCFA_PREREGISTER_INIT(
  preregister_EEconResourceTypeInfo_563980,
  moho::preregister_EEconResourceTypeInfo
)
