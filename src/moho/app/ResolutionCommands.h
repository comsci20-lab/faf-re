// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include "legacy/containers/String.h"
#include "legacy/containers/Vector.h"

namespace moho
{
  /**
   * `SC_PrimaryAdapter` console command. With exactly one argument that is not the literal `overridden` sentinel,
   * re-applies the primary render adapter's window style, size, and cursor-clip state:.
   */
  void SC_PrimaryAdapter(const fa::vector<fa::string>& args);

  /**
   * `SC_VerticalSync <0|1>` console command. With exactly one argument, sets the device context's `mVSync` to
   * `atoi(arg) == 1` and resets the device (`CD3DDevice::Clear()` + `InitContext()`) while `sDeviceLock` is held.
   */
  void SC_VerticalSync(const fa::vector<fa::string>& args);

  /**
   * `SC_ToggleCursorClip [0]` console command. With at most one argument: argument literally `"0"` releases the OS
   * cursor clip (`ClipCursor(nullptr)`); any other argument (or none) clips the cursor to the primary window's rect.
   */
  void SC_ToggleCursorClip(const fa::vector<fa::string>& args);

  /**
   * `SC_SecondaryAdapter <true|...>` console command. With exactly one argument, forwards `argument == "true"` to the
   * already-`SetupSecondaryAdapterSettings(bool adapterNotCommandLineOverridden)` (StartupHelpers.cpp).
   */
  void SC_SecondaryAdapter(const fa::vector<fa::string>& args);

  /**
   * Added in our engine implementation (issue #566): `SC_Display <n>`, the Display option: full screen on
   * display n, numbered from 1 (0: the display the window is on).
   */
  void SC_Display(const fa::vector<fa::string>& args);

} // namespace moho
