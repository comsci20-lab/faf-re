// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
// The Linux client's own hypot and hypotf (src/platform/posix/GlibcHypot.cpp) reach glibc's, and not themselves.

#include <cmath>
#include <limits>
#include <gtest/gtest.h>

TEST(
  GlibcHypot,
  TwoNumbersGiveTheirLength
)
{
  // volatile: the compiler works out a hypot of constants itself.
  volatile double x = 3.0;
  volatile double y = 4.0;
  volatile float xf = 5.0f;
  volatile float yf = 12.0f;
  EXPECT_EQ(std::hypot(x, y), 5.0);
  EXPECT_EQ(std::hypot(xf, yf), 13.0f);
}

TEST(
  GlibcHypot,
  LargeNumbersDoNotOverflow
)
{
  volatile double x = 3.0e200;
  volatile double y = 4.0e200;
  EXPECT_DOUBLE_EQ(std::hypot(x, y), 5.0e200);
  volatile float inf = std::numeric_limits<float>::infinity();
  volatile float nan = std::numeric_limits<float>::quiet_NaN();
  EXPECT_TRUE(std::isinf(std::hypot(inf, nan)));
}
