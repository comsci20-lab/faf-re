// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. No license is granted; see LEGAL.md.
// The flow-field pathing grid field (src/moho/path/FlowField.h, CFlowField): every settled cell's distance against a
// plain reference Dijkstra with the same steps, costs and corner rule, on seeded random obstacle maps; the path walked
// downhill from every settled cell; a field built a little at a time against one built at once; the window at the
// map's edge.

#include <algorithm>
#include <cstdint>
#include <limits>
#include <queue>
#include <random>
#include <utility>
#include <vector>

#include <gtest/gtest.h>

#include "moho/ai/CAiPathFinder.h"
#include "moho/path/FlowField.h"
#include "moho/path/IPathTraveler.h"

namespace
{
  using moho::CFlowField;
  using moho::SFlowFieldKey;
  using moho::SOCellPos;

  // The A*'s step table (PathTables.cpp): 4 straight steps, then 4 diagonals, each allowed only when both straight
  // steps beside it are open.
  constexpr int kStepX[8] = {0, -1, 0, 1, -1, -1, 1, 1};
  constexpr int kStepZ[8] = {-1, 0, 1, 0, -1, 1, 1, -1};
  constexpr std::uint32_t kStepGate[8] = {0u, 0u, 0u, 0u, 3u, 6u, 12u, 9u};
  constexpr std::uint32_t kStepCost[8] = {10u, 10u, 10u, 10u, 14u, 14u, 14u, 14u};
  constexpr std::uint32_t kNone = std::numeric_limits<std::uint32_t>::max();

  /// A map of open and blocked cells with a goal rect; answers only what the field asks.
  class GridTraveler final : public moho::IPathTraveler
  {
  public:
    GridTraveler(
      const int width,
      const int height
    )
      : mWidth(width)
      , mHeight(height)
      , mBlocked(static_cast<std::size_t>(width * height), false)
    {}

    bool Blocked(
      const int x,
      const int z
    ) const
    {
      return x < 0 || z < 0 || x >= mWidth || z >= mHeight || mBlocked[static_cast<std::size_t>(x + z * mWidth)];
    }

    void Block(
      const int x,
      const int z
    )
    {
      mBlocked[static_cast<std::size_t>(x + z * mWidth)] = true;
    }

    [[nodiscard]] bool InGoal(
      const int x,
      const int z
    ) const
    {
      return x >= mGoal.x0 && x < mGoal.x1 && z >= mGoal.z0 && z < mGoal.z1;
    }

    const moho::SFootprint* GetFootprint() const override
    {
      return &mFootprint;
    }
    bool CanTraverseCell(
      const SOCellPos& cell
    ) const override
    {
      return !Blocked(cell.x, cell.z);
    }
    bool IsInBounds(
      const SOCellPos&,
      const SOCellPos& to,
      float*
    ) const override
    {
      return !Blocked(to.x, to.z);
    }
    float GetHeuristicCost(
      const SOCellPos&
    ) const override
    {
      return 0.0f;
    }
    void GetAnchorCell(
      moho::HPathCell*
    ) const override
    {}
    bool IsGoalCandidateCell(
      const SOCellPos& cell
    ) const override
    {
      return InGoal(cell.x, cell.z);
    }
    bool ShouldSearchRect(
      const gpg::Rect2i&
    ) const override
    {
      return true;
    }
    std::int32_t GetPathcap() const override
    {
      return 2000;
    }
    void GetResultCell(
      moho::HPathCell*
    ) const override
    {}
    bool CanTraverseCellStatic(
      const SOCellPos& cell
    ) const override
    {
      return !Blocked(cell.x, cell.z);
    }

    int mWidth;
    int mHeight;
    std::vector<bool> mBlocked;
    gpg::Rect2i mGoal{};
    moho::SFootprint mFootprint{};
  };

  [[nodiscard]] SFlowFieldKey KeyFor(
    const GridTraveler& traveler
  )
  {
    SFlowFieldKey key{};
    key.goalOuter = traveler.mGoal;
    key.mapWidth = traveler.mWidth;
    key.mapHeight = traveler.mHeight;
    return key;
  }

