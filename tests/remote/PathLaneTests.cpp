// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
// Issue #795: the path lane (src/remote/wire/PathLane.h): its bytes, the server's per-client sender (changes only, an
// empty path for a unit that lost its own, everything again after a fresh view) and the corners kept of a route.

#include <cstdint>
#include <vector>

#include <gtest/gtest.h>

#include "remote/wire/PathLane.h"

namespace
{
  using scfa::remote::wire::CPathLaneSender;
  using scfa::remote::wire::kMostPathPoints;
  using scfa::remote::wire::PathCorners;
  using scfa::remote::wire::PathPointWorld;
  using scfa::remote::wire::QuantizePathPoint;
  using scfa::remote::wire::ReadPathLane;
  using scfa::remote::wire::SPathLane;
  using scfa::remote::wire::SPathPoint;
  using scfa::remote::wire::SUnitPath;
  using scfa::remote::wire::WritePathLane;
} // namespace

TEST(
  PathLane,
  RoundTripsPathsAndClears
)
{
  SPathLane lane;
  lane.whole = true;
  lane.paths.push_back({0x00100001u, {QuantizePathPoint(10.5f, 20.25f), QuantizePathPoint(4.0f, 300.75f)}});
  lane.paths.push_back({0x00100002u, {}});
  std::vector<std::uint8_t> bytes;
  WritePathLane(lane, bytes);
  SPathLane read;
  ASSERT_TRUE(ReadPathLane(bytes, read));
  EXPECT_EQ(read, lane);
  EXPECT_FLOAT_EQ(PathPointWorld(read.paths[0].points[1][1]), 300.75f);

  // Nothing to say writes nothing, and nothing reads as an empty lane.
  std::vector<std::uint8_t> none;
  WritePathLane(SPathLane{}, none);
  EXPECT_TRUE(none.empty());
  ASSERT_TRUE(ReadPathLane(none, read));
  EXPECT_FALSE(read.whole);
  EXPECT_TRUE(read.paths.empty());
}

TEST(
  PathLane,
  RefusesBadBytes
)
{
  SPathLane lane;
  lane.paths.push_back({7u, {QuantizePathPoint(1.0f, 2.0f)}});
  std::vector<std::uint8_t> bytes;
  WritePathLane(lane, bytes);
  SPathLane read;
  std::vector<std::uint8_t> cut(bytes.begin(), bytes.end() - 1);
  EXPECT_FALSE(ReadPathLane(cut, read));
  std::vector<std::uint8_t> longer = bytes;
  longer.push_back(0u);
  EXPECT_FALSE(ReadPathLane(longer, read));
  // More points than a path may have.
  const std::vector<std::uint8_t> tooMany = {0u, 1u, 7u, static_cast<std::uint8_t>(kMostPathPoints + 1u)};
  EXPECT_FALSE(ReadPathLane(tooMany, read));
}

TEST(
  PathLane,
  TheSenderSendsChangesOnly
)
{
  CPathLaneSender sender;
  SPathLane out;
  const SUnitPath a{1u, {SPathPoint{4, 4}, SPathPoint{8, 4}}};
  const SUnitPath b{2u, {SPathPoint{0, 0}}};
  const std::vector<SUnitPath> both = {a, b};
  sender.Beat(both, false, out);
  ASSERT_EQ(out.paths.size(), 2u);
  EXPECT_FALSE(out.whole);

  // The same paths again: nothing to send.
  sender.Beat(both, false, out);
  EXPECT_TRUE(out.paths.empty());

  // Unit 1's path changed and unit 2 lost its own: the new one, and an empty one.
  const SUnitPath changed{1u, {SPathPoint{8, 4}}};
  const std::vector<SUnitPath> one = {changed};
  sender.Beat(one, false, out);
  ASSERT_EQ(out.paths.size(), 2u);
  EXPECT_EQ(out.paths[0], changed);
  EXPECT_EQ(out.paths[1].id, 2u);
  EXPECT_TRUE(out.paths[1].points.empty());
  EXPECT_EQ(sender.Held(), 1u);

  // A fresh view: everything again, marked whole.
  sender.Beat(one, true, out);
  EXPECT_TRUE(out.whole);
  ASSERT_EQ(out.paths.size(), 1u);
  EXPECT_EQ(out.paths[0], changed);
}

TEST(
  PathLane,
  KeepsARoutesCorners
)
{
  // Along +x, then a diagonal, then +z: the first point, the two turns and the end.
  const std::vector<SPathPoint> route = {
    {0, 0},
    {4, 0},
    {8, 0},
    {12, 4},
    {16, 8},
    {16, 12},
    {16, 16},
  };
  std::vector<SPathPoint> corners;
  PathCorners(route, corners);
  const std::vector<SPathPoint> expected = {{0, 0}, {8, 0}, {16, 8}, {16, 16}};
  EXPECT_EQ(corners, expected);

  // A single cell stays as it is; a long zigzag is cut after the most a path may have.
  PathCorners(std::vector<SPathPoint>{{3, 3}}, corners);
  EXPECT_EQ(corners.size(), 1u);
  std::vector<SPathPoint> zigzag;
  for (std::int32_t step = 0; step < 100; ++step) {
    zigzag.push_back({step * 4, (step % 2) * 4});
  }
  PathCorners(zigzag, corners);
  EXPECT_EQ(corners.size(), kMostPathPoints);
}
