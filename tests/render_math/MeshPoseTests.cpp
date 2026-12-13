// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. No license is granted; see LEGAL.md.
#include <memory>

#include <gtest/gtest.h>

#include "moho/animation/CAniPose.h"
#include "moho/mesh/Mesh.h"

TEST(
  MeshPose,
  LosingSightFreezesOnlyTheRenderedPose
)
{
  moho::SpatialDB<moho::MeshInstance> db;
  moho::MeshInstance mesh({1.0f, 1.0f, 1.0f}, &db, 0, 0, true, {});
  ASSERT_NE(mesh.curPose->mBones.begin(), mesh.curPose->mBones.end());
  const auto sharedPose = std::make_shared<moho::CAniPose>(*mesh.curPose);
  sharedPose->mLocalTransform.pos_.x = 368.5f;
  sharedPose->mBones.begin()->mLocalTransform.pos_.y = 2.0f;
  sharedPose->mBones.begin()->mCompositeDirty = 0u;
  mesh.curPose->mLocalTransform.pos_.x = 368.0f;
  mesh.curPose->mBones.begin()->mLocalTransform.pos_.y = 1.5f;
  ASSERT_TRUE(mesh.ApplyStance(mesh.startTransform, mesh.endTransform, true, sharedPose, sharedPose));

  mesh.LockPose(true);
  EXPECT_EQ(mesh.isLocked, 1u);
  EXPECT_EQ(sharedPose->mLocalTransform.pos_.x, 368.5f);
  EXPECT_EQ(sharedPose->mBones.begin()->mLocalTransform.pos_.y, 2.0f);
  EXPECT_EQ(sharedPose->mBones.begin()->mCompositeDirty, 0u);
  EXPECT_EQ(mesh.curPose->mLocalTransform.pos_.x, 368.0f);
  EXPECT_EQ(mesh.curPose->mBones.begin()->mLocalTransform.pos_.y, 1.5f);

  mesh.currInterpolant = 0.5f;
  mesh.poseStill = 1u;
  mesh.LockPose(false);
  EXPECT_EQ(mesh.isLocked, 0u);
  EXPECT_EQ(mesh.currInterpolant, -1.0f);
  EXPECT_EQ(mesh.poseStill, 0u);
}