  /// Plain Dijkstra over `window` from the open goal cells: the distances the field must find.
  [[nodiscard]] std::vector<std::uint32_t> Reference(
    const GridTraveler& traveler,
    const gpg::Rect2i& window
  )
  {
    const int width = window.x1 - window.x0;
    const int height = window.z1 - window.z0;
    std::vector<std::uint32_t> dist(static_cast<std::size_t>(width * height), kNone);
    using Entry = std::pair<std::uint32_t, int>;
    std::priority_queue<Entry, std::vector<Entry>, std::greater<>> open;
    const auto open_at = [&](const int x, const int z) {
      return x >= window.x0 && x < window.x1 && z >= window.z0 && z < window.z1 && !traveler.Blocked(x, z);
    };
    for (int z = window.z0; z < window.z1; ++z) {
      for (int x = window.x0; x < window.x1; ++x) {
        if (traveler.InGoal(x, z) && open_at(x, z)) {
          const int index = (x - window.x0) + (z - window.z0) * width;
          dist[static_cast<std::size_t>(index)] = 0u;
          open.push({0u, index});
        }
      }
    }
    while (!open.empty()) {
      const auto [d, index] = open.top();
      open.pop();
      if (d != dist[static_cast<std::size_t>(index)]) {
        continue;
      }
      const int x = window.x0 + index % width;
      const int z = window.z0 + index / width;
      std::uint32_t accepted = 0u;
      for (int step = 0; step < 8; ++step) {
        if ((accepted & kStepGate[step]) != kStepGate[step]) {
          continue;
        }
        const int nx = x + kStepX[step];
        const int nz = z + kStepZ[step];
        if (!open_at(nx, nz)) {
          continue;
        }
        accepted |= 1u << step;
        const int next = (nx - window.x0) + (nz - window.z0) * width;
        const std::uint32_t nd = d + kStepCost[step];
        if (nd < dist[static_cast<std::size_t>(next)]) {
          dist[static_cast<std::size_t>(next)] = nd;
          open.push({nd, next});
        }
      }
    }
    return dist;
  }

  /// Blocks about `blockedPercent` of `traveler`'s cells and puts a 1x1 to 2x2 goal somewhere, from `seed`.
  void RandomMap(
    GridTraveler& traveler,
    const std::uint32_t seed,
    const int blockedPercent
  )
  {
    const int width = traveler.mWidth;
    const int height = traveler.mHeight;
    std::mt19937 rng(seed);
    std::uniform_int_distribution<int> percent(0, 99);
    for (int z = 0; z < height; ++z) {
      for (int x = 0; x < width; ++x) {
        if (percent(rng) < blockedPercent) {
          traveler.Block(x, z);
        }
      }
    }
    std::uniform_int_distribution<int> gx(0, width - 3);
    std::uniform_int_distribution<int> gz(0, height - 3);
    const int x0 = gx(rng);
    const int z0 = gz(rng);
    traveler.mGoal = {x0, z0, x0 + 1 + static_cast<int>(rng() % 2u), z0 + 1 + static_cast<int>(rng() % 2u)};
  }

  /// Builds `field` to the end, `budgetPerCall` at a time; returns the calls it took.
  int BuildAll(
    CFlowField& field,
    GridTraveler& traveler,
    const int budgetPerCall
  )
  {
    std::uint64_t settled = 0;
    int calls = 0;
    for (;;) {
      int budget = budgetPerCall;
      ++calls;
      if (field.Build(budget, traveler, settled)) {
        return calls;
      }
      if (calls > 1000000) {
        return calls;
      }
    }
  }

  /// Every settled cell's distance against the reference, and every downhill path legal and as long as its distance.
  void CheckField(
    const CFlowField& field,
    const GridTraveler& traveler
  )
  {
    const gpg::Rect2i window = field.Window();
    const std::vector<std::uint32_t> expected = Reference(traveler, window);
    const int width = window.x1 - window.x0;
    for (int z = window.z0; z < window.z1; ++z) {
      for (int x = window.x0; x < window.x1; ++x) {
        const std::uint32_t want = expected[static_cast<std::size_t>((x - window.x0) + (z - window.z0) * width)];
        SOCellPos cell{};
        cell.x = static_cast<std::int16_t>(x);
        cell.z = static_cast<std::int16_t>(z);
        float cost = -1.0f;
        const bool settled = field.SettledCost(cell, cost);
        ASSERT_EQ(settled, want != kNone) << "cell (" << x << "," << z << ")";
        if (!settled) {
          continue;
        }
        ASSERT_EQ(cost, static_cast<float>(want) * 0.1f) << "cell (" << x << "," << z << ")";

        fa::vector<SOCellPos> path;
        field.AppendPathFrom(cell, path);
        std::uint32_t walked = 0u;
        int px = x;
        int pz = z;
        for (const SOCellPos& next : path) {
          const int dx = next.x - px;
          const int dz = next.z - pz;
          ASSERT_TRUE(dx >= -1 && dx <= 1 && dz >= -1 && dz <= 1 && (dx != 0 || dz != 0));
          ASSERT_FALSE(traveler.Blocked(next.x, next.z));
          if (dx != 0 && dz != 0) {
            // The corner rule: both straight cells beside a diagonal step are open.
            ASSERT_FALSE(traveler.Blocked(px + dx, pz));
            ASSERT_FALSE(traveler.Blocked(px, pz + dz));
            walked += 14u;
          } else {
            walked += 10u;
          }
          px = next.x;
          pz = next.z;
        }
        ASSERT_TRUE(traveler.InGoal(px, pz)) << "path from (" << x << "," << z << ") ends outside the goal";
        ASSERT_EQ(walked, want) << "path from (" << x << "," << z << ")";
      }
    }
  }
} // namespace

