// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
// Added in our engine implementation: where two height grids differ, as the parts of the terrain normal map a replay
// seek encodes again (src/moho/terrain/HeightDiff.h, ren_NormalMapDiff).

#include <cstdint>
#include <vector>

#include <gtest/gtest.h>

#include "moho/terrain/HeightDiff.h"

namespace
{
  struct Grids
  {
    std::int32_t width;
    std::int32_t height;
    std::vector<std::uint16_t> kept;
    std::vector<std::uint16_t> now;

    Grids(
      const std::int32_t w,
      const std::int32_t h
    )
      : width(w)
      , height(h)
      , kept(static_cast<std::size_t>(w) * h, 1000)
      , now(static_cast<std::size_t>(w) * h, 1000)
    {}

    void Change(
      const std::int32_t x,
      const std::int32_t z
    )
    {
      now[static_cast<std::size_t>(z) * width + x] += 7;
    }

    [[nodiscard]] bool Parts(
      std::vector<scfa::Rect2i>& out
    ) const
    {
      return moho::terrain::ChangedHeightParts(kept.data(), now.data(), width, height, out);
    }
  };
} // namespace

TEST(
  HeightDiff,
  SameHeightsGiveNoParts
)
{
  const Grids grids(129, 129);
  std::vector<scfa::Rect2i> parts;
  EXPECT_TRUE(grids.Parts(parts));
  EXPECT_TRUE(parts.empty());
}

TEST(
  HeightDiff,
  OneSampleGivesItsCellWithTheApron
)
{
  Grids grids(257, 257);
  grids.Change(40, 70);
  std::vector<scfa::Rect2i> parts;
  ASSERT_TRUE(grids.Parts(parts));
  ASSERT_EQ(parts.size(), 1u);
  EXPECT_EQ(parts[0].x0, 30);
  EXPECT_EQ(parts[0].z0, 62);
  EXPECT_EQ(parts[0].x1, 66);
  EXPECT_EQ(parts[0].z1, 98);
}

TEST(
  HeightDiff,
  ChangeInTheLastColumnIsFound
)
{
  // 129 samples: the last cell holds one column, and a run reaching it must still be closed
  Grids grids(129, 129);
  grids.Change(128, 10);
  std::vector<scfa::Rect2i> parts;
  ASSERT_TRUE(grids.Parts(parts));
  ASSERT_EQ(parts.size(), 1u);
  EXPECT_EQ(parts[0].x0, 126);
  EXPECT_EQ(parts[0].x1, 128);
  EXPECT_EQ(parts[0].z0, 0);
  EXPECT_EQ(parts[0].z1, 34);
}

TEST(
  HeightDiff,
  NeighbouringCellsInARowMerge
)
{
  Grids grids(257, 257);
  grids.Change(5, 100);
  grids.Change(40, 100);
  grids.Change(200, 100);
  std::vector<scfa::Rect2i> parts;
  ASSERT_TRUE(grids.Parts(parts));
  ASSERT_EQ(parts.size(), 2u);
  EXPECT_EQ(parts[0].x0, 0);
  EXPECT_EQ(parts[0].x1, 66);
  EXPECT_EQ(parts[1].x0, 190);
  EXPECT_EQ(parts[1].x1, 226);
}

TEST(
  HeightDiff,
  ChangesInSeparateRowsOfCellsGiveSeparateParts
)
{
  Grids grids(257, 257);
  grids.Change(10, 10);
  grids.Change(10, 200);
  std::vector<scfa::Rect2i> parts;
  ASSERT_TRUE(grids.Parts(parts));
  ASSERT_EQ(parts.size(), 2u);
  EXPECT_EQ(parts[0].z1, 34);
  EXPECT_EQ(parts[1].z0, 190);
}

TEST(
  HeightDiff,
  MoreThanAQuarterChangedAsksForTheWholeMap
)
{
  Grids grids(257, 257);
  // every cell of the first five rows of cells: 257 x 162 samples with the apron, over a quarter of 257 x 257
  for (std::int32_t z = 0; z < 160; z += 8) {
    for (std::int32_t x = 0; x < 257; x += 8) {
      grids.Change(x, z);
    }
  }
  std::vector<scfa::Rect2i> parts;
  EXPECT_FALSE(grids.Parts(parts));
  EXPECT_FALSE(parts.empty());
}

TEST(
  HeightDiff,
  EveryChangedSampleIsInsideAPart
)
{
  Grids grids(193, 97);
  const std::int32_t samples[][2] = {{0, 0}, {192, 96}, {31, 32}, {32, 31}, {150, 60}, {96, 0}};
  for (const auto& sample : samples) {
    grids.Change(sample[0], sample[1]);
  }
  std::vector<scfa::Rect2i> parts;
  (void)grids.Parts(parts);
  for (const auto& sample : samples) {
    bool inside = false;
    for (const scfa::Rect2i& part : parts) {
      inside = inside || (sample[0] >= part.x0 && sample[0] <= part.x1 && sample[1] >= part.z0 && sample[1] <= part.z1);
    }
    EXPECT_TRUE(inside) << sample[0] << "," << sample[1];
  }
}
