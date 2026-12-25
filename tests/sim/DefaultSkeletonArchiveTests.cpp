// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
// Tests that the default animation skeleton, which poses hold through a shared_ptr, can be saved (issue #578).
#include <cstdio>
#include <memory>

#include <gtest/gtest.h>

#include "scfa/core/containers/ArchiveSerialization.h"
#include "scfa/core/containers/ReadArchive.h"
#include "scfa/core/containers/WriteArchive.h"
#include "scfa/core/reflection/Reflection.h"
#include "moho/animation/CAniDefaultSkel.h"
#include "moho/animation/CAniSkel.h"

namespace
{
  std::shared_ptr<std::FILE> TempFile()
  {
    return std::shared_ptr<std::FILE>(std::tmpfile(), [](std::FILE* const file) {
      if (file != nullptr) {
        std::fclose(file);
      }
    });
  }
} // namespace

// Two poses on it, then a load.
TEST(
  DefaultSkeletonArchive,
  SavedThroughSharedPointersAndLoadedAsTheSameSkeleton
)
{
  const std::shared_ptr<const moho::CAniSkel> skeleton = moho::CAniSkel::GetDefaultSkeleton();
  ASSERT_NE(skeleton, nullptr);
  const std::shared_ptr<std::FILE> file = TempFile();
  ASSERT_NE(file, nullptr);
  {
    std::unique_ptr<scfa::WriteArchive> archive(scfa::CreateBinaryWriteArchive(file));
    // As CAniPose::MemberSerialize writes its skeleton.
    const scfa::RRef ref =
      scfa::MakeDerivedRef(const_cast<moho::CAniSkel*>(skeleton.get()), scfa::RTypeOf<moho::CAniSkel>());
    EXPECT_NO_THROW(scfa::WriteRawPointer(archive.get(), ref, scfa::TrackedPointerState::Shared, scfa::RRef{}));
    EXPECT_NO_THROW(scfa::WriteRawPointer(archive.get(), ref, scfa::TrackedPointerState::Shared, scfa::RRef{}));
    archive->Close();
  }
  std::rewind(file.get());
  std::shared_ptr<const moho::CAniSkel> first;
  std::shared_ptr<const moho::CAniSkel> second;
  {
    std::unique_ptr<scfa::ReadArchive> archive(scfa::CreateBinaryReadArchive(file));
    const scfa::RRef owner{};
    archive->ReadPointerShared(&first, &owner);
    archive->ReadPointerShared(&second, &owner);
  }
  EXPECT_EQ(first.get(), skeleton.get());
  EXPECT_EQ(second.get(), skeleton.get());
}
