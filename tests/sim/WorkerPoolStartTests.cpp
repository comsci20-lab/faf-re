// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
// Added in our engine implementation: a worker pool that the system gives fewer threads than it asked for, or none,
// goes on with those it has: every piece runs once, nothing waits for a thread that isn't there, the pool says how
// many it has, and it asks again only when its setting changes or its threads made room for another.
#include <algorithm>
#include <array>
#include <atomic>
#include <cstddef>
#include <stdexcept>
#include <system_error>
#include <thread>
#include <vector>

#include <gtest/gtest.h>

#include "moho/app/UserWorkerPool.h"
#include "moho/sim/SimJobStream.h"
#include "moho/sim/SimWorkerPool.h"

namespace
{
  constexpr int kAsked = 3;

  class WorkerPoolStart : public testing::TestWithParam<int>
  {
  protected:
    void SetUp() override
    {
      Retire();
      moho::sim_Workers = kAsked;
      moho::lua_GcWorkers = kAsked;
      moho::user_Workers = kAsked;
      if (moho::CSimWorkerPool::Get().WantedWorkerCount() < 3u) {
        GTEST_SKIP() << "fewer than 3 CPUs";
      }
      moho::sim_WorkerStartLimit = GetParam();
    }

    void TearDown() override
    {
      moho::CSimJobStream::Get().Close();
      moho::sim_WorkerStartLimit = -1;
      Retire();
    }

    /// No threads in any pool: each takes its setting, and its setting is 0.
    static void Retire()
    {
      moho::sim_Workers = 0;
      moho::lua_GcWorkers = 0;
      moho::user_Workers = 0;
      EXPECT_TRUE(EachOnce(moho::CSimWorkerPool::Get(), 4u));
      EXPECT_TRUE(EachOnce(moho::CSimWorkerPool::GetCollector(), 4u));
      EXPECT_TRUE(EachOnce(moho::CUserWorkerPool::Get(), 4u));
    }

    template <class Pool>
    static bool EachOnce(
      Pool& pool,
      const std::size_t count
    )
    {
      std::vector<std::atomic<int>> runs(count);
      pool.ParallelFor(count, 1u, [&runs](const std::size_t begin, const std::size_t end) {
        for (std::size_t index = begin; index < end; ++index) {
          runs[index].fetch_add(1);
        }
      });
      return std::all_of(runs.begin(), runs.end(), [](const std::atomic<int>& run) {
        return run.load() == 1;
      });
    }

    [[nodiscard]] static unsigned int Given()
    {
      return static_cast<unsigned int>(std::min(GetParam(), kAsked));
    }
  };

  TEST_P(
    WorkerPoolStart,
    RunsEveryPieceOnceAndSaysWhatItHas
  )
  {
    for (moho::CSimWorkerPool* const pool : {&moho::CSimWorkerPool::Get(), &moho::CSimWorkerPool::GetCollector()}) {
      EXPECT_EQ(pool->WantedWorkerCount(), 3u); // nothing was asked of the system yet
      for (int job = 0; job < 200; ++job) {
        ASSERT_TRUE(EachOnce(*pool, 1u + static_cast<std::size_t>(job) % 37u));
      }
      EXPECT_EQ(pool->WorkerCount(), Given());
      EXPECT_EQ(pool->WantedWorkerCount(), Given());
    }
    for (int job = 0; job < 200; ++job) {
      ASSERT_TRUE(EachOnce(moho::CUserWorkerPool::Get(), 1u + static_cast<std::size_t>(job) % 37u));
    }
  }

  TEST_P(
    WorkerPoolStart,
    AsksAgainOnlyWhenItsSettingChanges
  )
  {
    moho::CSimWorkerPool& pool = moho::CSimWorkerPool::Get();
    ASSERT_TRUE(EachOnce(pool, 64u));
    moho::sim_WorkerStartLimit = -1;
    ASSERT_TRUE(EachOnce(pool, 64u));
    EXPECT_EQ(pool.WorkerCount(), Given());

    moho::sim_Workers = 2;
    EXPECT_EQ(pool.WantedWorkerCount(), 2u);
    ASSERT_TRUE(EachOnce(pool, 64u));
    EXPECT_EQ(pool.WorkerCount(), 2u);
  }

  TEST_P(
    WorkerPoolStart,
    GivesItsThreadsUpAndAsksAgain
  )
  {
    moho::CSimWorkerPool& pool = moho::CSimWorkerPool::Get();
    ASSERT_TRUE(EachOnce(pool, 64u));
    EXPECT_EQ(moho::CSimWorkerPool::GiveUpThreads(), Given() > 0u);
    EXPECT_FALSE(moho::CSimWorkerPool::GiveUpThreads());
    EXPECT_EQ(pool.WorkerCount(), 0u);
    ASSERT_TRUE(EachOnce(pool, 64u)); // the next game's jobs, or the next of this one
    EXPECT_EQ(pool.WorkerCount(), Given());

    std::atomic<int> refused{0};
    pool.ParallelFor(32u, 1u, [&refused](std::size_t, std::size_t) {
      refused.fetch_add(moho::CSimWorkerPool::GiveUpThreads() ? 0 : 1); // a job never ends its own workers
    });
    EXPECT_EQ(refused.load(), 32);
    EXPECT_EQ(pool.WorkerCount(), Given());
  }

