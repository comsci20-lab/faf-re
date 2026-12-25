// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include <string>
#include <vector>

struct ImGuiStyle;

namespace scfa::editor
{
  struct EdTheme;

  /**
   * The theme over a style whose sizes are still at 100 % (before the screen's DPI and the user's UI scale): ImGui's
   * dark or light colours, then the accent's (ticks, sliders, selection, the active tab, text selection, drop target).
   */
  std::vector<std::string> ApplyTheme(const EdTheme& theme, ImGuiStyle& style);
} // namespace scfa::editor
