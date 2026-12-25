// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#include "moho/render/EmitterTypeTypeInfo.h"

#include <cstddef>
#include <cstdint>
#include <cstdlib>
#include <new>
#include <typeinfo>

#include "scfa/core/containers/ReadArchive.h"
#include "scfa/core/containers/WriteArchive.h"
#include "scfa/core/utils/Global.h"
#include "moho/render/EmitterType.h"
#include "scfa/core/reflection/StaticInitPhase.h"

namespace
{
  /**
   * Default-constructs the `scfa::SerHelperBase` base (which self-links this
   * helper onto the process-global pending-helper list) and binds the load/save
   * callback fields; `Init()` is dispatched later, from
   * `scfa::SerHelperBase::InitNewHelpers`.
   *
   * Previously modeled in this file as a hand-rolled
   * `{ void* mVtable; SerHelperBase* mHelperNext, mHelperPrev; ... }` POD plus
   * manual `InitializeHelperNode`/`UnlinkHelperNode` splicing and an eager
   * `register_EmitterTypePrimitiveSerializer()` bootstrap call -- none of which
   * the real binary does; `SerHelperBase`'s own ctor performs the real
   * self-registration onto the pending-helper list.
   */
  scfa::PrimitiveSerHelper<moho::EmitterType, int> gEmitterTypePrimitiveSerializer;

  [[nodiscard]] moho::EmitterTypeTypeInfo* AcquireEmitterTypeTypeInfo()
  {
    static moho::EmitterTypeTypeInfo sInstance;
    return &sInstance;
  }

} // namespace

namespace moho
{
  EmitterTypeTypeInfo::~EmitterTypeTypeInfo() = default;

  /**
   * Returns the reflection type name literal for EmitterType.
   */
  const char* EmitterTypeTypeInfo::GetName() const
  {
    return "EmitterType";
  }

  /**
   * Writes enum width and finalizes metadata.
   */
  void EmitterTypeTypeInfo::Init()
  {
    size_ = sizeof(EmitterType);
    scfa::RType::Init();
    Finish();
  }

  /**
   * Constructs/preregisters startup RTTI metadata for `moho::EmitterType`.
   */
  scfa::RType* register_EmitterTypeTypeInfo_00()
  {
    EmitterTypeTypeInfo* const typeInfo = AcquireEmitterTypeTypeInfo();
    scfa::PreRegisterRType(typeid(EmitterType), typeInfo);
    return typeInfo;
  }

  /**
   * Registers `EmitterType` RTTI bootstrap and installs process-exit cleanup.
   */
  void register_EmitterTypeTypeInfo()
  {
    (void)register_EmitterTypeTypeInfo_00();
  }
} // namespace moho

namespace
{
  struct EmitterTypeTypeInfoBootstrap
  {
    EmitterTypeTypeInfoBootstrap()
    {
      (void)moho::register_EmitterTypeTypeInfo();
    }
  };

  [[maybe_unused]] EmitterTypeTypeInfoBootstrap gEmitterTypeTypeInfoBootstrap;
} // namespace

// Phase-1 pre-registration: run these descriptor registrations ahead of
// every consumer that calls scfa::LookupRType. See StaticInitPhase.h.
SCFA_PREREGISTER_INIT(
  register_EmitterTypeTypeInfo_00_78818e,
  moho::register_EmitterTypeTypeInfo_00
)
