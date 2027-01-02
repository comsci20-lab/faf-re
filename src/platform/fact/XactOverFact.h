// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

// Added in our engine implementation (issue #258): the XACT engine where there is none of Microsoft's
// (SCFA_SOUND_XACT, platform/PlatformDefines.h), built on FAudio's FACT. See XactOverFact.cpp.

namespace platform::fact
{
  /**
   * Creates an engine that implements moho::IXACTEngine with FACT and stores it in *outEngine,
   * as CoCreateInstance does for XACT's COM class on Windows. Returns 0 (S_OK) or FACT's error.
   */
  int CreateXactEngineOverFact(void** outEngine);
} // namespace platform::fact
