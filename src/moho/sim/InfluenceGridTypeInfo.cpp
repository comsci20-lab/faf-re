// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#include "moho/sim/InfluenceGridTypeInfo.h"

#include "moho/sim/CInfluenceMap.h"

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
  scfa::RType* preregister_InfluenceGridTypeInfo()
  {
    static moho::InfluenceGridTypeInfo sInstance;
    return &sInstance;
  }

  InfluenceGridTypeInfo::InfluenceGridTypeInfo()
    : scfa::RType()
  {
    scfa::PreRegisterRType(typeid(InfluenceGrid), this);
  }

  InfluenceGridTypeInfo::~InfluenceGridTypeInfo() = default;

  const char* InfluenceGridTypeInfo::GetName() const
  {
    return "InfluenceGrid";
  }

  void InfluenceGridTypeInfo::Init()
  {
    size_ = sizeof(InfluenceGrid);
    scfa::RType::Init();
    Finish();
  }
} // namespace moho

// Phase-1 pre-registration: InfluenceGridSerializer and CInfluenceMap resolve
// InfluenceGrid through scfa::LookupRType, so the descriptor must exist before
// those consumers run. See StaticInitPhase.h.
SCFA_PREREGISTER_INIT(
  preregister_InfluenceGridTypeInfo_717bb0,
  moho::preregister_InfluenceGridTypeInfo
)
