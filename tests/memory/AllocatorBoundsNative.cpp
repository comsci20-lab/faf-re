// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
// x86 allocator bounds on real reservations. The cases live in Global.cpp's own object
// (AllocatorBoundsNative.inl). Each case reserves address space for the whole process, so ctest
// runs one per process with --gtest_filter (tests/memory/CMakeLists.txt). A case that can't get
// its fixture exits 77, which fails the run on purpose.

#include <gtest/gtest.h>

extern "C" int ScfaRunAllocatorBoundsCase(const char* mode);

TEST(
  AllocatorBounds,
  Normal
)
{
  EXPECT_EQ(ScfaRunAllocatorBoundsCase("normal"), 0);
}
TEST(
  AllocatorBounds,
  Low
)
{
  EXPECT_EQ(ScfaRunAllocatorBoundsCase("low"), 0);
}
TEST(
  AllocatorBounds,
  High
)
{
  EXPECT_EQ(ScfaRunAllocatorBoundsCase("high"), 0);
}
TEST(
  AllocatorBounds,
  Map
)
{
  EXPECT_EQ(ScfaRunAllocatorBoundsCase("map"), 0);
}
TEST(
  AllocatorBounds,
  Separate
)
{
  EXPECT_EQ(ScfaRunAllocatorBoundsCase("separate"), 0);
}
