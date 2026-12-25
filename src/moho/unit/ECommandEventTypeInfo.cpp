// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#include "moho/unit/ECommandEventTypeInfo.h"

#include <typeinfo>

#include "scfa/core/reflection/StaticInitPhase.h"

namespace
{
  [[nodiscard]] moho::ECommandEventTypeInfo& AcquireECommandEventTypeInfo()
  {
    static moho::ECommandEventTypeInfo sInstance;
    return sInstance;
  }

  /**
   * Default-constructs the `scfa::SerHelperBase` base and binds the load/save
   * callback fields (vtable slot 0 `Init()` dispatched later by
   * `scfa::SerHelperBase::InitNewHelpers`). This is an independent `__xc_a`
   * static initializer, separate from `ECommandEventTypeInfo`'s own initializer
   * below.
   *
   * Investigated per RTTI: `ECommandEvent` has vtable_writer entries for
   * BOTH `?$PrimitiveSerHelper@W4ECommandEvent@Moho@@H@gpg` (two ctor
   * writers) and `?$SerSaveLoadHelper@W4ECommandEvent@Moho@@@gpg` (one ctor
   * writer). Only ONE of the three is `__xc_a`-reachable:
   */
  scfa::PrimitiveSerHelper<moho::ECommandEvent, int> gECommandEventPrimitiveSerializer;
} // namespace

namespace moho
{
  ECommandEventTypeInfo::ECommandEventTypeInfo()
    : scfa::REnumType()
  {
    scfa::PreRegisterRType(typeid(ECommandEvent), this);
  }

  ECommandEventTypeInfo::~ECommandEventTypeInfo() = default;

  const char* ECommandEventTypeInfo::GetName() const
  {
    return "ECommandEvent";
  }

  void ECommandEventTypeInfo::Init()
  {
    size_ = sizeof(ECommandEvent);
    scfa::RType::Init();
    Finish();
  }

  /**
   * Ensures `ECommandEvent` type-info is constructed and registered.
   */
  void register_ECommandEventTypeInfo()
  {
    (void)AcquireECommandEventTypeInfo();
  }
} // namespace moho

// Phase-1 pre-registration: run this descriptor registration ahead of every
// consumer that calls scfa::LookupRType. See StaticInitPhase.h.
SCFA_PREREGISTER_INIT(
  register_ECommandEventTypeInfo_a42648,
  moho::register_ECommandEventTypeInfo
)
