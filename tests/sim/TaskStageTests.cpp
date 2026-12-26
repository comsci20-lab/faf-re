// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#include "moho/task/CTask.h"
#include "moho/task/CTaskThread.h"

#include <gtest/gtest.h>

#include <limits>
#include <string>

namespace
{
  class AttachmentTask final : public moho::CTask
  {
  public:
    explicit AttachmentTask(
      moho::CTaskStage& stage
    )
      : CTask(new moho::CTaskThread(&stage), false)
    {}

    int Execute() override
    {
      if (++calls > 8) {
        ADD_FAILURE() << "Stage keeps retrying without progress";
        return 1; // keep a regression from spinning for billions of visits
      }
      if (parent && !parent->advanced) {
        return -4;
      }
      advanced = true;
      return 1;
    }

    const AttachmentTask* parent = nullptr;
    bool advanced = false;
    int calls = 0;
  };

  class CountingTask final : public moho::CTask
  {
  public:
    explicit CountingTask(
      moho::CTaskThread* const thread
    )
      : CTask(thread, false)
    {}

    int Execute() override
    {
      ++calls;
      return 1;
    }

    int calls = 0;
  };

  // Its step makes the task below it drop everything above, itself included, as a killed builder's command does.
  class SelfInterruptingTask final : public moho::CTask
  {
  public:
    SelfInterruptingTask(
      CountingTask& below,
      const int answer,
      const bool deleted = true
    )
      : CTask(below.mOwnerThread, deleted)
      , mBelow(below)
      , mAnswer(answer)
    {}

    int Execute() override
    {
      const int answer = mAnswer;
      mBelow.TaskInterruptSubtasks();
      return answer;
    }

  private:
    CountingTask& mBelow;
    int mAnswer;
  };

#if SCFA_ARCH_64BIT
  /// Notes each run in a shared list, asks to sleep when told to, and can wake another task while it runs.
  class SleepyTask final : public moho::CTask
  {
  public:
    SleepyTask(
      moho::CTaskStage& stage,
      std::string& log,
      const char name
    )
      : CTask(new moho::CTaskThread(&stage), false)
      , runs(log)
      , letter(name)
    {}

    int Execute() override
    {
      runs += letter;
      if (wakes != nullptr) {
        moho::TaskSleepWake(wakes->mOwnerThread);
        wakes = nullptr;
      }
      if (idle) {
        moho::TaskSleepRequest(mOwnerThread);
      }
      return 1;
    }

    std::string& runs;
    char letter;
    bool idle = false;
    SleepyTask* wakes = nullptr;
  };
#endif
} // namespace

TEST(
  TaskStage,
  FinishedTaskDeletedInItsOwnStepLeavesTheOneBelowRunning
)
{
  moho::CTaskStage stage;
  CountingTask below(new moho::CTaskThread(&stage));
  new SelfInterruptingTask(below, -1);

  stage.UserFrame();

  EXPECT_EQ(below.mOwnerThread->mTaskTop, &below);
  EXPECT_EQ(below.calls, 1);
  stage.Teardown();
}

TEST(
  TaskStage,
  FinishedTaskInterruptedInItsOwnStepLeavesTheOneBelowRunning
)
{
  moho::CTaskStage stage;
  CountingTask below(new moho::CTaskThread(&stage));
  SelfInterruptingTask kept(below, -1, false);

  stage.UserFrame();

  EXPECT_EQ(kept.mOwnerThread, nullptr);
  EXPECT_EQ(below.mOwnerThread->mTaskTop, &below);
  EXPECT_EQ(below.calls, 1);
  stage.Teardown();
}

TEST(
  TaskStage,
  WaitingTaskDeletedInItsOwnStepLetsTheOneBelowRunNextFrame
)
{
  moho::CTaskStage stage;
  CountingTask below(new moho::CTaskThread(&stage));
  new SelfInterruptingTask(below, 1);

  stage.UserFrame();
  EXPECT_EQ(below.calls, 0);
  stage.UserFrame();

  EXPECT_EQ(below.calls, 1);
  stage.Teardown();
}

