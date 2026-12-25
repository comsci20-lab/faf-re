// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
// The terrain height in float operations (moho/sim/HeightInterpolation.h) against the exact x87 model. A difference
// here is a different ground height on some machines, which desyncs games.

#include "legacy/math/X87Soft.h"
#include "moho/sim/HeightInterpolation.h"

#include <gtest/gtest.h>

#include <array>
#include <bit>
#include <cmath>
#include <cstdint>
#include <random>

namespace
{
  using moho::height::Sample;

  constexpr std::array<std::uint16_t, 7> kHeights{0, 1, 2, 32767, 32768, 65534, 65535};
  constexpr std::array<float, 10> kFractions{
    0.0f,
    0x1p-32f,
    0x1.000002p-32f,
    0x1.fffffep-32f,
    0x1p-24f,
    0x1.555556p-2f,
    0.5f,
    0x1.000002p-1f,
    0x1.fffffep-1f,
    1.0f
  };

  float Height(
    const std::uint16_t sample
  )
  {
    return static_cast<float>(sample) * 0.0078125f;
  }

  void ExpectExact(
    const Sample& s,
    const float top
  )
  {
    ASSERT_TRUE(moho::height::FloatsRoundAlike(s)) << s.fracX << ' ' << s.fracZ;
    const float height = moho::height::InterpolateInFloat(s);
    const float exact = fa::x87::testing::BilinearHeightExact(s.h00, s.h01, s.h10, s.h11, s.fracX, s.fracZ);
    ASSERT_EQ(std::bit_cast<std::uint32_t>(height), std::bit_cast<std::uint32_t>(exact))
      << std::hexfloat << s.h00 << ' ' << s.h01 << ' ' << s.h10 << ' ' << s.h11 << ' ' << s.fracX << ' ' << s.fracZ;
    const float difference =
      fa::x87::testing::SubtractBilinearHeightExact(top, s.h00, s.h01, s.h10, s.h11, s.fracX, s.fracZ);
    ASSERT_EQ(std::bit_cast<std::uint32_t>(top - height), std::bit_cast<std::uint32_t>(difference))
      << std::hexfloat << top << " less the height of " << s.h00 << ' ' << s.h01 << ' ' << s.h10 << ' ' << s.h11 << ' '
      << s.fracX << ' ' << s.fracZ;
  }
} // namespace

TEST(
  HeightInterpolation,
  ExtremeHeightsAndFractionsMatchTheX87
)
{
  for (const auto h00 : kHeights) {
    for (const auto h01 : kHeights) {
      for (const auto h10 : kHeights) {
        for (const auto h11 : kHeights) {
          for (const float fracX : kFractions) {
            for (const float fracZ : kFractions) {
              ExpectExact({Height(h00), Height(h01), Height(h10), Height(h11), fracX, fracZ}, Height(h10));
              if (HasFatalFailure()) {
                return;
              }
            }
          }
        }
      }
    }
  }
}

TEST(
  HeightInterpolation,
  RandomTerrainMatchesTheX87
)
{
  std::mt19937_64 random{20261221};
  const auto fraction = [&random] {
    const float mantissa = 1.0f + static_cast<float>(random() & 0x7FFFFFu) * 0x1p-23f;
    return std::ldexp(mantissa, -1 - static_cast<int>(random() % 32));
  };
  for (int i = 0; i < 1'000'000; ++i) {
    const auto base = static_cast<std::uint16_t>(random());
    // Neighbors on real maps are close, so most differences are small.
    const auto near = [&] {
      return Height(static_cast<std::uint16_t>(base + random() % 257 - 128));
    };
    const float top = near();
    ExpectExact({near(), near(), near(), near(), fraction(), fraction()}, top);
    if (HasFatalFailure()) {
      return;
    }
  }
}

TEST(
  HeightInterpolation,
  FractionsOutsideTheProofTakeTheOriginalRoutine
)
{
  for (const float outside : {0x1.fffffep-33f, 0x1p-149f, -0x1p-24f, 0x1.000002p0f, 0x1p31f, HUGE_VALF, NAN}) {
    EXPECT_FALSE(moho::height::FloatsRoundAlike({0.0f, 1.0f, 2.0f, 3.0f, outside, 0.5f})) << outside;
    EXPECT_FALSE(moho::height::FloatsRoundAlike({0.0f, 1.0f, 2.0f, 3.0f, 0.5f, outside})) << outside;
  }
  // Here a float operation gives other bits, so both functions of the terrain have to ask the original routine.
  const Sample s{0.0f, 0.0f, 0x1.fcp-1f, 0x1.fcp-1f, std::bit_cast<float>(0x00400031u), 0.0f};
  const auto bits = [](const float value) {
    return std::bit_cast<std::uint32_t>(value);
  };
  const float exact = fa::x87::testing::BilinearHeightExact(s.h00, s.h01, s.h10, s.h11, s.fracX, s.fracZ);
  ASSERT_NE(bits(moho::height::InterpolateInFloat(s)), bits(exact));
  EXPECT_EQ(bits(moho::height::Interpolate(s)), bits(exact));
  const float difference =
    fa::x87::testing::SubtractBilinearHeightExact(0.0f, s.h00, s.h01, s.h10, s.h11, s.fracX, s.fracZ);
  ASSERT_NE(bits(0.0f - moho::height::InterpolateInFloat(s)), bits(difference));
  EXPECT_EQ(bits(moho::height::SubtractFrom(0.0f, s)), bits(difference));
}