  TEST_P(
    WorkerPoolStart,
    AThreadTheGameNeedsTakesTheWorkersPlace
  )
  {
    moho::CSimWorkerPool& pool = moho::CSimWorkerPool::Get();
    ASSERT_TRUE(EachOnce(pool, 64u));
    int calls = 0;
    const auto refuse = [&calls](const int times) {
      if (++calls <= times) {
        throw std::system_error(std::make_error_code(std::errc::resource_unavailable_try_again));
      }
    };
    moho::CSimWorkerPool::StartNeededThread([&refuse] {
      refuse(0);
    });
    EXPECT_EQ(calls, 1);
    EXPECT_EQ(pool.WorkerCount(), Given());

    calls = 0;
    if (Given() > 0u) {
      EXPECT_NO_THROW(moho::CSimWorkerPool::StartNeededThread([&refuse] {
        refuse(1);
      }));
      EXPECT_EQ(calls, 2);
      EXPECT_EQ(pool.WorkerCount(), 0u);
      ASSERT_TRUE(EachOnce(pool, 64u));
      calls = 0;
    }
    EXPECT_THROW(
      moho::CSimWorkerPool::StartNeededThread([&refuse] {
      refuse(2);
    }),
      std::system_error
    );
    EXPECT_EQ(calls, Given() > 0u ? 2 : 1);
    EXPECT_TRUE(EachOnce(pool, 64u));
  }

  TEST_P(
    WorkerPoolStart,
    TellsWhatWasAskedFromWhatItGot
  )
  {
    moho::CSimWorkerPool& pool = moho::CSimWorkerPool::Get();
    EXPECT_FALSE(pool.CountIsKnown());
    ASSERT_TRUE(EachOnce(pool, 64u));
    EXPECT_TRUE(pool.CountIsKnown());
    EXPECT_EQ(pool.AskedWorkerCount(), 3u);
    EXPECT_EQ(pool.WantedWorkerCount(), Given());
    moho::sim_Workers = 2;
    EXPECT_FALSE(pool.CountIsKnown());
    moho::sim_Workers = 0;
    ASSERT_TRUE(EachOnce(pool, 4u));
    EXPECT_TRUE(pool.CountIsKnown());
  }

  TEST_P(
    WorkerPoolStart,
    AsyncJobsAndNestedJobsEnd
  )
  {
    moho::CSimWorkerPool& pool = moho::CSimWorkerPool::Get();
    ASSERT_TRUE(EachOnce(pool, 64u)); // a new setting is taken here, not by the two calls that don't wait
    for (int job = 0; job < 50; ++job) {
      std::array<std::atomic<int>, 40> runs{};
      const bool later =
        pool.StartAsync(runs.size(), 1u, [](void* const context, const std::size_t begin, std::size_t) {
        (*static_cast<std::array<std::atomic<int>, 40>*>(context))[begin].fetch_add(1);
      }, &runs);
      EXPECT_EQ(later, Given() > 0u);
      pool.FinishAsync();
      EXPECT_TRUE(std::all_of(runs.begin(), runs.end(), [](const std::atomic<int>& run) {
        return run.load() == 1;
      }));

      std::atomic<int> inner{0};
      pool.ParallelFor(8u, 1u, [&](std::size_t, std::size_t) {
        pool.ParallelFor(4u, 1u, [&inner](std::size_t, std::size_t) {
          inner.fetch_add(1);
        });
      });
      EXPECT_EQ(inner.load(), 32);
    }

    static std::atomic<int> sHelped{0}; // a helper may come after the job's end
    EXPECT_EQ(
      pool.StartHelpers(
        [](void*, std::size_t, std::size_t) {
      sHelped.fetch_add(1);
    }, nullptr, 7u
      ),
      Given() > 0u
    );
    pool.FinishAsync();
    EXPECT_TRUE(EachOnce(pool, 64u));
  }

  TEST_P(
    WorkerPoolStart,
    AnErrorInAPieceReachesTheCallerAndThePoolGoesOn
  )
  {
    moho::CSimWorkerPool& pool = moho::CSimWorkerPool::Get();
    EXPECT_THROW(
      pool.ParallelFor(
        16u,
        1u,
        [](const std::size_t begin, std::size_t) {
      if (begin == 5u) {
        throw std::runtime_error("piece 5");
      }
    }
      ),
      std::runtime_error
    );
    EXPECT_TRUE(EachOnce(pool, 64u));
  }

  TEST_P(
    WorkerPoolStart,
    TheJobStreamFinishesItsJobs
  )
  {
    ASSERT_TRUE(moho::CSimWorkerPool::ParallelEnabled());
    moho::CSimJobStream& stream = moho::CSimJobStream::Get();
    std::array<std::atomic<int>, 500> runs{};
    for (int beat = 0; beat < 5; ++beat) {
      std::vector<std::int32_t> tickets;
      for (std::atomic<int>& run : runs) {
        tickets.push_back(stream.Enqueue([](void* const context) {
          static_cast<std::atomic<int>*>(context)->fetch_add(1);
        }, &run));
      }
      stream.Finish(tickets[250]);
      EXPECT_EQ(runs[250].load(), beat + 1);
      stream.FinishAll();
      stream.Close();
    }
    EXPECT_TRUE(std::all_of(runs.begin(), runs.end(), [](const std::atomic<int>& run) {
      return run.load() == 5;
    }));
  }

  INSTANTIATE_TEST_SUITE_P(Limits, WorkerPoolStart, testing::Values(0, 1, 2, 3));
} // namespace
