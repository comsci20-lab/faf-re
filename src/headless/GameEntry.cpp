// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. Source-available; see LICENSE.
#include "headless/HeadlessMain.h"

namespace
{
  const bool sRegistered = (gGameReplayPlayerMain = &HEADLESS_Main, true);
}
