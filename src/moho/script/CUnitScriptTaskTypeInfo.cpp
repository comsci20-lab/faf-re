// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#include "moho/script/CUnitScriptTaskTypeInfo.h"

#include <cstdlib>
#include <new>
#include <typeinfo>

#include "scfa/core/utils/Global.h"
#include "moho/script/CUnitScriptTask.h"
#include "scfa/core/reflection/StaticInitPhase.h"

using namespace moho;

namespace
{
  using TypeInfo = CUnitScriptTaskTypeInfo;

  [[nodiscard]] TypeInfo& AcquireTypeInfo()
  {
    static TypeInfo sInstance;
    return sInstance;
  }

  [[nodiscard]] scfa::RType* CachedCScriptObjectType()
  {
    return CScriptObject::StaticGetClass();
  }

  [[nodiscard]] scfa::RRef MakeCUnitScriptTaskRef(
    CUnitScriptTask* object
  )
  {
    scfa::RRef ref{};
    ref.mObj = object;
    ref.mType = scfa::RTypeOf<CUnitScriptTask>();
    return ref;
  }

  [[nodiscard]] scfa::RRef CreateCUnitScriptTaskRefOwned()
  {
    return MakeCUnitScriptTaskRef(new CUnitScriptTask());
  }

  void DeleteCUnitScriptTaskOwned(
    void* object
  )
  {
    delete static_cast<CUnitScriptTask*>(object);
  }

  [[nodiscard]] scfa::RRef ConstructCUnitScriptTaskRefInPlace(
    void* storage
  )
  {
    auto* const task = static_cast<CUnitScriptTask*>(storage);
    if (task) {
      new (task) CUnitScriptTask();
    }
    return MakeCUnitScriptTaskRef(task);
  }

  void DestroyCUnitScriptTaskInPlace(
    void* object
  )
  {
    auto* const task = static_cast<CUnitScriptTask*>(object);
    if (task) {
      task->~CUnitScriptTask();
    }
  }
} // namespace

namespace moho
{
  scfa::RType* register_CUnitScriptTaskTypeInfo()
  {
    TypeInfo& typeInfo = AcquireTypeInfo();
    scfa::PreRegisterRType(typeid(CUnitScriptTask), &typeInfo);
    return &typeInfo;
  }

  CUnitScriptTaskTypeInfo::~CUnitScriptTaskTypeInfo() = default;

  const char* CUnitScriptTaskTypeInfo::GetName() const
  {
    return "CUnitScriptTask";
  }

  void CUnitScriptTaskTypeInfo::Init()
  {
    size_ = sizeof(CUnitScriptTask);
    (void)scfa::BindRTypeLifecycleCallbacks(
      this,
      &CreateCUnitScriptTaskRefOwned,
      &ConstructCUnitScriptTaskRefInPlace,
      &DeleteCUnitScriptTaskOwned,
      &DestroyCUnitScriptTaskInPlace
    );

    scfa::RType::Init();
    version_ = 1;

    AddBase_CCommandTask(this);
    AddBase_CScriptObject(this);
    AddBase_Listener_ECommandEvent(this);

    Finish();
  }

  /**
   * Registers `CCommandTask` as the primary base at offset 0.
   */
  void CUnitScriptTaskTypeInfo::AddBase_CCommandTask(
    scfa::RType* const typeInfo
  )
  {
    AddBaseIfPresent(typeInfo, scfa::RTypeOf<CCommandTask>(), 0x00);
  }

  /**
   * Registers the `CScriptObject` sub-object base.
   */
  void CUnitScriptTaskTypeInfo::AddBase_CScriptObject(
    scfa::RType* const typeInfo
  )
  {
    AddBaseIfPresent(typeInfo, CachedCScriptObjectType(), scfa::BaseSubobjectOffset<CUnitScriptTask, CScriptObject>());
  }

  /**
   * Registers the `Listener<ECommandEvent>` sub-object base.
   */
  void CUnitScriptTaskTypeInfo::AddBase_Listener_ECommandEvent(
    scfa::RType* const typeInfo
  )
  {
    AddBaseIfPresent(
      typeInfo,
      scfa::RTypeOf<Listener<ECommandEvent>>(),
      scfa::BaseSubobjectOffset<CUnitScriptTask, Listener<ECommandEvent>>()
    );
  }

  void register_CUnitScriptTaskTypeInfoStartup()
  {
    (void)register_CUnitScriptTaskTypeInfo();
  }
} // namespace moho

namespace
{
  struct CUnitScriptTaskTypeInfoBootstrap
  {
    CUnitScriptTaskTypeInfoBootstrap()
    {
      moho::register_CUnitScriptTaskTypeInfoStartup();
    }
  };

  CUnitScriptTaskTypeInfoBootstrap gCUnitScriptTaskTypeInfoBootstrap;
} // namespace

// Phase-1 pre-registration: run these descriptor registrations ahead of
// every consumer that calls scfa::LookupRType. See StaticInitPhase.h.
SCFA_PREREGISTER_INIT(
  register_CUnitScriptTaskTypeInfo_31c747,
  moho::register_CUnitScriptTaskTypeInfo
)
