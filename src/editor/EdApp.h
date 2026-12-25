// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

namespace scfa::editor
{
  /**
   * Runs the map editor: the engine's common services (log, reflection types, the game data through `/init <file>`), a
   * window with a Direct3D 12 or Vulkan device, and the editor's panels until the window closes.
   */
  int RunEditor();
} // namespace scfa::editor
