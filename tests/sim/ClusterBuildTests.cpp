// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#include "scfa/core/algorithms/Cluster.h"

#include <gtest/gtest.h>

#include <cstring>
#include <utility>
#include <vector>

namespace
{
  /// A deterministic occupancy per cluster origin, recording the order the clusters are asked for.
  class RecordingSource final : public scfa::HaStar::IOccupationSource
  {
  public:
    void GetOccupationData(
      const int worldX,
      const int worldY,
      scfa::HaStar::OccupationData& outData
    ) override
    {
      mCalls.emplace_back(worldX, worldY);
      for (int row = 0; row < 9; ++row) {
        // Closes a few cells that move with the origin, so neighbouring clusters differ.
        outData.mRows[row] =
          static_cast<std::uint16_t>(0x1FFu & ~(1u << static_cast<unsigned>((worldX / 8 + worldY / 8 + row) % 9)));
      }
    }

    std::vector<std::pair<int, int>> mCalls;
  };

  constexpr unsigned int kMapCells = 256u;
  constexpr unsigned int kLevels = 3u;

  scfa::HaStar::ClusterCache NewCache()
  {
    scfa::HaStar::ClusterCache cache{};
    scfa::HaStar::InitializeClusterCache(cache);
    return cache;
  }

  std::vector<std::pair<int, int>> PlannedOrigins(
    const std::vector<scfa::HaStar::SPlannedCluster>& planned
  )
  {
    std::vector<std::pair<int, int>> origins;
    for (const scfa::HaStar::SPlannedCluster& cluster : planned) {
      origins.emplace_back(8 * cluster.mX, 8 * cluster.mY);
    }
    return origins;
  }

  // Open interior, every other cell open along each border: five runs per edge, 20 boundary contacts before
  // duplicates are removed, more than the 16 the node list holds inline.
  scfa::HaStar::OccupationData AlternatingBorderWindow()
  {
    scfa::HaStar::OccupationData data{};
    for (int z = 0; z < 9; ++z) {
      if (z == 0 || z == 8) {
        data.mRows[z] = 0x155u; // x = 0, 2, 4, 6, 8
      } else if (z % 2 == 0) {
        data.mRows[z] = 0x1FFu; // whole row, both border cells open
      } else {
        data.mRows[z] = 0x0FEu; // interior only, both border cells closed
      }
    }
    return data;
  }
} // namespace

// The node list grows past its inline storage while the contacts are collected (a crash in replays before the fix).
TEST(
  ClusterBuild,
  MoreBoundaryContactsThanInlineNodesKeepsTheConnectedOnes
)
{
  const scfa::HaStar::Cluster cluster = scfa::HaStar::ClusterBuild(AlternatingBorderWindow());
  ASSERT_NE(cluster.mData, nullptr);

  std::vector<std::pair<int, int>> nodes;
  for (unsigned int i = 0; i < cluster.mData->mNodeCount; ++i) {
    nodes.emplace_back(cluster.mData->mNodes[i].x, cluster.mData->mNodes[i].z);
  }

  // Sorted by z, then x. The corners are collected too, but their only open neighbour is diagonal past two closed
  // cells, so no path leaves them and they are dropped as unconnected.
  const std::vector<std::pair<int, int>> expected = {
    {2, 0},
    {4, 0},
    {6, 0},
    {0, 2},
    {8, 2},
    {0, 4},
    {8, 4},
    {0, 6},
    {8, 6},
    {2, 8},
    {4, 8},
    {6, 8},
  };
  EXPECT_EQ(nodes, expected);
}

// Added in our engine implementation (sim_PathBackgroundAhead): the plan names the clusters the background work
// rebuilds, in its order, and leaves the same budget, beat after beat, also after a dirty rect lands mid-scan.
TEST(
  ClusterBackgroundPlan,
  NamesTheRebuildsInOrderForEveryBudget
)
{
  for (const int beatBudget : {5, 15, 25, 105, 170, 1000}) {
    const scfa::HaStar::ClusterCache cache = NewCache();
    RecordingSource source;
    scfa::HaStar::ClusterMap map(&source, kMapCells, kMapCells, cache, kLevels, scfa::Rect2i{0, 0, 0, 0});
    int beats = 0;
    while (map.mIsDone == 0u && beats < 4000) {
      if (beats == 7) {
        map.DirtyRect(scfa::Rect2i{40, 40, 90, 70}); // behind and ahead of the scan position
      }
      std::vector<scfa::HaStar::SPlannedCluster> planned;
      int planBudget = beatBudget;
      map.PlanBackgroundWork(planBudget, planned);

      source.mCalls.clear();
      int budget = beatBudget;
      map.BackgroundWork(budget);

      ASSERT_EQ(PlannedOrigins(planned), source.mCalls) << "budget " << beatBudget << " beat " << beats;
      ASSERT_EQ(planBudget, budget) << "budget " << beatBudget << " beat " << beats;
      ++beats;
    }
    EXPECT_NE(map.mIsDone, 0u) << "budget " << beatBudget;
  }
}

