// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
// Added in our engine implementation: platform::UseBaselineCrtMath, which the client, headless and server mains
// call, turns the Windows x64 C runtime's FMA3 path off, so its math functions give the same bits on processors with
// and without FMA3.

#include "platform/FpControl.h"

#include <gtest/gtest.h>

#include <cmath>

TEST(
  CrtMathPath,
  BaselinePathAfterUseBaselineCrtMath
)
{
#if SCFA_PLATFORM_WINDOWS && SCFA_ARCH_X64
  const int saved = _get_FMA3_enable();
  (void)_set_FMA3_enable(1);
  if (_get_FMA3_enable() == 0) {
    GTEST_SKIP() << "this processor has no FMA3, so the C runtime has only its baseline path";
  }
  platform::UseBaselineCrtMath();
  EXPECT_EQ(_get_FMA3_enable(), 0);
  (void)_set_FMA3_enable(saved);
#else
  GTEST_SKIP() << "only the Windows x64 C runtime has an FMA3 path";
#endif
}
