// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. No license is granted; see LEGAL.md.
// The body tracker of the water simulation (src/moho/terrain/water/HullDisplacement.h): a body that stays at the pose
// its bins were worked out from is only kept (Hold), one that moved goes through Update and emits the change. Pure C++.

#include <vector>

#include <gtest/gtest.h>

#include "moho/terrain/water/HullDisplacement.h"

namespace
{
  void Check(
    const bool condition,
    const char* const what
  )
  {
    EXPECT_TRUE(condition) << what;
  }

  moho::water::BodyPose PoseAt(
    const float x,
    const void* const shape
  )
  {
    moho::water::BodyPose pose;
    pose.values[0] = x;
    pose.values[7] = pose.values[8] = pose.values[9] = 1.0f;
    pose.shape = shape;
    return pose;
  }
} // namespace

TEST(
  WaterBodyTracker,
  HoldsAStillBodyAndUpdatesAMovedOne
)
{
  using moho::water::BodyBin;
  using moho::water::BodyTracker;
  int shapeA = 0;
  int shapeB = 0;
  int body = 0;
  BodyTracker tracker;
  int emitted = 0;
  const auto emit = [&](const float, const float, const float) {
    ++emitted;
  };

  tracker.BeginFrame();
  Check(!tracker.Hold(&body, PoseAt(1.0f, &shapeA)), "a body never seen is not held");
  std::vector<BodyBin> bins = {{0, 0, 1.0f}, {1, 0, 2.0f}};
  tracker.Update(&body, bins, emit);
  tracker.Remember(&body, PoseAt(1.0f, &shapeA));
  Check(emitted == 0, "the first update of a body emits nothing");
  tracker.EndFrame();
  Check(tracker.Size() == 1, "the body is tracked");

  tracker.BeginFrame();
  Check(tracker.Hold(&body, PoseAt(1.0f, &shapeA)), "the same pose is held");
  tracker.EndFrame();
  Check(tracker.Size() == 1, "a held body is kept by EndFrame");

  tracker.BeginFrame();
  Check(!tracker.Hold(&body, PoseAt(1.5f, &shapeA)), "another position is not held");
  Check(!tracker.Hold(&body, PoseAt(1.0f, &shapeB)), "another shape is not held");
  bins = {{0, 0, 1.0f}, {1, 0, 3.0f}, {2, 0, 0.5f}};
  tracker.Update(&body, bins, emit);
  Check(emitted == 2, "the moved body emits the two bins that changed");
  Check(!tracker.Hold(&body, PoseAt(1.5f, &shapeA)), "after an Update the old pose does not hold until Remember");
  tracker.Remember(&body, PoseAt(1.5f, &shapeA));
  tracker.EndFrame();

  tracker.BeginFrame();
  Check(tracker.Hold(&body, PoseAt(1.5f, &shapeA)), "the new pose is held");
  tracker.EndFrame();

  tracker.BeginFrame();
  tracker.EndFrame();
  Check(tracker.Size() == 0, "a body that is neither held nor updated is forgotten");

  tracker.BeginFrame();
  Check(!tracker.Hold(&body, PoseAt(1.5f, &shapeA)), "a forgotten body is not held");
}

TEST(
  WaterBodyTracker,
  WorksABodyOutWhenItMoves
)
{
  using moho::water::BodyBin;
  using moho::water::BodyTracker;
  int shapeA = 0;
  int shapeB = 0;
  int body = 0;
  BodyTracker tracker;
  int emitted = 0;
  float sum = 0.0f;
  const auto emit = [&](const float, const float, const float delta) {
    ++emitted;
    sum += delta;
  };

  tracker.BeginFrame();
  EXPECT_TRUE(tracker.SeeFirst(&body, PoseAt(1.0f, &shapeA)));
  tracker.EndFrame();
  EXPECT_EQ(tracker.Size(), 1U);

  tracker.BeginFrame();
  EXPECT_TRUE(tracker.Hold(&body, PoseAt(1.0f, &shapeA))) << "seen and still: held";
  tracker.EndFrame();

  // It moves: the bins of before are worked out first and emit nothing, the change from them is emitted.
  tracker.BeginFrame();
  EXPECT_FALSE(tracker.Hold(&body, PoseAt(2.0f, &shapeA)));
  EXPECT_FALSE(tracker.SeeFirst(&body, PoseAt(2.0f, &shapeA)));
  ASSERT_NE(tracker.EarlierPose(&body), nullptr);
  EXPECT_EQ(tracker.EarlierPose(&body)->values[0], 1.0f);
  std::vector<BodyBin> bins = {{0, 0, 1.0f}, {1, 0, 2.0f}};
  tracker.Update(&body, bins, emit, true);
  EXPECT_EQ(emitted, 0);
  EXPECT_EQ(tracker.EarlierPose(&body), nullptr);
  bins = {{1, 0, 2.0f}, {2, 0, 1.0f}};
  tracker.Update(&body, bins, emit);
  tracker.Remember(&body, PoseAt(2.0f, &shapeA));
  EXPECT_EQ(emitted, 2) << "the bin it left and the bin it entered";
  EXPECT_FLOAT_EQ(sum, 0.0f);
  tracker.EndFrame();

  // It moves on: the bins are known, nothing to work out twice.
  tracker.BeginFrame();
  EXPECT_FALSE(tracker.SeeFirst(&body, PoseAt(3.0f, &shapeA)));
  EXPECT_EQ(tracker.EarlierPose(&body), nullptr);

  // Another level of detail: seen anew, nothing is emitted for it.
  EXPECT_TRUE(tracker.SeeFirst(&body, PoseAt(3.0f, &shapeB)));
  ASSERT_NE(tracker.EarlierPose(&body), nullptr);
  EXPECT_EQ(emitted, 2);
}
