// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. No license is granted; see LEGAL.md.
// The cell `Camera_Cursor_OCell` shows (moho/ui/CursorCell.h). Expected values follow retail 0x0086F1C0..0x0086F1FD:
// `fistp` of `x - 0.5` and `z - 0.5` (round to nearest, ties to even), then `movsx` of the low 16 bits.

#include <limits>

#include <gtest/gtest.h>

#include "moho/ui/CursorCell.h"

namespace
{
  using moho::CursorOccupancyCell;

  TEST(
    CursorCell,
    RoundsToNearestWhereTruncationWouldGoOneLower
  )
  {
    // 9.197 - 0.5 = 8.697: retail gives 9, a truncating cast gives 8.
    EXPECT_EQ(CursorOccupancyCell(661.68f, 9.197f).z, 9);
    EXPECT_EQ(CursorOccupancyCell(661.68f, 9.197f).x, 661);
  }

  TEST(
    CursorCell,
    HalfwayValuesGoToTheEvenNeighbour
  )
  {
    EXPECT_EQ(CursorOccupancyCell(11.0f, 12.0f).x, 10); // 10.5
    EXPECT_EQ(CursorOccupancyCell(11.0f, 12.0f).z, 12); // 11.5
  }

  TEST(
    CursorCell,
    NegativeValuesRoundToNearest
  )
  {
    EXPECT_EQ(CursorOccupancyCell(-0.3f, 0.2f).x, -1); // -0.8
    EXPECT_EQ(CursorOccupancyCell(-0.3f, 0.2f).z, 0);  // -0.3
  }

  TEST(
    CursorCell,
    KeepsTheLow16BitsSignExtended
  )
  {
    // 39999.5 rounds to 40000 (even); its low 16 bits read as -25536.
    EXPECT_EQ(CursorOccupancyCell(40000.0f, 0.5f).x, -25536);
  }

  TEST(
    CursorCell,
    OutsideTheIntRangeGivesZero
  )
  {
    // `fistp` stores the integer indefinite 0x80000000 for 3e9; a 64-bit lrint would keep the value's own bits.
    EXPECT_EQ(CursorOccupancyCell(3.0e9f, 0.5f).x, 0);
  }

  TEST(
    CursorCell,
    NanGivesZeroLikeTheX87IntegerIndefinite
  )
  {
    // The cursor over the sky: `fistp` stores 0x80000000, whose low 16 bits are 0.
    const float nan = std::numeric_limits<float>::quiet_NaN();
    EXPECT_EQ(CursorOccupancyCell(nan, nan).x, 0);
    EXPECT_EQ(CursorOccupancyCell(nan, nan).z, 0);
  }
} // namespace
