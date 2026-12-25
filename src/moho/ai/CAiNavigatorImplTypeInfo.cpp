// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#include "moho/ai/CAiNavigatorImplTypeInfo.h"

#include <cstdlib>
#include <new>
#include <typeinfo>

#include "moho/ai/CAiNavigatorImpl.h"
#include "scfa/core/reflection/StaticInitPhase.h"

using namespace moho;

namespace
{
  [[nodiscard]] CAiNavigatorImplTypeInfo* AcquireCAiNavigatorImplTypeInfo()
  {
    static CAiNavigatorImplTypeInfo sInstance;
    return &sInstance;
  }

  /**
   * Adds the reflected `IAiNavigator` base entry to the navigator impl RTTI
   * node.
   */
  void AddIAiNavigatorBase(
    scfa::RType& typeInfo
  )
  {
    scfa::AddReflectedBase<IAiNavigator>(&typeInfo);
  }

  /**
   * Adds the reflected `CTask` base entry to the navigator impl RTTI node.
   */
  void AddCTaskBase(
    scfa::RType& typeInfo
  )
  {
    scfa::AddReflectedBase<CTask>(&typeInfo, scfa::BaseSubobjectOffset<CAiNavigatorImpl, CTask>());
  }

  /**
   * Adds the reflected `CScriptObject` base entry to the navigator impl RTTI
   * node.
   */
  void AddCScriptObjectBase(
    scfa::RType& typeInfo
  )
  {
    scfa::AddReflectedBase<CScriptObject>(&typeInfo, scfa::BaseSubobjectOffset<CAiNavigatorImpl, CScriptObject>());
  }

} // namespace

/**
 * Preregisters `CAiNavigatorImpl` RTTI so lookup resolves to this type helper.
 */
CAiNavigatorImplTypeInfo::CAiNavigatorImplTypeInfo()
{
  scfa::PreRegisterRType(typeid(CAiNavigatorImpl), this);
}

CAiNavigatorImplTypeInfo::~CAiNavigatorImplTypeInfo() = default;

const char* CAiNavigatorImplTypeInfo::GetName() const
{
  return "CAiNavigatorImpl";
}

void CAiNavigatorImplTypeInfo::Init()
{
  size_ = sizeof(CAiNavigatorImpl);
  Version(1);
  scfa::RType::Init();

  AddIAiNavigatorBase(*this);
  AddCTaskBase(*this);
  AddCScriptObjectBase(*this);

  Finish();
}

/**
 * Constructs startup-owned `CAiNavigatorImplTypeInfo` storage and installs
 * process-exit cleanup.
 */
void moho::register_CAiNavigatorImplTypeInfo()
{
  (void)AcquireCAiNavigatorImplTypeInfo();
}

namespace
{
  struct CAiNavigatorImplTypeInfoBootstrap
  {
    CAiNavigatorImplTypeInfoBootstrap()
    {
      (void)moho::register_CAiNavigatorImplTypeInfo();
    }
  };

  [[maybe_unused]] CAiNavigatorImplTypeInfoBootstrap gCAiNavigatorImplTypeInfoBootstrap;
} // namespace

// Phase-1 pre-registration: run these descriptor registrations ahead of
// every consumer that calls scfa::LookupRType. See StaticInitPhase.h.
SCFA_PREREGISTER_INIT(
  register_CAiNavigatorImplTypeInfo_015f1a,
  moho::register_CAiNavigatorImplTypeInfo
)
