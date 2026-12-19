// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. Source-available; see LICENSE.
#include "moho/resource/RScmResource.h"

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <cstdlib>
#include <cstring>
#include <new>
#include <thread>
#include <typeinfo>

#include "scfa/core/containers/ReadArchive.h"
#include "scfa/core/containers/WriteArchive.h"
#include "scfa/core/reflection/Reflection.h"
#include "moho/animation/CAniSkel.h"
#include "moho/misc/FileWaitHandleSet.h"
#include "moho/resource/CAniResourceSkel.h"
#include "moho/math/Vector3f.h"
#include "moho/resource/ResourceManager.h"
#include "moho/resource/SScmFile.h"
#include "moho/serialization/PrefetchHandleBase.h"
#include "moho/resource/ResourceManager.h"

namespace moho
{
} // namespace moho

namespace
{

  struct RScmResourcePrefetchBootstrap
  {
    RScmResourcePrefetchBootstrap()
    {
      moho::register_RScmResourceModelPrefetchType();
    }
  };

  RScmResourcePrefetchBootstrap gRScmResourcePrefetchBootstrap;
} // namespace

namespace moho
{
  scfa::RType* RScmResource::sType = nullptr;

  /**
   * Binds the SCM file and resource path, then caches the mesh's bounding
   * box (over every vertex position) and its size.
   */
  RScmResource::RScmResource(
    const scfa::StrArg resourcePath,
    const std::shared_ptr<const SScmFile>& scmFile
  )
    : mName(resourcePath)
    , mFile(scmFile)
    , mSkeleton(nullptr)
    , mBounds(Empty<moho::math::AxisAlignedBox3f>())
    , mSize(0.0f)
  {
    const std::int32_t vertexCount = static_cast<std::int32_t>(mFile->mVertexCount);
    const SScmVertex* const vertices = scm_file::GetVertices(*mFile);

    for (std::int32_t vertexIndex = 0; vertexIndex < vertexCount; ++vertexIndex) {
      const SScmVertex& vertex = vertices[vertexIndex];

      if (vertex.mLocalPositionX < mBounds.Min.x) {
        mBounds.Min.x = vertex.mLocalPositionX;
      }
      if (vertex.mLocalPositionY < mBounds.Min.y) {
        mBounds.Min.y = vertex.mLocalPositionY;
      }
      if (vertex.mLocalPositionZ < mBounds.Min.z) {
        mBounds.Min.z = vertex.mLocalPositionZ;
      }

      if (vertex.mLocalPositionX > mBounds.Max.x) {
        mBounds.Max.x = vertex.mLocalPositionX;
      }
      if (vertex.mLocalPositionY > mBounds.Max.y) {
        mBounds.Max.y = vertex.mLocalPositionY;
      }
      if (vertex.mLocalPositionZ > mBounds.Max.z) {
        mBounds.Max.z = vertex.mLocalPositionZ;
      }
    }

    moho::math::Vector3f axisExtents{};
    axisExtents.x = mBounds.Max.x - mBounds.Min.x;
    axisExtents.y = mBounds.Max.y - mBounds.Min.y;
    axisExtents.z = mBounds.Max.z - mBounds.Min.z;

    const int dominantAxis = VEC_LargestAxis(axisExtents);
    const float* const extentLanes = &axisExtents.x;
    mSize = extentLanes[dominantAxis] * 1.2f;
  }

  namespace
  {
    bool gKeepGeometry = true;

    void DeleteTrimmedScmFile(
      const SScmFile* const file
    ) noexcept
    {
      delete[] reinterpret_cast<const char*>(file);
    }
  } // namespace

  void RScmResource::SetKeepGeometry(
    const bool keep
  ) noexcept
  {
    gKeepGeometry = keep;
  }

  bool RScmResource::KeepGeometry() noexcept
  {
    return gKeepGeometry;
  }

  void RScmResource::DropGeometry()
  {
    const SScmFile& file = *mFile;
    constexpr std::size_t kBoneRecordBytes = 0x6Cu; // `SScmBoneRecord` (CAniSkel.cpp)
    const std::size_t keptBytes = file.mBoneTableOffset + std::size_t{file.mBoneTotalCount} * kBoneRecordBytes;
    if (file.mVertexOffset < keptBytes || file.mIndexDataOffset < keptBytes) {
      return;
    }
    (void)GetSkeleton();
    const char* const base = reinterpret_cast<const char*>(&file);
    for (const SAniSkelBone& bone : mSkeleton.load(std::memory_order_acquire)->mBones) {
      if (bone.mBoneName != nullptr && bone.mBoneName + std::strlen(bone.mBoneName) >= base + keptBytes) {
        return; // bone names after the bones
      }
    }

    auto* const bytes = new char[keptBytes];
    std::copy_n(base, keptBytes, bytes);
    auto* const trimmed = reinterpret_cast<SScmFile*>(bytes);
    trimmed->mVertexCount = 0u;
    trimmed->mIndexCount = 0u;
    const std::shared_ptr<const SScmFile> trimmedFile(trimmed, &DeleteTrimmedScmFile);
    mSkeleton.load(std::memory_order_acquire)->RebindFile(trimmedFile);
    mFile = trimmedFile;
  }

