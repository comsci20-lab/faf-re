// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#include "editor/ui/EdFramePacing.h"

namespace scfa::editor
{
  int PacedFps(
    const PacingState& state
  ) noexcept
  {
    if (state.playing) {
      return 0;
    }
    if (!state.foreground) {
      return state.backgroundFps;
    }
    if (state.loading) {
      return 60;
    }
    if (state.secondsSinceInput >= kIdleAfterSeconds) {
      return state.idleFps;
    }
    return 0;
  }
} // namespace scfa::editor
