// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. No license is granted; see LEGAL.md.
// The pending-pipeline helpers of gpg/gal/PipelineDefer.h (ren_AsyncPipelines): a finished build leaves the pending
// list as soon as the list is full, not only when a draw asks for its key again, and a build that threw becomes a
// null pipeline instead of an exception in the draw that takes it. ren_PipelineSettle: after the world's pipelines were
// all replaced, draws build in place for two frames, up to the time budget, with more builds at once past it.

#include <gtest/gtest.h>

#include <chrono>
#include <future>
#include <stdexcept>
#include <string>
#include <thread>
#include <unordered_map>

#include "gpg/gal/PipelineDefer.h"

namespace
{
  using Pending = std::unordered_map<std::string, std::future<int>>;
  using Built = std::unordered_map<std::string, int>;

  std::future<int> Ready(
    const int value
  )
  {
    std::promise<int> promise;
    promise.set_value(value);
    return promise.get_future();
  }

  std::future<int> Threw()
  {
    std::promise<int> promise;
    promise.set_exception(std::make_exception_ptr(std::runtime_error("out of memory")));
    return promise.get_future();
  }

  /** Puts the settle state and the switches back after a test. */
  class SettleState
  {
  public:
    SettleState()
      : mAsync(gpg::gal::gAsyncPipelines)
      , mSettle(gpg::gal::gPipelineSettle)
    {
      Reset();
    }
    ~SettleState()
    {
      Reset();
      gpg::gal::gAsyncPipelines = mAsync;
      gpg::gal::gPipelineSettle = mSettle;
    }

  private:
    static void Reset()
    {
      gpg::gal::gPipelineSettleFramesLeft.store(0);
      gpg::gal::gPipelineSettleSpentUs = 0;
    }
    bool mAsync;
    bool mSettle;
  };
} // namespace

TEST(
  GalPipelineDefer,
  FinishedBuildsLeaveThePendingList
)
{
  std::promise<int> running;
  Pending pending;
  pending.emplace("done", Ready(7));
  pending.emplace("running", running.get_future());
  pending.emplace("threw", Threw());
  pending.emplace("taken", std::future<int>{}); // no shared state: dropped
  Built built;

  gpg::gal::CollectFinishedPipelines(pending, built);

  ASSERT_EQ(pending.size(), 1U);
  EXPECT_EQ(pending.count("running"), 1U);
  ASSERT_EQ(built.size(), 2U);
  EXPECT_EQ(built.at("done"), 7);
  EXPECT_EQ(built.at("threw"), 0); // kept as a failure
  running.set_value(1);
}

TEST(
  GalPipelineDefer,
  AFullListOfFinishedBuildsFreesEverySlot
)
{
  Pending pending;
  for (unsigned index = 0U; index < gpg::gal::kMaxPendingPipelines; ++index) {
    pending.emplace("key" + std::to_string(index), Ready(static_cast<int>(index) + 1));
  }
  Built built;

  gpg::gal::CollectFinishedPipelines(pending, built);

  EXPECT_TRUE(pending.empty());
  EXPECT_EQ(built.size(), gpg::gal::kMaxPendingPipelines);
}

TEST(
  GalPipelineDefer,
  ABuildThatThrewIsANullPipeline
)
{
  std::future<int> build = Threw();
  EXPECT_EQ(gpg::gal::TakeBuiltPipeline(build), 0);
}

TEST(
  GalPipelineDefer,
  SettlingBuildsInPlaceForTwoFrames
)
{
  const SettleState state;
  gpg::gal::gAsyncPipelines = true;
  gpg::gal::gPipelineSettle = true;
  const gpg::gal::PipelineDeferScope scope;
  EXPECT_TRUE(gpg::gal::PipelinesMayDefer());
  EXPECT_EQ(gpg::gal::MaxPendingPipelines(), gpg::gal::kMaxPendingPipelines);

  gpg::gal::SettlePipelines(); // an effect created, or HDR turned on
  EXPECT_FALSE(gpg::gal::PipelinesMayDefer());
  EXPECT_EQ(gpg::gal::MaxPendingPipelines(), gpg::gal::kMaxPendingPipelinesSettling);
  gpg::gal::EndPipelineSettleFrame();
  EXPECT_FALSE(gpg::gal::PipelinesMayDefer()) << "the frame after the change settles too";
  gpg::gal::EndPipelineSettleFrame();
  EXPECT_TRUE(gpg::gal::PipelinesMayDefer());
  EXPECT_EQ(gpg::gal::MaxPendingPipelines(), gpg::gal::kMaxPendingPipelines);
  gpg::gal::EndPipelineSettleFrame(); // stays at zero
  EXPECT_EQ(gpg::gal::gPipelineSettleFramesLeft.load(), 0);
}

TEST(
  GalPipelineDefer,
  SettlingDefersAgainPastTheBudget
)
{
  const SettleState state;
  gpg::gal::gAsyncPipelines = true;
  gpg::gal::gPipelineSettle = true;
  const gpg::gal::PipelineDeferScope scope;
  gpg::gal::SettlePipelines();
  gpg::gal::gPipelineSettleSpentUs = gpg::gal::kPipelineSettleBudgetUs - 1;
  EXPECT_FALSE(gpg::gal::PipelinesMayDefer());
  gpg::gal::gPipelineSettleSpentUs = gpg::gal::kPipelineSettleBudgetUs; // a long uncached build used it up
  EXPECT_TRUE(gpg::gal::PipelinesMayDefer());
  EXPECT_EQ(gpg::gal::MaxPendingPipelines(), gpg::gal::kMaxPendingPipelinesSettling) << "more builds at once";
  gpg::gal::EndPipelineSettleFrame(); // the next frame gets its own budget
  EXPECT_FALSE(gpg::gal::PipelinesMayDefer());
}

TEST(
  GalPipelineDefer,
  SettleTimerCountsOnlyWhileSettling
)
{
  const SettleState state;
  gpg::gal::gPipelineSettle = true;
  {
    const gpg::gal::PipelineSettleTimer timer;
    std::this_thread::sleep_for(std::chrono::milliseconds(2));
  }
  EXPECT_EQ(gpg::gal::gPipelineSettleSpentUs, 0);
  gpg::gal::SettlePipelines();
  {
    const gpg::gal::PipelineSettleTimer timer;
    std::this_thread::sleep_for(std::chrono::milliseconds(2));
  }
  EXPECT_GE(gpg::gal::gPipelineSettleSpentUs, 1000);
}

TEST(
  GalPipelineDefer,
  SettleOffAndOutsideTheScopeChangeNothing
)
{
  const SettleState state;
  gpg::gal::gAsyncPipelines = true;
  gpg::gal::gPipelineSettle = false;
  gpg::gal::SettlePipelines();
  {
    const gpg::gal::PipelineDeferScope scope;
    EXPECT_TRUE(gpg::gal::PipelinesMayDefer()) << "ren_PipelineSettle 0: draws wait as before";
    EXPECT_EQ(gpg::gal::MaxPendingPipelines(), gpg::gal::kMaxPendingPipelines);
  }
  gpg::gal::gPipelineSettle = true;
  EXPECT_FALSE(gpg::gal::PipelinesMayDefer()) << "outside a scope nothing defers";
  gpg::gal::gAsyncPipelines = false;
  const gpg::gal::PipelineDeferScope scope;
  EXPECT_FALSE(gpg::gal::PipelinesMayDefer()) << "ren_AsyncPipelines 0 builds in place anyway";
}
