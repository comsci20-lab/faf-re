// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
// Added in our engine implementation: the Lua collections' own worker pool (moho/sim/SimWorkerPool.h,
// `lua_GcWorkers`) follows its own console variable, leaves the sim workers' count alone, and runs every item once.
#include <algorithm>
#include <atomic>
#include <vector>

#include <gtest/gtest.h>

#include "moho/sim/SimWorkerPool.h"

namespace
{
  /// Runs `count` items on the collectors' pool and returns how often each ran.
  std::vector<int> RunOnCollectors(
    const std::size_t count
  )
  {
    std::vector<std::atomic<int>> runs(count);
    moho::CSimWorkerPool::GetCollector().ParallelFor(
      count, 1u, [&runs](const std::size_t begin, const std::size_t end) {
      for (std::size_t index = begin; index < end; ++index) {
        runs[index].fetch_add(1);
      }
    }
    );
    std::vector<int> result;
    result.reserve(count);
    for (const std::atomic<int>& run : runs) {
      result.push_back(run.load());
    }
    return result;
  }

  TEST(
    CollectorPool,
    UnsetCountTakesTheExeDefault
  )
  {
    // -1 resolves once, to the exe's default capped at the process's CPUs less two, and stays resolved.
    moho::lua_GcWorkers = -1;
    moho::gLuaGcDefaultWorkers = 2;
    const unsigned int wanted = moho::CSimWorkerPool::GetCollector().WantedWorkerCount();
    moho::gLuaGcDefaultWorkers = 0;
    EXPECT_GE(moho::lua_GcWorkers, 0);
    EXPECT_LE(moho::lua_GcWorkers, 2);
    EXPECT_EQ(wanted, static_cast<unsigned int>(moho::lua_GcWorkers));
    EXPECT_EQ(moho::CSimWorkerPool::GetCollector().WantedWorkerCount(), wanted);
  }

  TEST(
    CollectorPool,
    FollowsItsOwnCountAndLeavesTheSimWorkers
  )
  {
    moho::sim_Workers = 1;
    ASSERT_TRUE(moho::CSimWorkerPool::ParallelEnabled());
    moho::CSimWorkerPool::Get().ParallelFor(4u, 1u, [](std::size_t, std::size_t) {});
    const unsigned int simWorkers = moho::CSimWorkerPool::Get().WorkerCount();
    ASSERT_EQ(simWorkers, 1u);

    // The pool takes at most what is asked, fewer on a machine with fewer usable CPUs.
    moho::lua_GcWorkers = 3;
    const std::vector<int> runs = RunOnCollectors(1000u);
    EXPECT_TRUE(std::all_of(runs.begin(), runs.end(), [](const int run) {
      return run == 1;
    }));
    EXPECT_GE(moho::CSimWorkerPool::GetCollector().WorkerCount(), 1u);
    EXPECT_LE(moho::CSimWorkerPool::GetCollector().WorkerCount(), 3u);
    EXPECT_EQ(moho::CSimWorkerPool::Get().WorkerCount(), simWorkers);
  }

  TEST(
    CollectorPool,
    ResizesWhenItsCountChanges
  )
  {
    moho::lua_GcWorkers = 2;
    std::vector<int> runs = RunOnCollectors(257u);
    EXPECT_TRUE(std::all_of(runs.begin(), runs.end(), [](const int run) {
      return run == 1;
    }));
    EXPECT_GE(moho::CSimWorkerPool::GetCollector().WorkerCount(), 1u);
    EXPECT_LE(moho::CSimWorkerPool::GetCollector().WorkerCount(), 2u);

    // 0 runs every item on the calling thread.
    moho::lua_GcWorkers = 0;
    runs = RunOnCollectors(64u);
    EXPECT_TRUE(std::all_of(runs.begin(), runs.end(), [](const int run) {
      return run == 1;
    }));
    EXPECT_EQ(moho::CSimWorkerPool::GetCollector().WorkerCount(), 0u);
  }
} // namespace
