// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include <cstddef>
#include <cstdint>

#include "moho/particles/BeamRenderHelpers.h"

namespace moho
{
  /**
   * One time-interval lane consumed by the particle render work-item cursor.
   */
  struct SParticleRenderInterval
  {
    float beginFrame = 0.0F;
    float lifeFrames = 0.0F;
  };

  /**
   * One in-flight particle/trail render work item, used by the queue helpers around
   * `func_RenderParticle2`.
   */
  struct SParticleRenderWorkItem
  {
    void* mParticleBuffer = nullptr;
    fa::vector<SParticleRenderInterval> mIntervals;
    std::uint32_t mIntervalCursor = 0U;
    std::uint32_t mRenderStartIndex = 0U;
    std::uint32_t mIntervalCapacityHint = 0U;
  };

  /**
   * Temporary trail bucket entry lane with a `STrailBucketKey`-sized
   * key prefix and trailing trail vector.
   */
  struct STrailBucketEntry
  {
    std::uint8_t mKeyLane[0x34]{};
    fa::vector<SWorldTrail> mTrails;
  };

  /**
   * Releases interval storage owned by one work-item, then frees the work-item.
   */
  SParticleRenderWorkItem* DestroyParticleRenderWorkItem(SParticleRenderWorkItem* workItem);

  /**
   * Releases interval storage owned by one work-item and resets interval lanes.
   */
  void ResetParticleRenderWorkItemIntervals(SParticleRenderWorkItem& workItem);

  /**
   * Initializes one render work-item with particle-buffer owner and interval cap.
   */
  SParticleRenderWorkItem* InitializeParticleRenderWorkItem(
    SParticleRenderWorkItem& workItem,
    std::uint32_t intervalCapacityHint,
    void* particleBuffer
  );

  /**
   * Advances interval cursor while intervals are expired for the current frame.
   * Returns true when no active interval remains.
   */
  bool AdvanceParticleRenderWorkItemCursorToFrame(SParticleRenderWorkItem& workItem, float frameValue);

} // namespace moho
