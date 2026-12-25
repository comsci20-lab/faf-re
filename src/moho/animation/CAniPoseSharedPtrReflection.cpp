// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#include "moho/animation/CAniPoseSharedPtrReflection.h"

#include "moho/animation/CAniPose.h"
#include "scfa/core/reflection/StaticInitPhase.h"

namespace scfa
{
  scfa::RType* preregister_SharedPtrCAniPoseTypeStartup()
  {
    static RSharedPointerType<moho::CAniPose> sType;
    return &sType;
  }
} // namespace scfa

// Phase-1 pre-registration: run these descriptor registrations ahead of
// every consumer that calls scfa::LookupRType. See StaticInitPhase.h.
SCFA_PREREGISTER_INIT(
  preregister_SharedPtrCAniPoseTypeStartup_4971d6,
  scfa::preregister_SharedPtrCAniPoseTypeStartup
)
