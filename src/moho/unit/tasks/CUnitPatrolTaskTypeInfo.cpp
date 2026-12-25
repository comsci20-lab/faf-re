// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#include "moho/unit/tasks/CUnitPatrolTaskTypeInfo.h"

#include <new>
#include <typeinfo>

#include "moho/unit/tasks/CUnitPatrolTask.h"
#include "scfa/core/reflection/Reflection.h"
#include "moho/misc/Listener.h"
#include "moho/task/CCommandTask.h"
#include "scfa/core/reflection/StaticInitPhase.h"

namespace
{
} // namespace

namespace moho
{
  /**
   * Constructs/preregisters the startup `CUnitPatrolTaskTypeInfo`
   * reflection lane.
   */
  scfa::RType* preregister_CUnitPatrolTaskTypeInfo()
  {
    static CUnitPatrolTaskTypeInfo sInstance;
    scfa::PreRegisterRType(typeid(CUnitPatrolTask), &sInstance);
    return &sInstance;
  }

  const char* CUnitPatrolTaskTypeInfo::GetName() const
  {
    return "CUnitPatrolTask";
  }

  void CUnitPatrolTaskTypeInfo::AddBase_CCommandTask(
    scfa::RType* const typeInfo
  )
  {
    static scfa::RType* sType = nullptr;
    if (!sType) {
      sType = scfa::LookupRType(typeid(CCommandTask));
    }
    scfa::AddBaseIfPresent(typeInfo, sType, 0x00);
  }

  void CUnitPatrolTaskTypeInfo::AddBase_Listener_ECommandEvent(
    scfa::RType* const typeInfo
  )
  {
    static scfa::RType* sType = nullptr;
    if (!sType) {
      sType = scfa::LookupRType(typeid(Listener<ECommandEvent>));
    }
    scfa::AddBaseIfPresent(typeInfo, sType, scfa::BaseSubobjectOffset<CUnitPatrolTask, Listener<ECommandEvent>>());
  }

  void CUnitPatrolTaskTypeInfo::AddBase_Listener_EFormationdStatus(
    scfa::RType* const typeInfo
  )
  {
    static scfa::RType* sType = nullptr;
    if (!sType) {
      sType = scfa::LookupRType(typeid(Listener<EFormationdStatus>));
    }
    scfa::AddBaseIfPresent(typeInfo, sType, scfa::BaseSubobjectOffset<CUnitPatrolTask, Listener<EFormationdStatus>>());
  }

  void CUnitPatrolTaskTypeInfo::Init()
  {
    size_ = sizeof(CUnitPatrolTask);
    scfa::RType::Init();
    AddBase_CCommandTask(this);
    AddBase_Listener_ECommandEvent(this);
    AddBase_Listener_EFormationdStatus(this);
    Finish();
  }
} // namespace moho

// Phase-1 pre-registration: run these descriptor registrations ahead of
// every consumer that calls scfa::LookupRType. See StaticInitPhase.h.
SCFA_PREREGISTER_INIT(
  preregister_CUnitPatrolTaskTypeInfo_fdce9d,
  moho::preregister_CUnitPatrolTaskTypeInfo
)
