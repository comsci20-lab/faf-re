// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#include "moho/sim/SThreatTypeInfo.h"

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
  scfa::RType* preregister_SThreatTypeInfo()
  {
    static moho::SThreatTypeInfo sInstance;
    return &sInstance;
  }

  SThreatTypeInfo::SThreatTypeInfo()
    : scfa::RType()
  {
    scfa::PreRegisterRType(typeid(SThreat), this);
  }

  SThreatTypeInfo::~SThreatTypeInfo() = default;

  const char* SThreatTypeInfo::GetName() const
  {
    return "SThreat";
  }

  void SThreatTypeInfo::Init()
  {
    size_ = sizeof(SThreat);
    scfa::RType::Init();
    Finish();
  }
} // namespace moho

// Phase-1 pre-registration: CInfluenceMap caches SThreat::sType through
// scfa::LookupRType, so the descriptor must exist before that consumer runs.
// See StaticInitPhase.h.
SCFA_PREREGISTER_INIT(
  preregister_SThreatTypeInfo_7179b0,
  moho::preregister_SThreatTypeInfo
)
