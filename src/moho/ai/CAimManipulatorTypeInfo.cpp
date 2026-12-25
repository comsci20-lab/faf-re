// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#include "moho/ai/CAimManipulatorTypeInfo.h"

#include <cstdint>
#include <cstdlib>
#include <new>
#include <typeinfo>

#include "moho/ai/CAimManipulator.h"
#include "moho/animation/IAniManipulator.h"

#include "scfa/core/reflection/StaticInitPhase.h"

namespace
{
  [[nodiscard]] moho::CAimManipulatorTypeInfo* AcquireCAimManipulatorTypeInfo()
  {
    static moho::CAimManipulatorTypeInfo sInstance;
    return &sInstance;
  }

  [[nodiscard]] scfa::RRef MakeCAimManipulatorRef(
    moho::CAimManipulator* const object
  )
  {
    return scfa::MakeRRef(object);
  }

} // namespace

namespace moho
{
  CAimManipulatorTypeInfo::CAimManipulatorTypeInfo()
    : scfa::RType()
  {
    scfa::PreRegisterRType(typeid(CAimManipulator), this);
  }

  CAimManipulatorTypeInfo::~CAimManipulatorTypeInfo() = default;

  const char* CAimManipulatorTypeInfo::GetName() const
  {
    return "CAimManipulator";
  }

  void CAimManipulatorTypeInfo::Init()
  {
    size_ = sizeof(moho::CAimManipulator);
    (void)scfa::BindRTypeLifecycleCallbacks(
      this,
      &CAimManipulatorTypeInfo::NewRef,
      &CAimManipulatorTypeInfo::CtrRef,
      &CAimManipulatorTypeInfo::Delete,
      &CAimManipulatorTypeInfo::Destruct
    );
    AddBase_IAniManipulator(this);
    scfa::RType::Init();
    Finish();
  }

  /**
   * Allocates and default-constructs one reflected aim manipulator.
   */
  scfa::RRef CAimManipulatorTypeInfo::NewRef()
  {
    return MakeCAimManipulatorRef(new CAimManipulator());
  }

  /**
   * Default-constructs supplied storage and returns its reflected reference.
   */
  scfa::RRef CAimManipulatorTypeInfo::CtrRef(
    void* const objectStorage
  )
  {
    CAimManipulator* const object = objectStorage ? ::new (objectStorage) CAimManipulator() : nullptr;
    return MakeCAimManipulatorRef(object);
  }

  /**
   * Deletes the reflected object through its virtual destructor.
   */
  void CAimManipulatorTypeInfo::Delete(
    void* const objectStorage
  )
  {
    delete static_cast<CAimManipulator*>(objectStorage);
  }

  /**
   * Runs the virtual destructor without releasing supplied storage.
   */
  void CAimManipulatorTypeInfo::Destruct(
    void* const objectStorage
  )
  {
    static_cast<CAimManipulator*>(objectStorage)->~CAimManipulator();
  }

  void CAimManipulatorTypeInfo::AddBase_IAniManipulator(
    scfa::RType* const typeInfo
  )
  {
    scfa::AddReflectedBase<moho::IAniManipulator>(typeInfo);
  }

  /**
   * Registers `CAimManipulator` RTTI startup owner and installs process-exit
   * cleanup for its static storage.
   */
  void register_CAimManipulatorTypeInfo()
  {
    (void)AcquireCAimManipulatorTypeInfo();
  }
} // namespace moho

// Phase-1 pre-registration: run these descriptor registrations ahead of
// every consumer that calls scfa::LookupRType. See StaticInitPhase.h.
SCFA_PREREGISTER_INIT(
  register_CAimManipulatorTypeInfo_9e43e8,
  moho::register_CAimManipulatorTypeInfo
)