  /**
   * Releases owned skeleton payload and tears down shared resource lanes.
   */
  RScmResource::~RScmResource()
  {
    delete mSkeleton.exchange(nullptr, std::memory_order_acq_rel);
  }

  namespace
  {
    /// Added in our engine implementation: the value `mSkeleton` holds while
    /// one thread parses the skeleton, so another can tell "not built" from
    /// "being built". Never dereferenced and never handed to a caller.
    const char sSkeletonBuildInProgressStorage = 0;

    CAniSkel* const kSkeletonBuildInProgress =
      reinterpret_cast<CAniSkel*>(const_cast<char*>(&sSkeletonBuildInProgressStorage));
  } // namespace

  /**
   * Lazily constructs the owned skeleton on first request by parsing this resource's SCM file into a
   * `CAniResourceSkel`, then returns one shared handle that keeps this resource, and so the skeleton.
   */
  std::shared_ptr<const CAniSkel> RScmResource::GetSkeleton()
  {
    CAniSkel* skeleton = nullptr;
    for (;;) {
      CAniSkel* const current = mSkeleton.load(std::memory_order_acquire);
      if (current != nullptr && current != kSkeletonBuildInProgress) {
        skeleton = current;
        break;
      }

      if (current == kSkeletonBuildInProgress) {
        // Another thread is parsing this resource's skeleton. Let it finish
        // rather than parsing it a second time.
        std::this_thread::yield();
        continue;
      }

      CAniSkel* expected = nullptr;
      if (!mSkeleton.compare_exchange_weak(
            expected, kSkeletonBuildInProgress, std::memory_order_acq_rel, std::memory_order_acquire
          )) {
        // Lost the claim: `expected` holds what the winner stored, and the next
        // pass either returns that or waits for it.
        continue;
      }

      try {
        skeleton = new CAniResourceSkel(mName, mFile);
        mSkeleton.store(skeleton, std::memory_order_release);
      } catch (...) {
        // Parsing can fail (the bone tables are resized). Put the slot back to
        // "not built" before letting the exception out, so the next caller tries
        // again instead of spinning on a marker no thread will ever clear.
        mSkeleton.store(nullptr, std::memory_order_release);
        throw;
      }
      break;
    }

    struct KeepOwnerAlive
    {
      std::shared_ptr<RScmResource> owner;
      void operator()(
        const CAniSkel*
      ) const
      {}
    };

    KeepOwnerAlive keepOwner{shared_from_this()};
    return std::shared_ptr<const CAniSkel>(skeleton, keepOwner);
  }

  /*
   * Constructs one `shared_ptr<RScmResource>` from one raw resource lane, including
   * `enable_shared_from_this` ownership binding.
   *
   * Wired from `CScmResourceFactory::Load` (ResourceFactory.cpp), whose `outResource` is
   * guaranteed null at this call site (explicitly reset at function entry).
   *
   * `CScmResourceFactory::LoadImpl` (ResourceFactory.cpp) constructs the shared_ptr itself.
   */

  /**
   * Resolves `RScmResource` RTTI and registers the `"models"` prefetch lane.
   */
  void register_RScmResourceModelPrefetchType()
  {
    // Changed in our engine implementation: by type_info, resolved at first use (static-init order, see
    // RES_RegisterPrefetchType).
    if (RScmResource::sType != nullptr) {
      RES_RegisterPrefetchType("models", RScmResource::sType);
    } else {
      RES_RegisterPrefetchType("models", typeid(RScmResource));
    }
  }
} // namespace moho

namespace moho
{
  void RScmResource::MemberConstruct(
    scfa::ReadArchive& archive,
    const int,
    const scfa::RRef&,
    scfa::SerConstructResult& result
  )
  {
    fa::string path;
    archive.ReadString(&path);
    result.SetShared(GetModel(path.c_str(), nullptr), 1u);
  }

  void RScmResource::MemberSaveConstructArgs(
    scfa::WriteArchive& archive,
    const int,
    const scfa::RRef&,
    scfa::SerSaveConstructArgsResult& result
  )
  {
    fa::string mountedPath;
    (void)FILE_ToMountedPath(&mountedPath, mName.c_str());
    archive.WriteString(&mountedPath);
    result.SetShared(1u);
  }

  struct RScmResourceSaveConstruct : scfa::SerSaveConstructHelper<RScmResource>
  {};

  struct RScmResourceConstruct : scfa::SerConstructHelper<RScmResource>
  {};
} // namespace moho

namespace
{
  moho::RScmResourceSaveConstruct gRScmResourceSaveConstruct;

  moho::RScmResourceConstruct gRScmResourceConstruct;
} // namespace

namespace moho
{
  /**
   * Lazily resolves the `RScmResource` reflection descriptor, dispatches one model path through `RES_GetResource`, and
   * retains the resolved object into the caller's handle before releasing the manager's temporary.
   */
  std::shared_ptr<RScmResource> GetModel(
    const scfa::StrArg path,
    CResourceWatcher* const resourceWatcher
  )
  {
    scfa::RType* resourceType = RScmResource::sType;
    if (resourceType == nullptr) {
      resourceType = scfa::LookupRType(typeid(RScmResource));
      RScmResource::sType = resourceType;
    }

    return std::static_pointer_cast<RScmResource>(RES_GetResource(path, resourceWatcher, resourceType));
  }
} // namespace moho
