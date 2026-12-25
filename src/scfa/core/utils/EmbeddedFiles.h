// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

// Added in our engine implementation (issues #315, #700): files the game needs beside it, carried
// inside the executable as resources. FAF Develop delivers one file, and its upload removes
// every other file of that version, so nothing else can travel with the exe.
//
// Each resource is written once to %LOCALAPPDATA%\scfa-re\<name>-<hash>, where the hash
// is the resource's own bytes, so a new build writes a new copy and older copies are never
// changed while another game has them open. scfa.nx2 changes with nearly every release, so a
// build removes the scfa.nx2 copies of other builds that no running game holds open.
// Loose files next to the exe win over these.

#include <string>

namespace scfa
{
  /**
   * The folder holding dxcompiler.dll and dxil.dll, unpacked from the executable's FAF_DXC resource (a zstd-compressed
   * tar), with a trailing backslash; empty without the resource or when they can't be written.
   */
  [[nodiscard]] std::wstring EmbeddedDxcDirectory();

  /**
   * scfa.nx2, the engine's own data (cmake/ScfaDataArchive.cmake), unpacked from the executable's SCFA_DATA resource
   * and held open until exit; empty without the resource or when it can't be written.
   */
  [[nodiscard]] std::wstring EmbeddedDataArchive();
} // namespace scfa
