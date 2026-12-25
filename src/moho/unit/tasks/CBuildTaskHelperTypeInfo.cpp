// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#include "moho/unit/tasks/CBuildTaskHelperTypeInfo.h"

#include <typeinfo>

#include "moho/unit/tasks/CBuildTaskHelper.h"
#include "scfa/core/reflection/StaticInitPhase.h"

namespace
{
  using TypeInfo = moho::CBuildTaskHelperTypeInfo;

  [[nodiscard]] TypeInfo& AcquireTypeInfo()
  {
    static TypeInfo sInstance;
    return sInstance;
  }
} // namespace

namespace moho
{
  /**
   * Preregisters `CBuildTaskHelper` RTTI into the reflection lookup table.
   */
  CBuildTaskHelperTypeInfo::CBuildTaskHelperTypeInfo()
    : scfa::RType()
  {
    scfa::PreRegisterRType(typeid(CBuildTaskHelper), this);
  }

  CBuildTaskHelperTypeInfo::~CBuildTaskHelperTypeInfo() = default;

  const char* CBuildTaskHelperTypeInfo::GetName() const
  {
    return "CBuildTaskHelper";
  }

  /**
   * Sets the reflected size (0x44) and finalizes metadata. No allocator callbacks — CBuildTaskHelper is not
   * independently constructable via the reflection system.
   */
  void CBuildTaskHelperTypeInfo::Init()
  {
    size_ = sizeof(moho::CBuildTaskHelper);
    scfa::RType::Init();
    Finish();
  }

  void register_CBuildTaskHelperTypeInfo()
  {
    (void)AcquireTypeInfo();
  }
} // namespace moho

// Phase-1 pre-registration: run these descriptor registrations ahead of
// every consumer that calls scfa::LookupRType. See StaticInitPhase.h.
SCFA_PREREGISTER_INIT(
  register_CBuildTaskHelperTypeInfo_c85ec8,
  moho::register_CBuildTaskHelperTypeInfo
)
