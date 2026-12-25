// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#include "moho/particles/ParticleRenderWorkItem.h"

#include <new>

namespace moho
{
  /**
   * Releases interval storage owned by one work-item, then frees the work-item.
   */
  SParticleRenderWorkItem* DestroyParticleRenderWorkItem(
    SParticleRenderWorkItem* const workItem
  )
  {
    if (workItem == nullptr) {
      return nullptr;
    }

    ResetParticleRenderWorkItemIntervals(*workItem);
    SParticleRenderWorkItem* const destroyedWorkItem = workItem;
    ::operator delete(workItem);
    return destroyedWorkItem;
  }

  /**
   * Releases interval storage owned by one work-item and resets interval lanes.
   */
  void ResetParticleRenderWorkItemIntervals(
    SParticleRenderWorkItem& workItem
  )
  {
    // `fa::vector<SParticleRenderInterval>::_Tidy`.
    workItem.mIntervals.tidy();
  }

  /**
   * Initializes one render work-item with particle-buffer owner and interval cap.
   */
  SParticleRenderWorkItem* InitializeParticleRenderWorkItem(
    SParticleRenderWorkItem& workItem,
    const std::uint32_t intervalCapacityHint,
    void* const particleBuffer
  )
  {
    ::new (static_cast<void*>(&workItem.mIntervals)) fa::vector<SParticleRenderInterval>();
    workItem.mIntervalCapacityHint = intervalCapacityHint;
    workItem.mParticleBuffer = particleBuffer;
    workItem.mRenderStartIndex = 0U;
    workItem.mIntervalCursor = 0U;
    return &workItem;
  }

  /**
   * Advances interval cursor while intervals are expired for the current frame.
   * Returns true when no active interval remains.
   */
  bool AdvanceParticleRenderWorkItemCursorToFrame(
    SParticleRenderWorkItem& workItem,
    const float frameValue
  )
  {
    const SParticleRenderInterval* interval = workItem.mIntervals.begin() + workItem.mIntervalCursor;
    if (interval == workItem.mIntervals.end()) {
      return true;
    }

    while ((interval->beginFrame + interval->lifeFrames) <= frameValue) {
      ++workItem.mIntervalCursor;
      ++interval;
      if (interval == workItem.mIntervals.end()) {
        return true;
      }
    }

    return false;
  }

} // namespace moho
