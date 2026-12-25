// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
// Settings that the first thread to need them fills in from the launch arguments (sys_ThreadPlacement,
// res_EnumOrderFuzz): when several threads ask at once, one answer counts, every thread gets it, and its log line comes
// once. Run under ThreadSanitizer, these tests also show that the threads' reads and writes are ordered.

#include <gtest/gtest.h>

#include <atomic>
#include <cstdint>
#include <mutex>
#include <string_view>
#include <thread>
#include <vector>

#include "moho/core/ThreadPlacement.h"
#include "moho/misc/StartupHelpers.h"
#include "moho/sim/CVFSImpl.h"
#include "scfa/core/utils/Logging.h"

namespace moho
{
  extern int res_EnumOrderFuzz;
}

namespace
{
  constexpr int kThreads = 8;

  /** Registered on construction (LogTarget(true)); counts the messages that carry the text. */
  class CountingTarget final : public scfa::LogTarget
  {
  public:
    explicit CountingTarget(
      const char* const text
    )
      : scfa::LogTarget(true)
      , mText(text)
    {}

    void OnMessage(
      const scfa::LogSeverity,
      const fa::string& message,
      const fa::vector<fa::string>&,
      const int
    ) override
    {
      if (std::string_view(message.c_str()).find(mText) != std::string_view::npos) {
        std::lock_guard lock(mLock);
        ++mCount;
      }
    }

    int Count()
    {
      std::lock_guard lock(mLock);
      return mCount;
    }

  private:
    std::string_view mText;
    std::mutex mLock;
    int mCount = 0;
  };

  /** Starts `kThreads` threads that wait for each other, then each runs `body(index)`. */
  template <class Body>
  void RunTogether(
    Body body
  )
  {
    std::atomic<int> waiting{kThreads};
    std::vector<std::thread> threads;
    for (int i = 0; i < kThreads; ++i) {
      threads.emplace_back([&, i] {
        waiting.fetch_sub(1);
        while (waiting.load() > 0) {
          std::this_thread::yield();
        }
        body(i);
      });
    }
    for (std::thread& thread : threads) {
      thread.join();
    }
  }

  struct FirstUseSettings : testing::Test
  {
    void TearDown() override
    {
      moho::CFG_ClearLaunchArgs();
      moho::res_EnumOrderFuzz = -1;
      moho::sys_ThreadPlacement = -1;
    }
  };
} // namespace

TEST_F(
  FirstUseSettings,
  EveryThreadGetsTheShuffleSeedAndItIsLoggedOnce
)
{
  moho::CFG_SetLaunchArgs({"/enumorderfuzz", "7"});
  moho::res_EnumOrderFuzz = -1;
  CountingTarget log("directory listings shuffled with seed 7");

  std::uint32_t seeds[kThreads] = {};
  RunTogether([&](const int i) {
    seeds[i] = moho::DISK_EnumerationOrderFuzzSeed();
  });

  for (const std::uint32_t seed : seeds) {
    EXPECT_EQ(seed, 7u);
  }
  EXPECT_EQ(moho::res_EnumOrderFuzz, 7);
  EXPECT_EQ(log.Count(), 1);
}

TEST_F(
  FirstUseSettings,
  ASeedAlreadyFilledInIsKept
)
{
  moho::CFG_SetLaunchArgs({"/enumorderfuzz", "7"});
  moho::res_EnumOrderFuzz = 3; // set from the console before the first listing
  EXPECT_EQ(moho::DISK_EnumerationOrderFuzzSeed(), 3u);
  EXPECT_EQ(moho::res_EnumOrderFuzz, 3);
}

// Placement 0 lets the OS decide, so no thread of the test program is pinned.
TEST_F(
  FirstUseSettings,
  WorkersStartingTogetherFillInOnePlacement
)
{
  moho::CFG_SetLaunchArgs({"/threadplacement", "0"});
  moho::sys_ThreadPlacement = -1;

  RunTogether([](const int i) {
    moho::PlaceCurrentThread(moho::EThreadRole::SimWorker, static_cast<unsigned int>(i));
  });

  EXPECT_EQ(moho::sys_ThreadPlacement, 0);
}
