// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#include "moho/resource/CSimResourcesTypeInfo.h"

#include <cstddef>
#include <cstdlib>
#include <new>
#include <typeinfo>

#include "scfa/core/containers/ReadArchive.h"
#include "scfa/core/containers/WriteArchive.h"
#include "moho/resource/CSimResources.h"
#include "moho/resource/ResourceReflectionHelpers.h"

#include "scfa/core/reflection/StaticInitPhase.h"

namespace
{
  [[nodiscard]] moho::CSimResourcesTypeInfo& AcquireCSimResourcesTypeInfo()
  {
    static moho::CSimResourcesTypeInfo sInstance;
    return sInstance;
  }

  /**
   * Writes one `scfa::RType` callback lane set for `CSimResources`
   * allocate/construct/delete/destruct behavior.
   */
  [[nodiscard]] moho::CSimResourcesTypeInfo* BindCSimResourcesTypeInfoCallbackLanes(
    moho::CSimResourcesTypeInfo* const typeInfo,
    const scfa::RType::new_ref_func_t newRefFunc,
    const scfa::RType::ctor_ref_func_t ctorRefFunc,
    const scfa::RType::delete_func_t deleteFunc,
    const scfa::RType::dtr_func_t dtrFunc
  ) noexcept
  {
    if (typeInfo == nullptr) {
      return nullptr;
    }

    (void)scfa::BindRTypeLifecycleCallbacks(typeInfo, newRefFunc, ctorRefFunc, deleteFunc, dtrFunc);
    return typeInfo;
  }

  [[nodiscard]] scfa::RRef MakeCSimResourcesRef(
    moho::CSimResources* const object
  )
  {
    scfa::RRef out{};
    out.mObj = object;
    out.mType = moho::resource_reflection::ResolveCSimResourcesType();
    return out;
  }

  struct CSimResourcesTypeInfoStartup
  {
    CSimResourcesTypeInfoStartup()
    {
      moho::register_CSimResourcesTypeInfo();
    }
  };

  [[maybe_unused]] CSimResourcesTypeInfoStartup gCSimResourcesTypeInfoStartup;
} // namespace

namespace moho
{
  CSimResourcesTypeInfo::CSimResourcesTypeInfo()
    : scfa::RType()
  {
    scfa::PreRegisterRType(typeid(CSimResources), this);
  }

  CSimResourcesTypeInfo::~CSimResourcesTypeInfo() = default;

  const char* CSimResourcesTypeInfo::GetName() const
  {
    return "CSimResources";
  }

  void CSimResourcesTypeInfo::Init()
  {
    size_ = sizeof(CSimResources);
    (void)BindCSimResourcesTypeInfoCallbackLanes(
      this,
      &CSimResourcesTypeInfo::NewRef,
      &CSimResourcesTypeInfo::CtrRef,
      &CSimResourcesTypeInfo::Delete,
      &CSimResourcesTypeInfo::Destruct
    );
    scfa::RType::Init();
    AddBase_ISimResources(this);
    Finish();
  }

  void CSimResourcesTypeInfo::AddBase_ISimResources(
    scfa::RType* const typeInfo
  )
  {
    resource_reflection::AddBase(typeInfo, resource_reflection::ResolveISimResourcesType());
  }

  scfa::RRef CSimResourcesTypeInfo::NewRef()
  {
    CSimResources* const object = CSimResources::Create();
    return MakeCSimResourcesRef(object);
  }

  scfa::RRef CSimResourcesTypeInfo::CtrRef(
    void* const objectPtr
  )
  {
    auto* const object = static_cast<CSimResources*>(objectPtr);
    if (object != nullptr) {
      new (object) CSimResources();
    }
    return MakeCSimResourcesRef(object);
  }

  void CSimResourcesTypeInfo::Delete(
    void* const objectPtr
  )
  {
    auto* const object = static_cast<CSimResources*>(objectPtr);
    if (object != nullptr) {
      delete object;
    }
  }

  void CSimResourcesTypeInfo::Destruct(
    void* const objectPtr
  )
  {
    auto* const object = static_cast<CSimResources*>(objectPtr);
    object->~CSimResources();
  }

  void register_CSimResourcesTypeInfo()
  {
    (void)AcquireCSimResourcesTypeInfo();
  }
} // namespace moho

// Phase-1 pre-registration: run these descriptor registrations ahead of
// every consumer that calls scfa::LookupRType. See StaticInitPhase.h.
SCFA_PREREGISTER_INIT(
  register_CSimResourcesTypeInfo_f091f7,
  moho::register_CSimResourcesTypeInfo
)
