// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include <cstddef>
#include <cstdint>

#include "legacy/containers/Vector.h"
#include "moho/containers/TDatList.h"

namespace moho
{
  class CD3DPrimBatcher;
  class CTimeBarSection;

  struct STimeBarEventRecord
  {
    std::uint32_t mStartCycleLo;
    std::uint32_t mStartCycleHi;
    std::uint32_t mEndCycleLo;
    std::uint32_t mEndCycleHi;
    const char* mName;
    std::uint32_t mColorTag;
  };

  /**
   * Intrusive doubly-linked ring node: `mPrevNode`/`mNextNode`
   * are the classic self-linked-sentinel shape already modeled generically
   * by `moho::TDatListItem<T, U>` (see `moho/containers/TDatList.h`) --
   * inheriting it here replaces the hand-rolled link/unlink pointer chasing
   * with the canonical intrusive-list template.
   */
  struct STimeBarThreadInfo : TDatListItem<STimeBarThreadInfo, void>
  {
    CTimeBarSection* mCurrentSection;
    std::uint32_t mColorTag;
  };

  class CTimeBarSection
  {
  public:
    /**
     * Opens a scoped time-bar section on the current thread and snapshots the parent segment.
     */
    explicit CTimeBarSection(const char* name);

    /**
     * void
     *
     * Closes the current scope, records its elapsed cycle range, and restores the parent section.
     */
    ~CTimeBarSection();

    [[nodiscard]] std::int64_t GetStartCycle() const noexcept;
    void SetStartCycle(std::int64_t cycles) noexcept;

  public:
    CTimeBarSection* mPreviousSection;
    std::uint32_t mStartCycleLo;
    std::uint32_t mStartCycleHi;
    const char* mName;
  };

  /**
   * int
   *
   * Updates the current thread's time-bar color tag used for subsequent samples.
   */
  void TIME_SetTimeBarColor(std::uint32_t colorTag);

  /**
   * Captures active sections plus recent history events into `outEvents`, newest-first.
   */
  void TIME_CollectTimeBarEvents(fa::vector<STimeBarEventRecord>& outEvents, float maxAgeSeconds);

  /**
   * Renders the time-bar overlay panel, labels, and per-event timing segments.
   */
  void TIME_RenderTimeBars(CD3DPrimBatcher* primBatcher, float left, float top, float width, float height);
} // namespace moho
