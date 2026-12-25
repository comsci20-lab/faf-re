// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#include "moho/misc/ThreadSafeCountedObjectTypeInfo.h"

#include <cstdlib>
#include <typeinfo>

#include "moho/misc/ThreadSafeCountedObject.h"
#include "scfa/core/reflection/StaticInitPhase.h"

namespace moho
{
  void register_ThreadSafeCountedObjectTypeInfo();
}

namespace
{
  [[nodiscard]] moho::ThreadSafeCountedObjectTypeInfo* AcquireThreadSafeCountedObjectTypeInfo()
  {
    static moho::ThreadSafeCountedObjectTypeInfo sInstance;
    return &sInstance;
  }

  struct ThreadSafeCountedObjectTypeInfoRegistration
  {
    ThreadSafeCountedObjectTypeInfoRegistration()
    {
      moho::register_ThreadSafeCountedObjectTypeInfo();
    }
  };

  ThreadSafeCountedObjectTypeInfoRegistration gThreadSafeCountedObjectTypeInfoRegistration;
} // namespace

namespace moho
{
  /**
   * Constructs the startup `ThreadSafeCountedObjectTypeInfo` object.
   */
  void register_ThreadSafeCountedObjectTypeInfo()
  {
    (void)AcquireThreadSafeCountedObjectTypeInfo();
  }

  /**
   * Constructs the descriptor and preregisters it for `ThreadSafeCountedObject`
   * RTTI lookup.
   */
  ThreadSafeCountedObjectTypeInfo::ThreadSafeCountedObjectTypeInfo()
    : scfa::RType()
  {
    scfa::PreRegisterRType(typeid(ThreadSafeCountedObject), this);
  }

  ThreadSafeCountedObjectTypeInfo::~ThreadSafeCountedObjectTypeInfo() = default;

  const char* ThreadSafeCountedObjectTypeInfo::GetName() const
  {
    return "ThreadSafeCountedObject";
  }

  void ThreadSafeCountedObjectTypeInfo::Init()
  {
    size_ = sizeof(ThreadSafeCountedObject);
    scfa::RType::Init();
    Finish();
  }
} // namespace moho

// Phase-1 pre-registration: run these descriptor registrations ahead of
// every consumer that calls scfa::LookupRType. See StaticInitPhase.h.
SCFA_PREREGISTER_INIT(
  register_ThreadSafeCountedObjectTypeInfo_c782a3,
  moho::register_ThreadSafeCountedObjectTypeInfo
)
