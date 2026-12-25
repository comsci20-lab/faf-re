// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#include "moho/unit/core/EJobTypeTypeInfo.h"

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
   * static initializer, separate from `EJobTypeTypeInfo`'s own initializer
   * above.
   */
  scfa::PrimitiveSerHelper<moho::EJobType, int> gEJobTypePrimitiveSerializer;
} // namespace

namespace moho
{
  /**
   * Constructs the static descriptor on first call; the constructor is what performs the `PreRegisterRType`, so one
   * construction is the whole registration.
   */
  scfa::REnumType* preregister_EJobTypeTypeInfo()
  {
    static moho::EJobTypeTypeInfo sInstance;
    return &sInstance;
  }

  /**
   * Preregisters the enum type descriptor for `EJobType` with the reflection registry.
   */
  EJobTypeTypeInfo::EJobTypeTypeInfo()
    : scfa::REnumType()
  {
    scfa::PreRegisterRType(typeid(EJobType), this);
  }

  EJobTypeTypeInfo::~EJobTypeTypeInfo() = default;

  const char* EJobTypeTypeInfo::GetName() const
  {
    return "EJobType";
  }

  void EJobTypeTypeInfo::Init()
  {
    size_ = sizeof(EJobType);
    scfa::RType::Init();
    AddEnums();
    Finish();
  }

  void EJobTypeTypeInfo::AddEnums()
  {
    mPrefix = "JOB_";

    AddEnum(StripPrefix("JOB_None"), std::to_underlying(JOB_None));
    AddEnum(StripPrefix("JOB_Build"), std::to_underlying(JOB_Build));
    AddEnum(StripPrefix("JOB_Repair"), std::to_underlying(JOB_Repair));
    AddEnum(StripPrefix("JOB_Reclaim"), std::to_underlying(JOB_Reclaim));
  }

} // namespace moho

// Phase-1 pre-registration: RegisterSerializeFunctions above is a consumer
// that calls scfa::LookupRType, so the descriptor must exist first. See
// StaticInitPhase.h.
SCFA_PREREGISTER_INIT(
  preregister_EJobTypeTypeInfo_55b810,
  moho::preregister_EJobTypeTypeInfo
)
