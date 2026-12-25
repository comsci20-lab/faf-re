// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
// Engine addition (#262): fa::FloorToIntX87, CeilToIntX87 and RoundToInt (legacy/math/X87Math.h) against
// integer arithmetic on the float's bits.

#include "tests/x87_soft/X87Reference.h"

#include "legacy/math/X87Math.h"

#include <gtest/gtest.h>

namespace
{
  using x87ref::IntegerRounding;
  using x87ref::ToInt32;

  constexpr std::uint32_t kSign = 0x80000000;

  /// Both conversions the engine can select (`fa::gSseIntRounding`; one path where the target has no SSE).
  class X87Integer : public testing::TestWithParam<bool>
  {
  protected:
    X87Integer()
      : mKept(fa::gSseIntRounding)
    {
      fa::gSseIntRounding = GetParam();
    }
    ~X87Integer() override
    {
      fa::gSseIntRounding = mKept;
    }

    static void Check(
      const std::uint32_t bits
    )
    {
      const float value = std::bit_cast<float>(bits);
      ASSERT_EQ(fa::FloorToIntX87(value), ToInt32(bits, IntegerRounding::Down)) << value;
      ASSERT_EQ(fa::CeilToIntX87(value), ToInt32(bits, IntegerRounding::Up)) << value;
      ASSERT_EQ(fa::RoundToInt(value), ToInt32(bits, IntegerRounding::NearestEven)) << value;
    }

  private:
    bool mKept;
  };
} // namespace

INSTANTIATE_TEST_SUITE_P(SseIntRounding, X87Integer, testing::Bool());

/// Every exponent, infinity's too, at the fractions around whole numbers and halves.
TEST_P(
  X87Integer,
  EveryBinade
)
{
  for (std::uint32_t biased = 0; biased < 256; ++biased) {
    for (int bit = 0; bit < 23; ++bit) {
      const std::uint32_t half = 1u << bit;
      for (const std::uint32_t fraction : {0u, half - 1, half, half + 1, 2 * half - 1, 0x7FFFFFu, 0x7FFFFFu ^ half}) {
        if (biased == 255 && (fraction & 0x7FFFFF) != 0) {
          continue; // NaNs are below
        }
        Check(biased << 23 | (fraction & 0x7FFFFF));
        Check(kSign | biased << 23 | (fraction & 0x7FFFFF));
        if (HasFatalFailure()) {
          return;
        }
      }
    }
  }
}

/// Whole numbers, halves and their neighbours; the last floats inside int32 and the first outside.
TEST_P(
  X87Integer,
  WholeNumbersHalvesAndTheRangesEnds
)
{
  const auto around = [](const float value) {
    const auto bits = std::bit_cast<std::uint32_t>(value);
    Check(bits);
    Check(bits + 1);
    Check(bits - 1);
  };
  for (int twice = 1; twice <= 2048; ++twice) {
    around(static_cast<float>(twice) * 0.5f);
    around(static_cast<float>(twice) * -0.5f);
  }
  around(0x1p23f);
  around(0x1p31f);
  around(-0x1p31f);
  Check(0);
  Check(kSign);
  EXPECT_EQ(fa::FloorToIntX87(-0x1p-149f), -1);
  EXPECT_EQ(fa::CeilToIntX87(0x1p-149f), 1);
  EXPECT_EQ(fa::FloorToIntX87(0x1.fffffep30f), 0x7FFFFF80);
  EXPECT_EQ(fa::CeilToIntX87(0x1p31f), INT_MIN);
}

/// `fistp` stores the integer indefinite for a NaN; the floor then borrows one, its compare being unordered.
TEST_P(
  X87Integer,
  NaNs
)
{
  for (const std::uint32_t bits : {0x7FC00000u, 0xFFC00000u, 0x7F800001u, 0xFFFFFFFFu}) {
    const float value = std::bit_cast<float>(bits);
    EXPECT_EQ(fa::FloorToIntX87(value), INT_MAX);
    EXPECT_EQ(fa::CeilToIntX87(value), INT_MIN);
    EXPECT_EQ(fa::RoundToInt(value), INT_MIN);
  }
}
