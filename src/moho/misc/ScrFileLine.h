// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include <cstddef>

#include "legacy/containers/String.h"

namespace moho
{
  class ScrFileLine
  {
  public:
    /**
     * Initializes one script-source line row with cleared marker state,
     * one formatted line-number text lane, and tab-expanded source text.
     */
    ScrFileLine(int lineNumberOneBased, const fa::string& sourceLineText);

    /**
     * Copies vtable, marker state, and both string lanes from the source row using the owning-copy lane so heap-backed
     * source strings are duplicated into fresh owned storage rather than adopted non-owningly.
     */
    ScrFileLine(const ScrFileLine& other);

    /**
     * Releases both line-number/source-text storage lanes.
     */
    virtual ~ScrFileLine();

  public:
    int mMarkerState;
    fa::string mLineNumberText;
    fa::string mSourceText;
  };
} // namespace moho