TEST(
  TaskStage,
  ChildFollowsParentInSameWalk
)
{
  moho::CTaskStage stage;
  AttachmentTask child(stage), parent(stage), root(stage);
  child.parent = &parent;
  parent.parent = &root;

  stage.UserFrame();

  EXPECT_TRUE(child.advanced);
  EXPECT_EQ(child.calls, 3);
  EXPECT_EQ(parent.calls, 2);
  EXPECT_EQ(root.calls, 1);
  stage.Teardown();
}

#if SCFA_ARCH_64BIT
TEST(
  TaskStage,
  WokenParentRejoinsBeforeChildRetry
)
{
  moho::CTaskStage stage;
  AttachmentTask child(stage), parent(stage);
  child.parent = &parent;
  parent.mOwnerThread->mPendingFrames = 1;
  stage.SleepTimed(parent.mOwnerThread);
  stage.Wake(parent.mOwnerThread);

  stage.UserFrame();

  EXPECT_TRUE(child.advanced);
  EXPECT_EQ(child.calls, 2);
  EXPECT_EQ(parent.calls, 1);
  stage.Teardown();
}
#endif

#if SCFA_ARCH_64BIT
// What sim_TaskSleep's users (land navigators, steering) rely on: an idle task is left out until it is woken, and then
// runs where it would have run had it never left.
TEST(
  TaskStage,
  SleepingTaskRunsAgainAtItsPlaceAfterAWake
)
{
  moho::CTaskStage stage;
  std::string runs;
  SleepyTask first(stage, runs, 'a'), sleeper(stage, runs, 'b'), last(stage, runs, 'c');
  const auto walk = [&] {
    runs.clear();
    stage.UserFrame();
    return runs;
  };
  std::string order = walk();
  ASSERT_EQ(order.size(), 3u);
  ASSERT_EQ(order[1], 'b');
  SleepyTask& before = order[0] == 'a' ? first : last;
  SleepyTask& after = order[0] == 'a' ? last : first;
  const std::string without{before.letter, after.letter};

  sleeper.idle = true;
  EXPECT_EQ(walk(), order); // it asks now
  EXPECT_EQ(walk(), without);
  EXPECT_EQ(walk(), without);

  before.wakes = &sleeper; // its place is still ahead: it runs in this walk
  EXPECT_EQ(walk(), order);
  EXPECT_EQ(walk(), without); // idle still, so it left again

  after.wakes = &sleeper; // its place is behind: the next walk
  EXPECT_EQ(walk(), without);
  EXPECT_EQ(walk(), order);

  sleeper.idle = false;
  moho::TaskSleepWake(sleeper.mOwnerThread); // between two walks
  EXPECT_EQ(walk(), order);
  EXPECT_EQ(walk(), order);
  stage.Teardown();
}
#endif

TEST(
  TaskStage,
  ParkedParentDoesNotSpin
)
{
  moho::CTaskStage stage;
  AttachmentTask child(stage), parent(stage);
  child.parent = &parent;
  parent.mOwnerThread->Stage();

  stage.UserFrame();

  EXPECT_EQ(parent.calls, 0);
  EXPECT_EQ(child.calls, 1);
  EXPECT_FALSE(child.advanced);
  EXPECT_EQ(child.mOwnerThread->mPendingFrames, std::numeric_limits<int>::max());
  stage.UserFrame();
  EXPECT_EQ(child.calls, 1);
  stage.Teardown();
}

TEST(
  TaskStage,
  BlockedWaitsKeepCounterOrderAndTies
)
{
  moho::CTaskStage stage;
  AttachmentTask later(stage), first(stage), second(stage);
  later.parent = &first;
  first.parent = &second;
  second.parent = &first;
  later.mOwnerThread->mPendingFrames = 1;

  stage.UserFrame();
#if SCFA_ARCH_64BIT
  stage.FlushSleepers();
#endif

  EXPECT_EQ(stage.mThreads.mNext, first.mOwnerThread);
  EXPECT_EQ(first.mOwnerThread->mNext, second.mOwnerThread);
  EXPECT_EQ(second.mOwnerThread->mNext, later.mOwnerThread);
  for (const auto* task : {&later, &first, &second}) {
    EXPECT_FALSE(task->advanced);
    EXPECT_EQ(task->mOwnerThread->mPendingFrames, std::numeric_limits<int>::max());
  }
  stage.Teardown();
}
