// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. No license is granted; see LEGAL.md.
// Tests that the default animation skeleton, which poses hold through a shared_ptr, can be saved (issue #578).
#include <cstdio>
#include <memory>

#include <gtest/gtest.h>

#include "gpg/core/containers/ArchiveSerialization.h"
#include "gpg/core/containers/ReadArchive.h"
#include "gpg/core/containers/WriteArchive.h"
#include "gpg/core/reflection/Reflection.h"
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

// Retail's save hook marks the default skeleton owned (0x0054AAA0), so writing it through a shared_ptr, as a pose
// holds it, stopped the save with "Shared/owned conflict while writing archive". Two poses on it, then a load.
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
    std::unique_ptr<gpg::WriteArchive> archive(gpg::CreateBinaryWriteArchive(file));
    // As CAniPose::MemberSerialize (0x0054F4F0) writes its skeleton.
    const gpg::RRef ref =
      gpg::MakeDerivedRef(const_cast<moho::CAniSkel*>(skeleton.get()), gpg::RTypeOf<moho::CAniSkel>());
    EXPECT_NO_THROW(gpg::WriteRawPointer(archive.get(), ref, gpg::TrackedPointerState::Shared, gpg::RRef{}));
    EXPECT_NO_THROW(gpg::WriteRawPointer(archive.get(), ref, gpg::TrackedPointerState::Shared, gpg::RRef{}));
    archive->Close();
  }
  std::rewind(file.get());
  std::shared_ptr<const moho::CAniSkel> first;
  std::shared_ptr<const moho::CAniSkel> second;
  {
    std::unique_ptr<gpg::ReadArchive> archive(gpg::CreateBinaryReadArchive(file));
    const gpg::RRef owner{};
    archive->ReadPointerShared(&first, &owner);
    archive->ReadPointerShared(&second, &owner);
  }
  EXPECT_EQ(first.get(), skeleton.get());
  EXPECT_EQ(second.get(), skeleton.get());
}
