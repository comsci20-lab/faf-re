// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

namespace scfa::diag
{
  /**
   * Added in our engine implementation, debugging aid (off unless `SCFA_FRAME_SAMPLER=<ms>` is set): a thread samples
   * the call stack of the thread that calls `FrameSamplerMark` about once a millisecond.
   */
  void FrameSamplerMark();

  /**
   * Added in our engine implementation, debugging aid: with `SCFA_FRAME_SAMPLER_DUMP=<path>` set as
   * well, every sample taken while this is not 0 is added to a count of whole call stacks for that
   * phase. When the phase changes, the counts are appended to `<path>.<phase>.folded`, one
   * `root;...;leaf count` line per stack (the folded format flame graph tools read). The console
   * variable `dbg_FrameSamplerPhase` sets it, so a test script can tag each camera view.
   */
  inline int dbg_FrameSamplerPhase = 0;
} // namespace scfa::diag
