// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
//
// A stand-in for Steam's overlay renderer (issue #560, SteamLinkTests.cpp): a library with nothing in it but a mark
// the tests find once SteamLink loaded it.

#include "platform/PlatformDefines.h"

#if SCFA_PLATFORM_WINDOWS
extern "C" __declspec(dllexport) int FakeSteamOverlay_Mark()
#else
extern "C" __attribute__((visibility("default"))) int FakeSteamOverlay_Mark()
#endif
{
  return 560;
}
