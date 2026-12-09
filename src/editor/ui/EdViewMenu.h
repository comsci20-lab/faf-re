// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. No license is granted; see LEGAL.md.
#pragma once

#include <string>
#include <vector>

namespace scfa::editor
{
  /**
   * The view's context menu (a right click that doesn't drag; design §5): the commands it offers, in order ("" a
   * separator). With a selection: what to do with it; without: the camera and the clipboard. Each entry is a command,
   * shown greyed with its reason when it can't run.
   */
  [[nodiscard]] std::vector<std::string> ViewMenuCommands(bool selection);
} // namespace scfa::editor