// Added in our engine implementation (sim_PathBackgroundAhead): with the plan's answers set, the rebuild takes them
// instead of asking the source and ends with the same clusters as a rebuild that read them itself.
TEST(
  ClusterBackgroundPlan,
  PlannedAnswersReplaceTheReads
)
{
  const scfa::HaStar::ClusterCache cache = NewCache();
  RecordingSource plainSource;
  RecordingSource plannedSource;
  scfa::HaStar::ClusterMap plain(&plainSource, kMapCells, kMapCells, cache, kLevels, scfa::Rect2i{0, 0, 0, 0});
  scfa::HaStar::ClusterMap ahead(&plannedSource, kMapCells, kMapCells, cache, kLevels, scfa::Rect2i{0, 0, 0, 0});

  for (int beat = 0; beat < 400 && (plain.mIsDone == 0u || ahead.mIsDone == 0u); ++beat) {
    int plainBudget = 1000;
    plain.BackgroundWork(plainBudget);

    std::vector<scfa::HaStar::SPlannedCluster> planned;
    int planBudget = 1000;
    ahead.PlanBackgroundWork(planBudget, planned);
    std::vector<scfa::HaStar::OccupationData> data(planned.size());
    std::vector<scfa::HaStar::SPrebuiltCluster> builds(planned.size());
    for (std::size_t index = 0; index < planned.size(); ++index) {
      ahead.ReadPlannedOccupancy(planned[index], data[index], builds[index]);
    }
    scfa::HaStar::SPlannedOccupancy plan{};
    plan.mClusters = planned.data();
    plan.mData = data.data();
    plan.mBuilds = builds.data();
    plan.mCount = planned.size();
    plan.mCheck = (beat % 2) != 0;
    plannedSource.mCalls.clear();
    scfa::HaStar::tPlannedOccupancy = &plan;
    int budget = 1000;
    ahead.BackgroundWork(budget);
    scfa::HaStar::tPlannedOccupancy = nullptr;

    // Without check mode the source is not asked at all; check mode reads each planned cluster once more.
    EXPECT_EQ(plannedSource.mCalls.size(), plan.mCheck ? planned.size() : 0u);
    EXPECT_EQ(plan.mNext, plan.mCount);
    EXPECT_EQ(plan.mMissed, 0u);
    EXPECT_EQ(plan.mMismatched, 0u);
    EXPECT_EQ(budget, plainBudget);
  }
  ASSERT_NE(plain.mIsDone, 0u);
  ASSERT_NE(ahead.mIsDone, 0u);
  for (unsigned int level = 1u; level <= kLevels; ++level) {
    const int count = plain.mLevels[level].mWidth * plain.mLevels[level].mHeight;
    for (int index = 0; index < count; ++index) {
      ASSERT_EQ(plain.mLevels[level].mArray[index].mData, ahead.mLevels[level].mArray[index].mData)
        << "level " << level << " cluster " << index;
    }
  }
}

// Added in our engine implementation (sim_PathBackgroundAhead): the nodes and edges computed ahead build the same
// cluster as ClusterBuild, for an open, a split and an empty window.
TEST(
  ClusterBackgroundPlan,
  PartsBuildTheSameCluster
)
{
  scfa::HaStar::OccupationData split{};
  for (int row = 0; row < 9; ++row) {
    split.mRows[row] = static_cast<std::uint16_t>(row == 4 ? 0x000u : 0x1FFu);
  }
  scfa::HaStar::OccupationData open{};
  for (int row = 0; row < 9; ++row) {
    open.mRows[row] = 0x1FFu;
  }
  const scfa::HaStar::OccupationData empty{};
  for (const scfa::HaStar::OccupationData& window : {AlternatingBorderWindow(), split, open, empty}) {
    const scfa::HaStar::Cluster built = scfa::HaStar::ClusterBuild(window);
    scfa::HaStar::SPrebuiltCluster parts{};
    scfa::HaStar::ClusterBuildParts(window, parts);
    ASSERT_TRUE(parts.mReady);
    const scfa::HaStar::Cluster fromParts = scfa::HaStar::ClusterFromParts(
      parts.mNodes.data(), parts.mEdges.data(), static_cast<unsigned int>(parts.mNodes.size())
    );
    ASSERT_NE(built.mData, nullptr);
    ASSERT_NE(fromParts.mData, nullptr);
    EXPECT_EQ(built.cmp(fromParts), 0);
  }
}
