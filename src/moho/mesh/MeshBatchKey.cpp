// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#include "MeshBatchKey.h"

namespace moho
{
  /**
   * Publishes the mesh-batch key vtable pointer and leaves the payload lanes
   * untouched.
   */
  MeshBatchKey::MeshBatchKey() = default;

  /**
   * Releases one mesh-batch key object when called as deleting destructor.
   */
  MeshBatchKey::~MeshBatchKey() = default;

  /**
   * Strict weak order over mesh-batch keys: sort key first, then the static-pose flag (unset orders before set), then
   * the LOD-key lane as an unsigned 32-bit value.
   */
  bool MeshBatchKeyLess::operator()(
    const MeshBatchKey& lhs,
    const MeshBatchKey& rhs
  ) noexcept
  {
    if (lhs.mSortKey != rhs.mSortKey) {
      return lhs.mSortKey < rhs.mSortKey;
    }

    if (lhs.mIsStaticPose != rhs.mIsStaticPose) {
      return lhs.mIsStaticPose == 0U;
    }

    if (lhs.mLod != rhs.mLod) {
      return reinterpret_cast<std::uintptr_t>(lhs.mLod) < reinterpret_cast<std::uintptr_t>(rhs.mLod);
    }
    if (lhs.mAutoLevel != rhs.mAutoLevel) {
      return lhs.mAutoLevel < rhs.mAutoLevel;
    }
    return !lhs.mFarWreck && rhs.mFarWreck;
  }

  /**
   * Returns the instance vector bucketed under `key`, inserting an empty one at the located gap when the key is absent.
   * The body lives on `fa::map::operator[]` (Map.h), which is the single owner of this address.
   */
  MeshBatchInstanceVector* MeshBatchBucketTreeFindOrCreateInstances(
    const MeshBatchKey& key,
    MeshBatchBucketTree& tree
  )
  {
    return &tree[key];
  }
} // namespace moho
