// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#include "moho/ui/EScrollTypeTypeInfo.h"

#include <utility>
#include <cstdint>
#include <typeinfo>

#include "scfa/core/reflection/Reflection.h"
#include "scfa/core/reflection/StaticInitPhase.h"

namespace
{
} // namespace

namespace moho
{
  /**
   * Constructs the static descriptor on first call; the constructor is what performs the `PreRegisterRType`, so one
   * construction is the whole registration.
   */
  scfa::REnumType* preregister_EScrollTypeTypeInfo()
  {
    static moho::EScrollTypeTypeInfo sInstance;
    return &sInstance;
  }

  /**
   * Preregisters the reflected `EScrollType` enum metadata.
   */
  EScrollTypeTypeInfo::EScrollTypeTypeInfo()
  {
    scfa::PreRegisterRType(typeid(EScrollType), this);
  }

  EScrollTypeTypeInfo::~EScrollTypeTypeInfo() = default;

  const char* EScrollTypeTypeInfo::GetName() const
  {
    return "EScrollType";
  }

  void EScrollTypeTypeInfo::Init()
  {
    size_ = sizeof(EScrollType);
    scfa::RType::Init();
    AddEnums();
    Finish();
  }

  void EScrollTypeTypeInfo::AddEnums()
  {
    mPrefix = "SCROLLTYPE_";

    AddEnum(StripPrefix("SCROLLTYPE_None"), std::to_underlying(SCROLLTYPE_None));
    AddEnum(StripPrefix("SCROLLTYPE_PingPong"), std::to_underlying(SCROLLTYPE_PingPong));
    AddEnum(StripPrefix("SCROLLTYPE_Manual"), std::to_underlying(SCROLLTYPE_Manual));
    AddEnum(StripPrefix("SCROLLTYPE_MotionDerived"), std::to_underlying(SCROLLTYPE_MotionDerived));
  }
} // namespace moho

namespace
{
  /**
   * The self-registering `PrimitiveSerHelper<EScrollType,int>` instantiation: it default-constructs
   * `scfa::SerHelperBase` and installs its vtable, and the template's own destructor covers the `atexit` unlink.
   * Its vtable slot 0 is shared with the dead `SerSaveLoadHelper<EScrollType>` sibling vtable, the same pattern as
   * ESquadClass/EThreatType.
   */
  scfa::PrimitiveSerHelper<moho::EScrollType, int> gEScrollTypePrimitiveSerializer;
} // namespace

// Phase-1 pre-registration: CTextureScroller caches the reflected EScrollType
// through scfa::LookupRType, so the descriptor must exist before that consumer
// runs. See StaticInitPhase.h.
SCFA_PREREGISTER_INIT(
  preregister_EScrollTypeTypeInfo_7771b0,
  moho::preregister_EScrollTypeTypeInfo
)
