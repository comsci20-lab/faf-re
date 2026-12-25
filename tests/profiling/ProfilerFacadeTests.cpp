// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#include "scfa/core/profiling/Profiler.h"
#include <gtest/gtest.h>
#include <string>

TEST(
  Existing_ProfilerFacade,
  FacadeMacros
)
{
  SCFA_PROFILE_FRAME("TestFrame");
  SCFA_PROFILE_FRAME_DEFAULT();
  {
    SCFA_PROFILE_ZONE();
    SCFA_PROFILE_ZONE_NAMED("TestZone");
    const char* tag = "info";
    SCFA_PROFILE_ZONE_TEXT(tag, 4);
  }
  SCFA_PROFILE_SET_THREAD_NAME("MainTestThread");

  // Verify macros produce valid expressions in conditionals
  if (true)
    SCFA_PROFILE_ZONE_NAMED("TrueBranch");
  else
    SCFA_PROFILE_ZONE_NAMED("FalseBranch");

  SUCCEED();
}
