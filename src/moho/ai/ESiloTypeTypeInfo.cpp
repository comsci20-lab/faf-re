// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#include "moho/ai/ESiloTypeTypeInfo.h"

#include <cstdlib>
#include <cstdint>
#include <new>
#include <typeinfo>
#include "scfa/core/reflection/StaticInitPhase.h"

namespace
{
  [[nodiscard]] moho::ESiloTypeTypeInfo* AcquireESiloTypeTypeInfo()
  {
    static moho::ESiloTypeTypeInfo sInstance;
    return &sInstance;
  }

  // singleton (self-registering via `__xc_a`; see ESiloTypeTypeInfo.h for the
  // real-ctor/atexit-target/dead-duplicate evidence).
  /**
   * A third writer for the same global's storage address -- the same dead sibling-writer pattern
   * documented for `EAlliance`/`ELayer`/`EVisibilityMode`/`ESquadClass`/`EThreatType` on the
   * `PrimitiveSerHelper` template itself (see `Reflection.h`); there is no real
   * `SerSaveLoadHelper<ESiloType>` instance. The template's own destructor covers the unlink.
   */
  scfa::PrimitiveSerHelper<moho::ESiloType, int> gESiloTypePrimitiveSerializer;
} // namespace

namespace moho
{
  ESiloTypeTypeInfo::~ESiloTypeTypeInfo() = default;

  const char* ESiloTypeTypeInfo::GetName() const
  {
    return "ESiloType";
  }

  void ESiloTypeTypeInfo::Init()
  {
    size_ = sizeof(ESiloType);
    scfa::RType::Init();
    Finish();
  }

  scfa::REnumType* preregister_ESiloTypeTypeInfo()
  {
    ESiloTypeTypeInfo* const typeInfo = AcquireESiloTypeTypeInfo();
    scfa::PreRegisterRType(typeid(ESiloType), typeInfo);
    return typeInfo;
  }

  void register_ESiloTypeTypeInfo()
  {
    (void)preregister_ESiloTypeTypeInfo();
  }
} // namespace moho

namespace
{
  struct ESiloTypeTypeInfoBootstrap
  {
    ESiloTypeTypeInfoBootstrap()
    {
      moho::register_ESiloTypeTypeInfo();
    }
  };

  [[maybe_unused]] ESiloTypeTypeInfoBootstrap gESiloTypeTypeInfoBootstrap;
} // namespace

// Phase-1 pre-registration: run these descriptor registrations ahead of
// every consumer that calls scfa::LookupRType. See StaticInitPhase.h.
SCFA_PREREGISTER_INIT(
  register_ESiloTypeTypeInfo_9672e7,
  moho::register_ESiloTypeTypeInfo
)

SCFA_PREREGISTER_INIT(
  preregister_ESiloTypeTypeInfo_9672e7,
  moho::preregister_ESiloTypeTypeInfo
)
