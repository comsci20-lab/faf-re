// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#include "moho/ai/IAiCommandDispatchImplTypeInfo.h"

#include <cstdlib>
#include <new>
#include <typeinfo>

#include "moho/ai/IAiCommandDispatch.h"
#include "moho/ai/IAiCommandDispatchImpl.h"
#include "moho/misc/Listener.h"
#include "moho/task/CCommandTask.h"
#include "moho/unit/EUnitCommandQueueStatus.h"
#include "scfa/core/reflection/StaticInitPhase.h"

using namespace moho;

namespace
{
  [[nodiscard]] IAiCommandDispatchImplTypeInfo* AcquireIAiCommandDispatchImplTypeInfo()
  {
    static IAiCommandDispatchImplTypeInfo sInstance;
    return &sInstance;
  }

  /**
   * Constructs the startup-owned `IAiCommandDispatchImplTypeInfo` object and
   * preregisters RTTI for `IAiCommandDispatchImpl`.
   */
  [[nodiscard]] scfa::RType* construct_IAiCommandDispatchImplTypeInfo()
  {
    IAiCommandDispatchImplTypeInfo* const typeInfo = AcquireIAiCommandDispatchImplTypeInfo();
    scfa::PreRegisterRType(typeid(IAiCommandDispatchImpl), typeInfo);
    return typeInfo;
  }

} // namespace

IAiCommandDispatchImplTypeInfo::~IAiCommandDispatchImplTypeInfo() = default;

const char* IAiCommandDispatchImplTypeInfo::GetName() const
{
  return "IAiCommandDispatchImpl";
}

namespace
{
  /**
   * Registers `moho::CCommandTask` as a reflected base of `typeInfo`.
   */
  void AddBase_CCommandTask(
    scfa::RType* const typeInfo
  )
  {
    AddBaseIfPresent(typeInfo, scfa::RTypeOf<CCommandTask>(), 0x00);
  }

  /**
   * Registers `moho::IAiCommandDispatch` as a reflected base of `typeInfo`.
   */
  void AddBase_IAiCommandDispatch(
    scfa::RType* const typeInfo
  )
  {
    AddBaseIfPresent(
      typeInfo,
      scfa::RTypeOf<IAiCommandDispatch>(),
      scfa::BaseSubobjectOffset<IAiCommandDispatchImpl, IAiCommandDispatch>()
    );
  }

  /**
   * Registers `moho::Listener<EUnitCommandQueueStatus>` as a reflected base of
   * `typeInfo`.
   */
  void AddBase_Listener_EUnitCommandQueueStatus(
    scfa::RType* const typeInfo
  )
  {
    AddBaseIfPresent(
      typeInfo,
      scfa::RTypeOf<Listener<EUnitCommandQueueStatus>>(),
      scfa::BaseSubobjectOffset<IAiCommandDispatchImpl, Listener<EUnitCommandQueueStatus>>()
    );
  }

} // namespace

void IAiCommandDispatchImplTypeInfo::Init()
{
  size_ = sizeof(IAiCommandDispatchImpl);
  scfa::RType::Init();

  AddBase_CCommandTask(this);
  AddBase_IAiCommandDispatch(this);
  AddBase_Listener_EUnitCommandQueueStatus(this);

  Finish();
}

/**
 * Constructs/preregisters startup RTTI storage for `IAiCommandDispatchImpl`.
 */
void moho::register_IAiCommandDispatchImplTypeInfo()
{
  (void)construct_IAiCommandDispatchImplTypeInfo();
}

namespace
{
  struct IAiCommandDispatchImplTypeInfoBootstrap
  {
    IAiCommandDispatchImplTypeInfoBootstrap()
    {
      moho::register_IAiCommandDispatchImplTypeInfo();
    }
  };

  [[maybe_unused]] IAiCommandDispatchImplTypeInfoBootstrap gIAiCommandDispatchImplTypeInfoBootstrap;
} // namespace

// Phase-1 pre-registration: run these descriptor registrations ahead of
// every consumer that calls scfa::LookupRType. See StaticInitPhase.h.
SCFA_PREREGISTER_INIT(
  register_IAiCommandDispatchImplTypeInfo_aaf8a9,
  moho::register_IAiCommandDispatchImplTypeInfo
)

SCFA_PREREGISTER_INIT(
  construct_IAiCommandDispatchImplTypeInfo_aaf8a9,
  construct_IAiCommandDispatchImplTypeInfo
)
