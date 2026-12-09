// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. No license is granted; see LEGAL.md.
// Engine addition: the POSIX GetProcessAffinityMask reports the system mask as Windows does: a
// superset of the process's set that doesn't follow it. The online CPU list is read once; narrowing
// the process with SetProcessAffinityMask must change the process mask alone.

#include <gtest/gtest.h>

#include <Windows.h>

TEST(
  Win32ShimAffinity,
  TheSystemMaskHoldsTheProcessSet
)
{
  DWORD_PTR process = 0;
  DWORD_PTR system = 0;
  ASSERT_TRUE(GetProcessAffinityMask(GetCurrentProcess(), &process, &system));
  ASSERT_NE(process, 0u);
  EXPECT_EQ(system & process, process);

  DWORD_PTR processAgain = 0;
  DWORD_PTR systemAgain = 0;
  ASSERT_TRUE(GetProcessAffinityMask(GetCurrentProcess(), &processAgain, &systemAgain));
  EXPECT_EQ(processAgain, process);
  EXPECT_EQ(systemAgain, system);
}

TEST(
  Win32ShimAffinity,
  ANarrowedProcessSetKeepsTheSystemMask
)
{
  DWORD_PTR process = 0;
  DWORD_PTR system = 0;
  ASSERT_TRUE(GetProcessAffinityMask(GetCurrentProcess(), &process, &system));
  ASSERT_NE(process, 0u);

  // The lowest CPU of the process's set; restored at the end.
  const DWORD_PTR one = process & (~process + 1u);
  ASSERT_TRUE(SetProcessAffinityMask(GetCurrentProcess(), one));

  DWORD_PTR narrowed = 0;
  DWORD_PTR systemNarrowed = 0;
  ASSERT_TRUE(GetProcessAffinityMask(GetCurrentProcess(), &narrowed, &systemNarrowed));
  EXPECT_EQ(narrowed, one);
  EXPECT_EQ(systemNarrowed, system);

  ASSERT_TRUE(SetProcessAffinityMask(GetCurrentProcess(), process));
  DWORD_PTR restored = 0;
  DWORD_PTR systemRestored = 0;
  ASSERT_TRUE(GetProcessAffinityMask(GetCurrentProcess(), &restored, &systemRestored));
  EXPECT_EQ(restored, process);
  EXPECT_EQ(systemRestored & restored, restored);
}
