// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
// Added in our engine implementation: the client's worker pool (moho/app/UserWorkerPool.h) runs every piece once, in
// its own job, however late a worker comes to it.
#include <array>
#include <atomic>
#include <cstddef>

#include <gtest/gtest.h>

#include "moho/app/UserWorkerPool.h"

namespace
{
  /// The pieces of one job. A record outlives its job by some others, so a worker that comes too late is seen in it.
  struct SRecord
  {
    std::size_t count = 0;
    std::array<std::atomic<int>, 7> runs{};

    [[nodiscard]] std::size_t Wrong() const
    {
      std::size_t wrong = 0;
      for (std::size_t index = 0; index < runs.size(); ++index) {
        wrong += runs[index].load() != (index < count ? 1 : 0);
      }
      return wrong;
    }
  };

  TEST(
    UserWorkerPool,
    EveryPieceRunsOnceInItsOwnJob
  )
  {
    ASSERT_TRUE(moho::CUserWorkerPool::IsDispatcherThread()); // else every job runs without workers
    moho::user_Workers = 3;
    if (moho::CUserWorkerPool::ConfiguredWorkerCount() == 0u) {
      GTEST_SKIP() << "no CPU for a worker";
    }

    std::array<SRecord, 16> records{};
    std::size_t wrong = 0;
    for (std::size_t job = 0; job < 30'000u; ++job) {
      if (job % 500u == 0u) {
        moho::user_Workers = 1 + static_cast<int>(job / 500u % 4u);
      }
      SRecord& record = records[job % records.size()];
      wrong += record.Wrong();
      record.count = 2u + job % 6u;
      for (std::atomic<int>& run : record.runs) {
        run.store(0);
      }
      moho::CUserWorkerPool::Get().ParallelFor(record.count, 1u, [&record](const std::size_t begin, std::size_t) {
        record.runs[begin].fetch_add(1);
      });
      wrong += record.Wrong();
    }
    for (const SRecord& record : records) {
      wrong += record.Wrong();
    }
    EXPECT_EQ(wrong, 0u);

    // Joins the workers, so that none runs while exit destroys the statics the test used first.
    moho::user_Workers = 0;
    moho::CUserWorkerPool::Get().ParallelFor(1u, 1u, [](std::size_t, std::size_t) {});
  }
} // namespace
