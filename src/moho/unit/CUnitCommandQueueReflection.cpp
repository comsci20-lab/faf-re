// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#include "moho/unit/CUnitCommandQueueReflection.h"

#include <typeinfo>

#include "moho/unit/Broadcaster.h"
#include "moho/unit/CUnitCommandQueue.h"
#include "scfa/core/reflection/StaticInitPhase.h"

namespace
{
  [[nodiscard]] moho::CUnitCommandQueueTypeInfo* AcquireCUnitCommandQueueTypeInfo()
  {
    static moho::CUnitCommandQueueTypeInfo sInstance;
    return &sInstance;
  }

} // namespace

namespace moho
{
  CUnitCommandQueueTypeInfo::CUnitCommandQueueTypeInfo()
    : scfa::RType()
  {
    scfa::PreRegisterRType(typeid(CUnitCommandQueue), this);
  }

  CUnitCommandQueueTypeInfo::~CUnitCommandQueueTypeInfo() = default;

  const char* CUnitCommandQueueTypeInfo::GetName() const
  {
    return "CUnitCommandQueue";
  }

  void CUnitCommandQueueTypeInfo::Init()
  {
    size_ = sizeof(CUnitCommandQueue);
    scfa::RType::Init();
    AddBase_Broadcaster_EUnitCommandQueueStatus(this);
    Finish();
  }

  void CUnitCommandQueueTypeInfo::AddBase_Broadcaster_EUnitCommandQueueStatus(
    scfa::RType* const typeInfo
  )
  {
    scfa::RType* baseType = register_Broadcaster_EUnitCommandQueueStatus_RType();
    if (baseType == nullptr) {
      baseType = scfa::LookupRType(typeid(Broadcaster<EUnitCommandQueueStatus>));
    }

    scfa::AddReflectedBaseType(typeInfo, baseType);
  }

  void register_CUnitCommandQueueTypeInfo()
  {
    (void)AcquireCUnitCommandQueueTypeInfo();
  }
} // namespace moho

// Phase-1 pre-registration: run these descriptor registrations ahead of
// every consumer that calls scfa::LookupRType. See StaticInitPhase.h.
SCFA_PREREGISTER_INIT(
  register_CUnitCommandQueueTypeInfo_856820,
  moho::register_CUnitCommandQueueTypeInfo
)

namespace moho
{
  struct CUnitCommandQueueConstruct : scfa::SerConstructHelper<CUnitCommandQueue>
  {};

  struct CUnitCommandQueueSaveConstruct : scfa::SerSaveConstructHelper<CUnitCommandQueue>
  {};

  struct CUnitCommandQueueSerializer : scfa::SerSaveLoadHelper<CUnitCommandQueue>
  {};
} // namespace moho

namespace
{
  moho::CUnitCommandQueueConstruct gCUnitCommandQueueConstruct;

  moho::CUnitCommandQueueSaveConstruct gCUnitCommandQueueSaveConstruct;

  moho::CUnitCommandQueueSerializer gCUnitCommandQueueSerializer;
} // namespace
