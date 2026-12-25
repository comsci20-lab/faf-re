// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
// Added in our engine implementation (sim_SseIntRounding): the SSE conversions against the x87 ones they replace,
// bit for bit, on every 251st float bit pattern and on edge values (SCFA_SSEINT_STRIDE=1 walks all 2^32 patterns).

#include "legacy/math/X87Math.h"

#include <gtest/gtest.h>

#include <bit>
#include <cmath>
#include <cstdint>
#include <cstdlib>
#include <cstring>
#include <limits>

namespace
{
  struct ScopedSwitch
  {
    bool& mFlag;
    bool mSaved;
    ScopedSwitch(
      bool& flag,
      const bool value
    )
      : mFlag(flag)
      , mSaved(flag)
    {
      mFlag = value;
    }
    ~ScopedSwitch()
    {
      mFlag = mSaved;
    }
  };

  struct IntResults
  {
    std::int32_t round;
    std::int32_t floor;
    std::int32_t ceil;
  };

  IntResults Convert(
    const float value,
    const bool sse
  )
  {
    const ScopedSwitch scoped(fa::gSseIntRounding, sse);
    return {fa::RoundToInt(value), fa::FloorToIntX87(value), fa::CeilToIntX87(value)};
  }

  void ExpectSameConversion(
    const std::uint32_t bits
  )
  {
    const float value = std::bit_cast<float>(bits);
    const IntResults x87 = Convert(value, false);
    const IntResults sse = Convert(value, true);
    ASSERT_EQ(x87.round, sse.round) << "RoundToInt of 0x" << std::hex << bits;
    ASSERT_EQ(x87.floor, sse.floor) << "FloorToIntX87 of 0x" << std::hex << bits;
    ASSERT_EQ(x87.ceil, sse.ceil) << "CeilToIntX87 of 0x" << std::hex << bits;
  }
} // namespace

TEST(
  SimKernels,
  SseIntRoundingMatchesX87
)
{
  const float edges[] = {
    0.0f,
    -0.0f,
    0.5f,
    -0.5f,
    1.5f,
    -1.5f,
    2.5f,
    -2.5f,
    0.49999997f,
    -0.49999997f,
    8388607.5f,
    -8388607.5f,
    16777216.0f,
    2147483520.0f,
    -2147483520.0f,
    2147483648.0f,
    -2147483648.0f,
    4294967296.0f,
    -4294967296.0f,
    std::numeric_limits<float>::infinity(),
    -std::numeric_limits<float>::infinity(),
    std::numeric_limits<float>::quiet_NaN(),
    -std::numeric_limits<float>::quiet_NaN(),
    std::numeric_limits<float>::denorm_min(),
    -std::numeric_limits<float>::denorm_min(),
    std::numeric_limits<float>::max(),
    -std::numeric_limits<float>::max()
  };
  for (const float edge : edges) {
    ExpectSameConversion(std::bit_cast<std::uint32_t>(edge));
  }
  std::uint64_t stride = 251u;
  if (const char* const env = std::getenv("SCFA_SSEINT_STRIDE"); env != nullptr && std::atoi(env) > 0) {
    stride = static_cast<std::uint64_t>(std::atoi(env));
  }
  for (std::uint64_t bits = 0u; bits <= 0xFFFFFFFFull; bits += stride) {
    ExpectSameConversion(static_cast<std::uint32_t>(bits));
  }
}
