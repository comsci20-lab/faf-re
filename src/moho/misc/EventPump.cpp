// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#include "moho/misc/EventPump.h"

#include "moho/core/Thread.h"
#include "platform/Platform.h"

namespace
{
  constinit moho::AppEventPump gPump = nullptr; // set by other files' static initialisation
} // namespace

void moho::APP_SetEventPump(
  const AppEventPump pump
)
{
  gPump = pump;
}

void moho::APP_PumpEvents()
{
  if (gPump != nullptr && ::GetCurrentThreadId() == THREAD_GetMainThreadId()) {
    gPump();
  }
}