TEST(
  FlowFieldGrid,
  OpenMapDistances
)
{
  GridTraveler traveler(120, 120);
  traveler.mGoal = {60, 60, 61, 61};
  CFlowField field(KeyFor(traveler), CFlowField::kWindowMargin);
  (void)BuildAll(field, traveler, 1 << 20);
  ASSERT_TRUE(field.Complete());
  SOCellPos cell{};
  float cost = 0.0f;
  cell.x = 60;
  cell.z = 65;
  ASSERT_TRUE(field.SettledCost(cell, cost));
  EXPECT_EQ(cost, 5.0f); // five straight steps
  cell.x = 65;
  ASSERT_TRUE(field.SettledCost(cell, cost));
  EXPECT_EQ(cost, 7.0f); // five diagonal steps
  // The window: the goal and kWindowMargin cells around it.
  EXPECT_EQ(field.Window().x0, 60 - CFlowField::kWindowMargin);
  EXPECT_EQ(field.Window().x1, 61 + CFlowField::kWindowMargin);
  CheckField(field, traveler);
}

TEST(
  FlowFieldGrid,
  RandomMapsMatchTheReference
)
{
  for (std::uint32_t seed = 1; seed <= 40; ++seed) {
    GridTraveler traveler(70 + static_cast<int>(seed % 5u) * 10, 64);
    RandomMap(traveler, seed, static_cast<int>(seed % 4u) * 10);
    CFlowField field(KeyFor(traveler), 10 + static_cast<int>(seed % 4u) * 10);
    (void)BuildAll(field, traveler, 1 << 20);
    ASSERT_TRUE(field.Complete());
    SCOPED_TRACE(seed);
    CheckField(field, traveler);
  }
}

TEST(
  FlowFieldGrid,
  BuiltInStepsMatchBuiltAtOnce
)
{
  for (std::uint32_t seed = 100; seed <= 110; ++seed) {
    GridTraveler traveler(90, 90);
    RandomMap(traveler, seed, 20);
    CFlowField once(KeyFor(traveler), CFlowField::kWindowMargin);
    CFlowField steps(KeyFor(traveler), CFlowField::kWindowMargin);
    EXPECT_EQ(BuildAll(once, traveler, 1 << 20), 1);
    const int calls = BuildAll(steps, traveler, 3);
    ASSERT_EQ(once.Window().x0, steps.Window().x0);
    int settledCells = 0;
    for (int z = once.Window().z0; z < once.Window().z1; ++z) {
      for (int x = once.Window().x0; x < once.Window().x1; ++x) {
        SOCellPos cell{};
        cell.x = static_cast<std::int16_t>(x);
        cell.z = static_cast<std::int16_t>(z);
        float a = -1.0f;
        float b = -1.0f;
        ASSERT_EQ(once.SettledCost(cell, a), steps.SettledCost(cell, b));
        ASSERT_EQ(a, b);
        settledCells += once.SettledCost(cell, a) ? 1 : 0;
      }
    }
    // A budget of 3 settles 3 cells a call; a goal in a small walled-off pocket may need only one.
    if (settledCells > 3) {
      EXPECT_GT(calls, 1) << "seed " << seed;
    }
  }
}

TEST(
  FlowFieldGrid,
  WindowStopsAtTheMapEdge
)
{
  GridTraveler traveler(50, 40);
  traveler.mGoal = {2, 37, 4, 39};
  CFlowField field(KeyFor(traveler), CFlowField::kWindowMargin);
  (void)BuildAll(field, traveler, 1 << 20);
  EXPECT_EQ(field.Window().x0, 0);
  EXPECT_EQ(field.Window().z0, std::max(0, 37 - CFlowField::kWindowMargin));
  EXPECT_EQ(field.Window().x1, 4 + CFlowField::kWindowMargin);
  EXPECT_EQ(field.Window().z1, 40);
  CheckField(field, traveler);
}

TEST(
  FlowFieldGrid,
  WalledOffCellsStayUnsettled
)
{
  GridTraveler traveler(60, 60);
  traveler.mGoal = {10, 10, 11, 11};
  // A closed ring of blocked cells around (40, 40): nothing inside it reaches the goal.
  for (int i = 36; i <= 44; ++i) {
    traveler.Block(i, 36);
    traveler.Block(i, 44);
    traveler.Block(36, i);
    traveler.Block(44, i);
  }
  CFlowField field(KeyFor(traveler), CFlowField::kWindowMargin);
  (void)BuildAll(field, traveler, 1 << 20);
  SOCellPos inside{};
  inside.x = 40;
  inside.z = 40;
  float cost = 0.0f;
  EXPECT_FALSE(field.SettledCost(inside, cost));
  CheckField(field, traveler);
}
