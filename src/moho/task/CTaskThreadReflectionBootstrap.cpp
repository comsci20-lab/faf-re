// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#include "moho/task/CTaskThread.h"

#include <cstddef>
#include <cstdlib>
#include <new>
#include <typeinfo>

#include "scfa/core/utils/Global.h"
#include "scfa/core/reflection/StaticInitPhase.h"

namespace
{
  bool gCTaskThreadTypeInfoPreregistered = false;

  [[nodiscard]] scfa::RType* InitializeCTaskThreadTypeInfoStorage()
  {
    static moho::CTaskThreadTypeInfo sInstance;
    if (!gCTaskThreadTypeInfoPreregistered) {
      scfa::PreRegisterRType(typeid(moho::CTaskThread), &sInstance);
      gCTaskThreadTypeInfoPreregistered = true;
    }

    return &sInstance;
  }

  [[nodiscard]] scfa::RType* InitializeCTaskStageTypeInfoStorage()
  {
    static moho::CTaskStageTypeInfo sInstance;
    return &sInstance;
  }

  struct CTaskThreadSerializerRegistration
  {
    CTaskThreadSerializerRegistration()
    {
      moho::register_CTaskThreadTypeInfo();
      moho::register_CTaskStageTypeInfo();
    }
  };

  CTaskThreadSerializerRegistration gCTaskThreadSerializerRegistration;
} // namespace

namespace moho
{
  /**
   * Materializes the startup `CTaskThreadTypeInfo` object.
   */
  void register_CTaskThreadTypeInfo()
  {
    (void)InitializeCTaskThreadTypeInfoStorage();
  }

  /**
   * Materializes the startup `CTaskStageTypeInfo` object.
   */
  void register_CTaskStageTypeInfo()
  {
    (void)InitializeCTaskStageTypeInfoStorage();
  }

} // namespace moho

// Phase-1 pre-registration: run these descriptor registrations ahead of
// every consumer that calls scfa::LookupRType. See StaticInitPhase.h.
SCFA_PREREGISTER_INIT(
  register_CTaskThreadTypeInfo_6a4218,
  moho::register_CTaskThreadTypeInfo
)
SCFA_PREREGISTER_INIT(
  register_CTaskStageTypeInfo_6a4218,
  moho::register_CTaskStageTypeInfo
)

SCFA_PREREGISTER_INIT(
  InitializeCTaskThreadTypeInfoStorage_6a4218,
  InitializeCTaskThreadTypeInfoStorage
)
